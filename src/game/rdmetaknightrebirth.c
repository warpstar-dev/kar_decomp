#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"

s32 rdMetaKnightRebirth_CheckEnter(RdWork* p) {
    if (Rider_IsMachineRebirth(p)) {
        rdRebirth_Enter(p);
        return 1;
    }
    return 0;
}

void rdMetaKnightRebirth_Enter(struct RdWork* p) {
    Rider_ActionStateChange(p, 0x34, -1, 0, 0.0f, 1.0f, 0.0f);
}

void rdMetaKnightRebirth_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdMetaKnight_EnterDefaultState(p);
    } else {
        rdRebirth_Anim(p);
    }
}

void rdMetaKnightRebirth_Input(struct RdWork* p) {
    rdRebirth_Input();
}

void rdMetaKnightRebirth_Phys(RdWork* p) {
    rdRebirth_Phys(p);
}

void rdMetaKnightRebirth_Coll(struct RdWork* p) {
    rdRebirth_Coll();
}

void rdMetaKnightRebirth_PostColl(struct RdWork* p) {
    rdRebirth_PostColl(p);
}

void rdMetaKnightRebirth_Cam(struct RdWork* p) {
    rdRebirth_Cam(p);
}
