#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"

s32 rdDededeDrop_CheckEnter(RdWork* p) {
    if (Rider_IsMachineBadLanding(p) != 0) {
        rdDededeDrop_Enter(p);
        return 1;
    }
    return 0;
}

s32 rdDededeDrop_MotionTable[] = { 25, 26, 27, 0 };

void rdDededeDrop_Enter(RdWork* p) {
    Rider_ActionStateChange(p, 0x31, rdDededeDrop_MotionTable[Rider_GetMachineDropLevel(p)], 0, 0.0f, 1.0f, 0.0f);
}

void rdDededeDrop_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdDedede_EnterDefaultState(p);
    } else {
        rdDrop_Anim(p);
    }
}

void rdDededeDrop_Input(RdWork* p) {
    rdDrop_Input(p);
    if (rdDededePushStart_CheckEnter(p) != 0) return;
}

void rdDededeDrop_Phys(RdWork* p) {
    rdDrop_Phys(p);
}

void rdDededeDrop_Coll(RdWork* p) {
    rdDrop_Coll();
}

void rdDededeDrop_PostColl(RdWork* p) {
    rdDrop_PostColl(p);
    if (rdDededeSpinTurn_CheckEnter(p) != 0) return;
}

void rdDededeDrop_Cam(RdWork* p) {
    rdDrop_Cam(p);
}
