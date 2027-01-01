#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/lbaudio.h"
#include "game/machine.h"
#include "game/wnlib.h"

void rdKirbyCopyFreeze_Init(RdWork* p) {
    p->kv.kirby.cb_ability_tick = rdKirbyCopyFreeze_Tick;
    p->kv.kirby.cb_ability_trigger = rdKirbyCopyFreeze_Trigger;
    p->ability_on_interrupt = rdKirbyCopyFreeze_OnInterrupt;
    p->ability_on_damage = rdKirbyCopyFreeze_OnDamage;
    Rider_SetCopyTimer(p, p->attr.kirby->freeze_copy_time);
    p->ability.ice.sfx = -1;
    p->ability_gobj = Rider_CreateIce(p);
    p->ability.ice.var_ice_active = 0;
}

void rdKirbyCopyFreeze_Tick(RdWork* p) {
    Rider_TickCopyTimer(p);
    if (p->kv.kirby.copy_timer == 0) {
        rdKirbyCopyFreeze_Remove(p);
        rdKirbySitDown_Enter(p);
    }
}

void rdKirbyCopyFreeze_Trigger(RdWork* p) {
    if (p->ability_gobj != NULL) {
        if (p->button & 0x100) {
            if (MachineGObj_HasGroundContact(p->machine_gobj) != 0 && !p->ability.ice.var_ice_active) {
                Rider_StartIce(p);
                p->ability.ice.sfx = Rider_PlaySFX(p, SFX_cp_freeze_atk_lp, 1.0f);
                p->ability.ice.var_ice_active = 1;
            }
        } else if (p->ability.ice.var_ice_active) {
            rdKirbyCopyFreeze_EndAttack(p);
            if (p->ability.ice.sfx != -1) {
                lbaudio_StopTrackHandleChain(p->ability.ice.sfx);
            }
            p->ability.ice.sfx = -1;
        }
    }
}

void rdKirbyCopyFreeze_Remove(RdWork* p) {
    if (p->ability.ice.sfx != -1) {
        lbaudio_StopTrackHandleChain(p->ability.ice.sfx);
    }
    p->ability.ice.sfx = -1;
    if (p->ability_gobj != NULL) {
        wnDespawnGObj(p->ability_gobj);
        p->ability_gobj = 0;
    }
    rdKirbyCopyFreeze_RemoveHat(p);
    rdKirbyCopy_Remove(p);
}

void rdKirbyCopyFreeze_EndAttack(RdWork* p) {
    Rider_EndIce(p);
    p->ability.ice.var_ice_active = 0;
}

void rdKirbyCopyFreeze_OnDamage(RdWork* p, struct HitDamage* damage) {
    p->ability_on_recover = rdKirbyCopyFreeze_OnRecover;
    Rider_AbilityWeaponOnDamage(p, 2);
    if (p->ability.ice.var_ice_active) {
        p->ability.ice.var_ice_active = 0;
        if (p->ability.ice.sfx != -1) {
            lbaudio_StopTrackHandleChain(p->ability.ice.sfx);
        }
        p->ability.ice.sfx = -1;
    }
}

void rdKirbyCopyFreeze_OnRecover(RdWork* p)
{
    Rider_AbilityWeaponOnRecover(p, 2);
}

void rdKirbyCopyFreeze_OnInterrupt(RdWork* p) {
    if (p->ability.ice.sfx != -1) {
        lbaudio_StopTrackHandleChain(p->ability.ice.sfx);
    }
    p->ability.ice.sfx = -1;
    if (p->ability_gobj != NULL) {
        wnDespawnGObj(p->ability_gobj);
        p->ability_gobj = 0;
    }
    rdKirbyCopyFreeze_RemoveHat(p);
    rdKirbyCopy_Remove(p);
}
