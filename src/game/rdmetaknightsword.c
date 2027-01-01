#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"

void rdMetaKnight_ActivateMotionCapsule(RdWork* p, RdCollDesc* desc) {
    Rider_ActivateHitSlot(p, desc, &p->motion_capsule);
}

void rdMetaKnight_EnableSwing(RdWork* d) {
    rdMetaKnight_ResetAttack(d, 0);
    d->kv.metaknight.swing_enabled = 1;
}

void rdMetaKnightSword_Tick(RdWork* p) {
    if (Rider_CanUseAbility(p) != 0 && p->kv.metaknight.swing_enabled && p->kv.metaknight.swing_cooldown != 0) {
        p->kv.metaknight.swing_cooldown--;
    }
}

void rdMetaKnightSword_Trigger(RdWork* p) {
    if (Rider_CanUseAbility(p) != 0 && p->kv.metaknight.swing_enabled) {
        rdMetaKnight_UpdateMotionCapsule(p);
    }
}

void rdMetaKnightSwordAttack1Start_CheckEnter(RdWork* p) {
    if (Rider_CanUseAbility(p) == 0 || !p->kv.metaknight.swing_enabled) {
        return;
    }
    if (!p->kv.metaknight.attack_disabled && (p->kv.metaknight.swing_cooldown == 0)) {
        Rider_CheckAttackOverlap(p, &p->motion_capsule, rdMetaKnightSwordAttack1Start_Enter);
    }
}

void rdMetaKnightSwordAttack2_CheckEnter(RdWork* p) {
    if (Rider_CanUseAbility(p) == 0 || !p->kv.metaknight.swing_enabled) {
        return;
    }
    if (!p->kv.metaknight.attack_disabled && (p->kv.metaknight.swing_cooldown == 0)) {
        Rider_CheckAttackOverlap(p, &p->motion_capsule, fn_rdMetaKnightSwordAttack2_OnOverlap);
    }
}

void rdMetaKnight_DisableAttack(RdWork* p) {
    p->kv.metaknight.attack_disabled = 1;
}
