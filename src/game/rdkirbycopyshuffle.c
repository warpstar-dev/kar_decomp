#include "types.h"
#include "sysdolphin/baselib/random.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/sfxid.h"
#include "game/flagbits.h"
#include "game/rdstate.h"
#include "game/cpdata.h"
#include "game/gmglobal.h"
#include "game/plclearcheckerlib.h"

s32 Rider_StartCopyShuffle(RdWork* p) {
    if (Rider_CanStartCopyShuffle(p) != 0) {
        Rider_RunAbilityInterrupt(p);
        Rider_AbilityClearQueued(p);
        rdKirbyCopyShuffle_Init(p, HSD_Randi(0xB));
        return 1;
    }
    return 0;
}

typedef struct { s32 n; s32* kinds; } AbilityTbl;
/* the copy roulette's ability lists (RdWork.kinds / kind_count): [0] every ability once; [1] (the Kirby Melee rule, or
 * fn_Rider_GetBoostSetting while the rider leads the race) the nine others three times each, Bomb and Mike once */
s32 rdKirbyCopyShuffle_Kinds[11] = {
    COPYKIND_FIRE, COPYKIND_WHEEL, COPYKIND_SLEEP, COPYKIND_SWORD, COPYKIND_BOMB, COPYKIND_PLASMA, COPYKIND_NEEDLE, COPYKIND_MIKE, COPYKIND_FREEZE, COPYKIND_TORNADO, COPYKIND_WING,
};
s32 rdKirbyCopyShuffle_KindsWeighted[29] = {
    COPYKIND_FIRE, COPYKIND_WHEEL, COPYKIND_SLEEP, COPYKIND_SWORD, COPYKIND_PLASMA, COPYKIND_NEEDLE, COPYKIND_FREEZE, COPYKIND_TORNADO, COPYKIND_WING,
    COPYKIND_FIRE, COPYKIND_WHEEL, COPYKIND_SLEEP, COPYKIND_SWORD, COPYKIND_PLASMA, COPYKIND_NEEDLE, COPYKIND_FREEZE, COPYKIND_TORNADO, COPYKIND_WING,
    COPYKIND_BOMB,
    COPYKIND_FIRE, COPYKIND_WHEEL, COPYKIND_SLEEP, COPYKIND_SWORD, COPYKIND_PLASMA, COPYKIND_NEEDLE, COPYKIND_FREEZE, COPYKIND_TORNADO, COPYKIND_WING,
    COPYKIND_MIKE,
};
AbilityTbl rdKirbyCopyShuffle_KindTable[2] = {{11, rdKirbyCopyShuffle_Kinds}, {29, rdKirbyCopyShuffle_KindsWeighted}};

void rdKirbyCopyShuffle_Init(RdWork* p, u32 n) {
    while ((s32)n >= 11) {
        n -= 11;
    }
    p->wheel_slot = n;
    p->copy_shuffle = 1;
    p->wheel_step_timer = p->attr.kirby->wheel_step_time;
    p->wheel_timer = p->attr.kirby->wheel_time;
    p->wheel_sfx_timer = p->attr.kirby->wheel_sfx_steps;
    if (gmIsKirbyMelee() != 0 || (fn_Rider_GetBoostSetting() != 0 && Rider_GetRaceRank(p) == 0)) {
        p->kind_count = rdKirbyCopyShuffle_KindTable[1].n;
        p->kinds = rdKirbyCopyShuffle_KindTable[1].kinds;
    } else {
        p->kind_count = rdKirbyCopyShuffle_KindTable[0].n;
        p->kinds = rdKirbyCopyShuffle_KindTable[0].kinds;
    }
    rdKirbyCopy_LoadHat(p, p->kinds[n]);
    Rider_PlaySFX(p, SFX_cp_shuffle, 1.0f);
    p->wheel_spinning = 1;
    p->kv.kirby.cb_ability_tick = rdKirbyCopyShuffle_Tick;
    p->kv.kirby.cb_ability_input = rdKirbyCopyShuffle_Input;
    p->ability_on_interrupt = rdKirbyCopyShuffle_OnInterrupt;
    p->ability_on_damage = rdKirbyCopyShuffle_OnDamage;
    Rider_ApplyColAnim(p, 0x2D, 0);
    if (Rider_CheckUnableAbility(p) != 0) {
        rdKirbyCopyShuffle_OnDamage(p, 0);
    } else {
        cpCheerShuffle(p->player);
        rdKirby_EnterDefaultState(p);
    }
}

