#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"
#include "game/mpcoll.h"

void rdKirbyFreezeGet_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDKIRBY_FREEZEGET, -1, 0, 0.0f, 1.0f, 0.0f);
    Rider_SetCopyKind(p, 8, 1);
    p->ability_gobj = 0;
    p->ability.ice.sfx = -1;
    p->state_on_interrupt = rdKirbyFreezeGet_OnInterrupt;
    p->state_on_damage = rdKirbyFreezeGet_OnDamage;
    rdKirbyCopyFreeze_GiveHat(p);
}

void rdKirbyFreezeGet_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirbyCopyFreeze_Init(p);
        rdKirby_EnterDefaultState(p);
    }
}

void rdKirbyFreezeGet_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
}

void rdKirbyFreezeGet_Phys(RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdKirbyFreezeGet_Coll(RdWork* p) {
    rdRun_Coll(p);
}

void rdKirbyFreezeGet_PostColl(RdWork* p) {
    rdRun_PostColl(p);
}

void rdKirbyFreezeGet_Cam(RdWork* p) {
    rdRun_Cam(p);
}

void rdKirbyFreezeGet_OnDamage(RdWork* p, struct HitDamage* damage) {
    rdKirbyCopyFreeze_Init(p);
    rdKirbyCopyFreeze_OnDamage(p, damage);
}

void rdKirbyFreezeGet_OnInterrupt(RdWork* p) {
    rdKirbyCopyFreeze_Remove(p);
}
