#include "types.h"
#include "game/flagbits.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/efrequest.h"
#include "game/lbairride.h"
#include "game/lbaudio.h"
#include "game/wnlib.h"

void rdKirbyCopyNeedle_Init(RdWork* p) {
    p->kv.kirby.cb_ability_tick = rdKirbyCopyNeedle_Tick;
    p->kv.kirby.cb_ability_trigger = rdKirbyCopyNeedle_Trigger;
    p->ability_on_interrupt = rdKirbyCopyNeedle_OnInterrupt;
    p->ability_on_damage = rdKirbyCopyNeedle_OnDamage;
    Rider_SetCopyTimer(p, p->attr.kirby->needle_copy_time);
    p->ability_gobj = Rider_CreateNeedle(p);
    p->ability.spike.needle.out = 0;
    p->ability.spike.needle.b08 = 0;
    p->ability.spike.needle.st = 0;
    p->ability.spike.effect = 0;
    p->ability.spike.sfx = -1;
}

void rdKirbyCopyNeedle_Tick(RdWork* p) {
    Rider_TickCopyTimer(p);
    if (p->kv.kirby.copy_timer == 0) {
        rdKirbyCopyNeedle_Remove(p);
        rdKirbySitDown_Enter(p);
    } else if (p->ability.spike.needle.st != 2 && p->ability.spike.needle.st != 0 && JObj_IsAnimPlaying(p->kv.kirby.hat.jobj) == 0) {
        p->ability.spike.needle.b08 = 0;
        switch (p->ability.spike.needle.st) {
        case 2:
            break;
        case 1:
            rdKirbyCopyNeedle_SetHatAnim(p, 2);
            if (p->ability.spike.effect == 0) {
                p->ability.spike.effect = efRequest(p->gobj, EfKind_Copyneedle, p->ef_group[0], 0xC8, p->parts[2].jobj);
            }
            break;
        case 3:
            rdKirbyCopyNeedle_SetHatAnim(p, 0);
            rdKirbyCopyNeedle_RemoveEffect(p);
            break;
        }
    }
}

void rdKirbyCopyNeedle_RemoveEffect(RdWork* p) {
    if (p->ability.spike.effect != 0) {
        efDestroyByKey(p->ability.spike.effect);
        p->ability.spike.effect = 0;
    }
}

void rdKirbyCopyNeedle_Trigger(RdWork* p) {
    if (p->ability_gobj != NULL) {
        if (p->button & 0x100) {
            if (!p->ability.spike.needle.out) {
                rdKirbyCopyNeedle_SetHatAnim(p, 1);
                Rider_StartNeedle(p);
                p->ability.spike.sfx = Rider_PlaySFX(p, SFX_cp_needle_atk_lp, 1.0f);
                p->ability.spike.needle.out = 1;
                efRequest(p->gobj, EfKind_P_1_CopyNeedleAll, p->ef_group[0], 0xCC, p->parts[2].jobj);
            }
        } else if (p->ability.spike.needle.out) {
            rdKirbyCopyNeedle_EndAttack(p);
            if (p->ability.spike.sfx != -1) {
                lbaudio_StopTrackHandleChain(p->ability.spike.sfx);
            }
            p->ability.spike.sfx = -1;
        }
    }
}

void rdKirbyCopyNeedle_Remove(RdWork* p) {
    if (p->ability.spike.sfx != -1) {
        lbaudio_StopTrackHandleChain(p->ability.spike.sfx);
    }
    p->ability.spike.sfx = -1;
    rdKirbyCopyNeedle_RemoveEffect(p);
    if (p->ability_gobj != NULL) {
        wnDespawnGObj(p->ability_gobj);
        p->ability_gobj = 0;
    }
    rdKirbyCopyNeedle_RemoveHat(p);
    rdKirbyCopy_Remove(p);
}

void rdKirbyCopyNeedle_EndAttack(RdWork* p) {
    rdKirbyCopyNeedle_SetHatAnim(p, 3);
    Rider_EndNeedle(p);
    rdKirbyCopyNeedle_RemoveEffect(p);
    p->ability.spike.needle.out = 0;
}

void rdKirbyCopyNeedle_OnDamage(RdWork* p, struct HitDamage* damage) {
    p->ability_on_recover = rdKirbyCopyNeedle_OnRecover;
    Rider_AbilityWeaponOnDamage(p, 1);
    if (p->ability.spike.needle.out) {
        rdKirbyCopyNeedle_SetHatAnim(p, 0);
        rdKirbyCopyNeedle_RemoveEffect(p);
        p->ability.spike.needle.out = 0;
        if (p->ability.spike.sfx != -1) {
            lbaudio_StopTrackHandleChain(p->ability.spike.sfx);
        }
        p->ability.spike.sfx = -1;
    }
}

void rdKirbyCopyNeedle_OnRecover(RdWork* p) {
    Rider_AbilityWeaponOnRecover(p, 1);
}

void rdKirbyCopyNeedle_OnInterrupt(RdWork* p) {
    if (p->ability.spike.sfx != -1) {
        lbaudio_StopTrackHandleChain(p->ability.spike.sfx);
    }
    p->ability.spike.sfx = -1;
    rdKirbyCopyNeedle_RemoveEffect(p);
    if (p->ability_gobj != NULL) {
        wnDespawnGObj(p->ability_gobj);
        p->ability_gobj = 0;
    }
    rdKirbyCopyNeedle_RemoveHat(p);
    rdKirbyCopy_Remove(p);
}
