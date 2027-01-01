#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"

void rdKirbyCopySword_Init(RdWork* p) {
    Rider_SetCopyTimer(p, p->attr.kirby->sword_copy_time);
    p->kv.kirby.cb_ability_tick = rdKirbyCopySword_Tick;
    p->kv.kirby.cb_ability_trigger = rdKirbyCopySword_Trigger;
    p->kv.kirby.cb_ability_attack = rdKirbySwordAttack1Start_CheckEnter;
    p->ability_on_interrupt = rdKirbyCopySword_OnInterrupt;
    p->ability_on_damage = rdKirbyCopySword_OnDamage;
    rdKirbyCopySword_ResetAttack(p, 0);
}

void rdKirbyCopySword_Tick(RdWork* p) {
    Rider_TickCopyTimer(p);
    if (p->kv.kirby.copy_timer == 0) {
        rdKirbyCopySword_Remove(p);
        rdKirbySitDown_Enter(p);
    } else if (p->ability.sword.swing_cooldown != 0) {
        p->ability.sword.swing_cooldown = p->ability.sword.swing_cooldown - 1;
    }
}

void rdKirbyCopySword_Trigger(RdWork* p) {
    Rider_UpdateMotionCapsule(p);
}

void rdKirbySwordAttack1Start_CheckEnter(RdWork* p) {
    if (Rider_CheckUnableAbility(p) == 0 && !p->ability.sword.attack_disabled && p->ability.sword.swing_cooldown == 0) {
        Rider_CheckAttackOverlap(p, &p->motion_capsule, rdKirbySwordAttack1Start_Enter);
    }
}

void rdKirbySword_CheckNextAttack(RdWork* p) {
    if (Rider_CheckUnableAbility(p) == 0 && !p->ability.sword.attack_disabled && p->ability.sword.swing_cooldown == 0) {
        Rider_CheckAttackOverlap(p, &p->motion_capsule, rdKirbySword_EnterNextAttack);
    }
}

void rdKirbyCopySword_Remove(RdWork* p) {
    rdKirbyCopySword_RemoveHat(p);
    Rider_RequestDisplayGroup(p, 2, -1);
    Rider_ApplyDisplayGroup(p, 2);
    rdKirbyCopy_Remove(p);
}

void rdKirbyCopySword_OnDamage(RdWork* p, struct HitDamage* damage) {
    p->ability.sword.attack_disabled = 0;
    p->ability_on_recover = rdKirbyCopySword_OnRecover;
}

void rdKirbyCopySword_OnRecover(RdWork* p) {
    rdKirbyCopySword_ResetAttack(p, 0);
}

void rdKirbyCopySword_OnInterrupt(RdWork* p) {
    rdKirbyCopySword_RemoveHat(p);
    Rider_RequestDisplayGroup(p, 2, -1);
    Rider_ApplyDisplayGroup(p, 2);
    rdKirbyCopy_Remove(p);
}
