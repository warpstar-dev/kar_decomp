#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"
#include "game/mpcoll.h"

void rdKirbyMikeGet_Enter(RdWork* p) {
    p->cmd_vars[0] = 0;
    Rider_ActionStateChange(p, RDKIRBY_MIKEGET, -1, 0, 0.0f, 1.0f, 0.0f);
    rdKirbyCopyMike_ScaleHitColl(p);
    Rider_SetCopyKind(p, 7, 1);
    p->ability_on_interrupt = rdKirbyCopyMike_OnInterrupt;
    p->ability_on_damage = rdKirbyCopyMike_OnDamage;
    p->ability.mic.emitter = -1;
    rdKirbyCopyMike_GiveHat(p);
    Rider_SetCopyTimer(p, 0);
    Rider_RequestDisplayGroup(p, 2, 1);
    Rider_ApplyDisplayGroup(p, 2);
}

void rdKirbyMikeGet_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirbyCpMikeLoop_Enter(p);
    } else {
        rdKirbyCopyMike_ScaleHitColl(p);
    }
}

void rdKirbyMikeGet_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
}

void rdKirbyMikeGet_Phys(RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdKirbyMikeGet_Coll(RdWork* p) {
    rdRun_Coll(p);
}

void rdKirbyMikeGet_PostColl(RdWork* p) {
    rdRun_PostColl(p);
}

void rdKirbyMikeGet_Cam(RdWork* p) {
    rdRun_Cam(p);
}
