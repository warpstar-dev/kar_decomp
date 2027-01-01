#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"
#include "game/mpcoll.h"

void rdKirbySwordGet_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDKIRBY_SWORDGET, -1, 0, 0.0f, 1.0f, 0.0f);
    Rider_SetCopyKind(p, 3, 1);
    p->state_on_interrupt = rdKirbySwordGet_OnInterrupt;
    p->state_on_damage = rdKirbySwordGet_OnDamage;
    rdKirbyCopySword_GiveHat(p);
    Rider_RequestDisplayGroup(p, 2, 0);
    Rider_ApplyDisplayGroup(p, 2);
    p->ability.sword.attack_disabled = 1;
}

void rdKirbySwordGet_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirbyCopySword_Init(p);
        rdKirby_EnterDefaultState(p);
    }
}

void rdKirbySwordGet_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
}

void rdKirbySwordGet_Phys(RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdKirbySwordGet_Coll(RdWork* p) {
    rdRun_Coll(p);
}

void rdKirbySwordGet_PostColl(RdWork* p) {
    rdRun_PostColl(p);
}

void rdKirbySwordGet_Cam(RdWork* p) {
    rdRun_Cam(p);
}

void rdKirbySwordGet_OnDamage(RdWork* p, struct HitDamage* damage) {
    rdKirbyCopySword_Init(p);
    rdKirbyCopySword_OnDamage(p, damage);
}

void rdKirbySwordGet_OnInterrupt(RdWork* p) {
    rdKirbyCopySword_Remove(p);
}
