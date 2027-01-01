#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/rdstate.h"
#include "game/mpcoll.h"

void rdKirbyFireGet_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDKIRBY_FIREGET, -1, 0, 0.0f, 1.0f, 0.0f);
    Rider_SetCopyKind(p, 0, 1);
    p->ability_gobj = NULL;
    p->state_on_interrupt = rdKirbyFireGet_OnInterrupt;
    p->state_on_damage = rdKirbyFireGet_OnDamage;
    rdKirbyCopyFire_GiveHat(p);
}

void rdKirbyFireGet_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirbyCopyFire_Init(p);
        rdKirby_EnterDefaultState(p);
    }
}

void rdKirbyFireGet_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
}

void rdKirbyFireGet_Phys(RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdKirbyFireGet_Coll(RdWork* p) {
    rdRun_Coll(p);
}

void rdKirbyFireGet_PostColl(RdWork* p) {
    rdRun_PostColl(p);
}

void rdKirbyFireGet_Cam(RdWork* p) {
    rdRun_Cam(p);
}

void rdKirbyFireGet_OnDamage(RdWork* p, struct HitDamage* damage) {
    rdKirbyCopyFire_Init(p);
    rdKirbyCopyFire_OnDamage(p, damage);
}

void rdKirbyFireGet_OnInterrupt(RdWork* p) {
    rdKirbyCopyFire_Remove(p);
}
