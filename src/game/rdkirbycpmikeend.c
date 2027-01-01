#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"

void rdKirbyCpMikeEnd_Enter(RdWork* p) {
    p->cmd_vars[0] = 0;
    Rider_ActionStateChange(p, 0x62, -1, 8, 0.0f, 1.0f, 0.0f);
    rdKirbyCopyMike_ScaleHitColl(p);
}

void rdKirbyCpMikeEnd_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirbyCopyMike_Remove(p);
        rdKirbySitDown_Enter(p);
    } else {
        rdKirbyCopyMike_ScaleHitColl(p);
    }
}

void rdKirbyCpMikeEnd_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
}

void rdKirbyCpMikeEnd_Phys(RdWork* p) {
    rdKirbyRun_Phys(p);
}

void rdKirbyCpMikeEnd_Coll(RdWork* p) {
    rdKirbyRun_Coll(p);
}

void rdKirbyCpMikeEnd_PostColl(RdWork* p) {
    rdRun_PostColl(p);
}

void rdKirbyCpMikeEnd_Cam(RdWork* p) {
    rdKirbyRun_Cam(p);
}
