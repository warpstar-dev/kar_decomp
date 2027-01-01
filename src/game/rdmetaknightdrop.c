#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"

s32 rdMetaKnightDrop_CheckEnter(RdWork* p) {
    if (Rider_IsMachineBadLanding(p)) {
        rdMetaKnightDrop_Enter(p);
        return 1;
    }
    return 0;
}

s32 rdMetaKnightDrop_MotionTable[] = { 25, 26, 27, 0 };

void rdMetaKnightDrop_Enter(RdWork* p) {
    Rider_ActionStateChange(p, 0x32, rdMetaKnightDrop_MotionTable[Rider_GetMachineDropLevel(p)], 0, 0.0f, 1.0f, 0.0f);
}

void rdMetaKnightDrop_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdMetaKnight_EnterDefaultState(p);
    } else {
        rdDrop_Anim(p);
    }
}

void rdMetaKnightDrop_Input(RdWork* p) {
    rdDrop_Input(p);
    if (rdMetaKnightPushStart_CheckEnter(p) != 0) return;
}

void rdMetaKnightDrop_Phys(RdWork* p) {
    rdDrop_Phys(p);
}

void rdMetaKnightDrop_Coll(struct RdWork* p) {
    rdDrop_Coll();
}

void rdMetaKnightDrop_PostColl(RdWork* p) {
    rdDrop_PostColl(p);
    if (rdMetaKnightSpinTurn_CheckEnter(p) != 0) return;
}

void rdMetaKnightDrop_Cam(struct RdWork* p) {
    rdDrop_Cam(p);
}