void rdKirbyCopyShuffle_Tick(RdWork* p) {
    s32 n;
    if (p->wheel_timer > 0) {
        p->wheel_timer--;
        if (p->wheel_step_timer > 0) {
            p->wheel_step_timer--;
        }
        if (p->wheel_step_timer <= 0) {
            p->wheel_slot++;
            n = p->wheel_slot;
            if (n >= p->kind_count) {
                n -= p->kind_count;
            }
            rdKirbyCopyShuffle_RemoveHat(p);
            rdKirbyCopy_LoadHat(p, p->kinds[n]);
            p->wheel_sfx_timer--;
            if (p->wheel_sfx_timer <= 0) {
                Rider_PlaySFX(p, SFX_cp_shuffle, 1.0f);
                p->wheel_sfx_timer = p->attr.kirby->wheel_sfx_steps;
            }
            p->wheel_step_timer = p->attr.kirby->wheel_step_time;
            p->wheel_slot = n;
        }
    } else {
        Rider_FinishCopyShuffle(p);
    }
}

void rdKirbyCopyShuffle_Input(RdWork* p) {
    if (p->trigger & 0x100) {
        rdKirby_TakeCopyShuffleAbility(p);
    }
}

void rdKirby_TakeCopyShuffleAbility(RdWork* p) {
    s32 id;
    rdKirbyCopyShuffle_RemoveHat(p);
    id = Rider_GetCopyShuffleKind(p);
    p->kv.kirby.cb_ability_tick = NULL;
    p->kv.kirby.cb_ability_input = NULL;
    p->kv.kirby.cb_ability_trigger = NULL;
    p->kv.kirby.cb_ability_attack = NULL;
    p->ability_on_damage = NULL;
    p->wheel_spinning = 0;
    p->copy_shuffle = 0;
    p->wheel_slot = -1;
    Rider_ResetColAnim(p, 0x2D);
    rdKirby_GiveCopyAbility(p, id);
    plRecordWheelCopy((*(u8*)(&p->player)), id);
}

void Rider_FinishCopyShuffle(RdWork* p) {
    s32 id;
    rdKirbyCopyShuffle_RemoveHat(p);
    id = Rider_GetCopyShuffleKind(p);
    p->kv.kirby.cb_ability_tick = NULL;
    p->kv.kirby.cb_ability_input = NULL;
    p->kv.kirby.cb_ability_trigger = NULL;
    p->kv.kirby.cb_ability_attack = NULL;
    p->ability_on_damage = NULL;
    p->wheel_spinning = 0;
    p->copy_shuffle = 0;
    p->wheel_slot = -1;
    Rider_ResetColAnim(p, 0x2D);
    rdKirby_GiveCopyAbility(p, id);
    plRecordWheelCopy(p->player, id);
}

void rdKirbyCopyShuffle_OnDamage(RdWork* p, struct HitDamage* damage) {
    if (p->queued_ability_kind == -1 && p->queued_powerup_kind == -1) {
        p->queued_ability_kind = Rider_GetCopyShuffleKind(p);
    }
    p->kv.kirby.cb_ability_tick = NULL;
    p->kv.kirby.cb_ability_input = NULL;
    p->kv.kirby.cb_ability_trigger = NULL;
    p->kv.kirby.cb_ability_attack = NULL;
    p->ability_on_damage = NULL;
    p->wheel_spinning = 0;
    p->copy_shuffle = 0;
    p->wheel_slot = -1;
    Rider_ResetColAnim(p, 0x2D);
}

void rdKirbyCopyShuffle_OnInterrupt(RdWork* p) {
    rdKirbyCopyShuffle_RemoveHat(p);
    p->kv.kirby.cb_ability_tick = NULL;
    p->kv.kirby.cb_ability_input = NULL;
    p->kv.kirby.cb_ability_trigger = NULL;
    p->kv.kirby.cb_ability_attack = NULL;
    p->ability_on_damage = NULL;
    p->wheel_spinning = 0;
    p->copy_shuffle = 0;
    p->wheel_slot = -1;
    Rider_ResetColAnim(p, 0x2D);
    p->ability_on_interrupt = NULL;
}

s32 Rider_GetCopyShuffleKind(RdWork* p) {
    if (p->wheel_slot != -1 && p->kinds != NULL) {
        return p->kinds[p->wheel_slot];
    }
    return -1;
}
