#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/mpcoll.h"

void rdKirbySitDown_Enter(RdWork* p) {
    Rider_ActionStateChange(p, 0x68, -1, 0, 0.0f, 1.0f, 0.0f);
}

void rdKirbySitDown_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirby_EnterDefaultState(p);
    }
}

void rdKirbySitDown_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
}

void rdKirbySitDown_Phys(RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdKirbySitDown_Coll(RdWork* p) {
    rdRun_Coll(p);
}

void rdKirbySitDown_PostColl(RdWork* p) {
    rdRun_PostColl(p);
}

void rdKirbySitDown_Cam(RdWork* p) {
    rdRun_Cam(p);
}
