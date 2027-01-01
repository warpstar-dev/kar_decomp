#include "types.h"
#include "game/sfxid.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/efrequest.h"
#include "game/lbaudio.h"

void rdKirbyCopyPlasma_Init(RdWork* p) {
    p->kv.kirby.cb_ability_tick = rdKirbyCopyPlasma_Tick;
    p->kv.kirby.cb_ability_input = rdKirbyCopyPlasma_Input;
    p->kv.kirby.cb_ability_trigger = rdKirbyCopyPlasma_Trigger;
    p->ability_on_interrupt = rdKirbyCopyPlasma_OnInterrupt;
    p->ability_on_damage = rdKirbyCopyPlasma_OnDamage;
    Rider_SetCopyTimer(p, p->attr.kirby->plasma_copy_time);
    p->ability.plasma.effect = efRequest(((void*)p->gobj), EfKind_Copyplasma, p->ef_group[0], 1, rdKirbyCopyPlasma_InitEffect);
    p->ability.plasma.var_charge = (f32)p->attr.kirby->var_plasma_charge_max;
    p->ability.plasma.var_release_time = 0.0f;
    fn_Rider_SetPlasmaIdleSpark(p, 1, fn_rdKirbyCopyPlasma_ClearCharge);
    Rider_StartMash(p, 0, 0, 4.0f);
    p->show_keylever = 1;
    p->ability.plasma.track = lbaudio_AllocRiderSingleTrack();
}

void rdKirbyCopyPlasma_Tick(RdWork* p) {
    Rider_TickCopyTimer(p);
    if (p->kv.kirby.copy_timer <= 0) {
        rdKirbyCopyPlasma_Remove(p);
        rdKirbySitDown_Enter(p);
    }
}

/* the plasma charge levels' sounds (rdKirbyCopyPlasma_Input plays [level] when the level changes) */
SfxId rdKirbyCopyPlasma_SfxTable[6] = {SFX_cp_plasma_tame1, SFX_cp_plasma_tame2, SFX_cp_plasma_tame3, SFX_cp_plasma_tame4,
                                     SFX_cp_plasma_tame5, 0};
void rdKirbyCopyPlasma_Input(RdWork* p) {
    f32 f;
    s8 n;
    if (p->state == 0x60) {
        return;
    }
    if (p->ability.plasma.firing != 0) {
        p->ability.plasma.fire_timer--;
        if (p->ability.plasma.fire_timer <= 0) {
            p->ability.plasma.fire_timer = 0;
            p->ability.plasma.firing = 0;
            p->show_keylever = 1;
        }
        return;
    }
    p->ability.plasma.level = 4.0f - p->mash.timer;
    if (0.0f == p->ability.plasma.level) {
        f = 1.0f / p->attr.kirby->plasma_shot2_charge_mashes;
    } else if (1.0f == p->ability.plasma.level) {
        f = 1.0f / p->attr.kirby->plasma_shot3_charge_mashes;
    } else if (2.0f == p->ability.plasma.level) {
        f = 1.0f / p->attr.kirby->plasma_shot4_charge_mashes;
    } else if (3.0f == p->ability.plasma.level) {
        f = 1.0f / p->attr.kirby->plasma_shot5_charge_mashes;
    } else {
        f = 0.0f;
    }
    Rider_UpdateMash(p, f);
    n = 4.0f - p->mash.timer;
    if (p->ability.plasma.level != n) {
        Rider_PlaySFX(p, rdKirbyCopyPlasma_SfxTable[n], 1.0f);
        p->ability.plasma.level = n;
        rdKirbyCopyPlasma_RestoreColAnim(p);
    }
}

void rdKirbyCopyPlasma_Trigger(RdWork* p)
{
}

void rdKirbyCopyPlasma_Remove(RdWork* p) {
    p->var_idle_spark = 0;
    if (p->ability.plasma.track != 0) {
        lbaudio_StopTrack(p->ability.plasma.track, 1);
        lbaudio_ReleaseTrack(p->ability.plasma.track);
        p->ability.plasma.track = 0;
    }
    if (p->ability.plasma.effect != 0) {
        efDestroyByKey(p->ability.plasma.effect);
    }
    Rider_ResetColAnim(p, 0x25);
    rdKirbyCopyPlasma_RemoveHat(p);
    rdKirbyCopy_Remove(p);
}

void rdKirbyCopyPlasma_OnDamage(RdWork* p, struct HitDamage* damage)
{
}

void rdKirbyCopyPlasma_OnInterrupt(RdWork* p) {
    p->var_idle_spark = 0;
    if (p->ability.plasma.track != 0) {
        lbaudio_StopTrack(p->ability.plasma.track, 1);
        lbaudio_ReleaseTrack(p->ability.plasma.track);
        p->ability.plasma.track = 0;
    }
    if (p->ability.plasma.effect != 0) {
        efDestroyByKey(p->ability.plasma.effect);
    }
    Rider_ResetColAnim(p, 0x25);
    rdKirbyCopyPlasma_RemoveHat(p);
    rdKirbyCopy_Remove(p);
}

void fn_rdKirbyCopyPlasma_ClearCharge(RdWork* p) {
    p->ability.plasma.var_charge = 0.0f;
    p->ability.plasma.var_release_time = (f32)p->attr.kirby->var_plasma_release_time;
}

f32 Rider_GetPlasmaChargeRatio(RdWork* p) {
    return (5.0f - p->mash.timer) / 5.0f;
}

s32 rdKirbyCopyPlasma_RestoreColAnim(RdWork* p) {
    if (p->copy_kind == COPYKIND_PLASMA && 4.0f == (f32)p->ability.plasma.level) {
        Rider_ApplyColAnim(p, 0x25, 0);
        return 1;
    }
    return 0;
}
