#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"

void rdDedede_ActivateMotionCapsule(RdWork* p, RdCollDesc* desc) {
    Rider_ActivateHitSlot(p, desc, &p->motion_capsule);
}

void rdDedede_EnableSwing(RdWork* d) {
    rdDedede_ResetAttack(d, 0);
    d->kv.dedede.swing_enabled = 1;
}

void rdDededeHammer_Tick(RdWork* p) {
    if (Rider_CanUseAbility(p) != 0 && p->kv.dedede.swing_enabled && p->kv.dedede.swing_cooldown != 0) {
        p->kv.dedede.swing_cooldown--;
    }
}

void rdDededeHammer_Trigger(RdWork* p) {
    if (Rider_CanUseAbility(p) != 0 && p->kv.dedede.swing_enabled) {
        rdDedede_UpdateMotionCapsule(p);
    }
}

void rdDededeHammerAttack1Start_CheckEnter(RdWork* p) {
    if (Rider_CanUseAbility(p) == 0 || !p->kv.dedede.swing_enabled) {
        return;
    }
    if (!p->kv.dedede.attack_disabled && (p->kv.dedede.swing_cooldown == 0)) {
        Rider_CheckAttackOverlap(p, &p->motion_capsule, rdDededeHammerAttack1Start_Enter);
    }
}

void rdDededeHammerAttack2_CheckEnter(RdWork* p) {
    if (Rider_CanUseAbility(p) == 0 || !p->kv.dedede.swing_enabled) {
        return;
    }
    if (!p->kv.dedede.attack_disabled && (p->kv.dedede.swing_cooldown == 0)) {
        Rider_CheckAttackOverlap(p, &p->motion_capsule, fn_rdDededeHammerAttack2_OnOverlap);
    }
}

void fn_rdDedede_DisableAttack(RdWork* p) {
    p->kv.dedede.attack_disabled = 1;
    Rider_RequestDisplayGroup(p, 2, -1);
    Rider_ApplyDisplayGroup(p, 2);
}
