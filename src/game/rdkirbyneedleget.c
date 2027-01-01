#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"
#include "game/mpcoll.h"

void rdKirbyNeedleGet_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDKIRBY_NEEDLEGET, -1, 0, 0.0f, 1.0f, 0.0f);
    Rider_SetCopyKind(p, 6, 1);
    p->ability_gobj = 0;
    p->ability.spike.sfx = -1;
    p->ability.spike.effect = 0;
    p->state_on_interrupt = rdKirbyNeedleGet_OnInterrupt;
    p->state_on_damage = rdKirbyNeedleGet_OnDamage;
    rdKirbyCopyNeedle_GiveHat(p);
}

void rdKirbyNeedleGet_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirbyCopyNeedle_Init(p);
        rdKirby_EnterDefaultState(p);
    }
}

void rdKirbyNeedleGet_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
}

void rdKirbyNeedleGet_Phys(RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdKirbyNeedleGet_Coll(RdWork* p) {
    rdRun_Coll(p);
}

void rdKirbyNeedleGet_PostColl(RdWork* p) {
    rdRun_PostColl(p);
}

void rdKirbyNeedleGet_Cam(RdWork* p) {
    rdRun_Cam(p);
}

void rdKirbyNeedleGet_OnDamage(RdWork* p, struct HitDamage* damage) {
    rdKirbyCopyNeedle_Init(p);
    rdKirbyCopyNeedle_OnDamage(p, damage);
}

void rdKirbyNeedleGet_OnInterrupt(RdWork* p) {
    rdKirbyCopyNeedle_Remove(p);
}
