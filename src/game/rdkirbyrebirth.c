#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"

s32 rdKirbyRebirth_CheckEnter(RdWork* o) {
    if (Rider_IsMachineRebirth(o)) {
        rdRebirth_Enter(o);
        return 1;
    }
    return 0;
}

void rdKirbyRebirth_Enter(RdWork* p) {
    Rider_ActionStateChange(p, 0x6D, -1, 0, 0.0f, 1.0f, 0.0f);
}

void rdKirbyRebirth_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirby_EnterDefaultState(p);
    } else {
        rdRebirth_Anim(p);
    }
}

void rdKirbyRebirth_Input(RdWork* p) {
    rdRebirth_Input();
}

void rdKirbyRebirth_Phys(RdWork* p) {
    rdRebirth_Phys(p);
}

void rdKirbyRebirth_Coll(RdWork* p) {
    rdRebirth_Coll();
}

void rdKirbyRebirth_PostColl(RdWork* p) {
    rdRebirth_PostColl(p);
}

void rdKirbyRebirth_Cam(RdWork* p) {
    rdRebirth_Cam(p);
}
