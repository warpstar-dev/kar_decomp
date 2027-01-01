#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"

s32 rdKirbyDrop_CheckEnter(RdWork* o) {
    if (Rider_IsMachineBadLanding(o)) {
        rdKirbyDrop_Enter(o);
        return 1;
    }
    return 0;
}

s32 rdKirbyDrop_MotionTable[] = { 25, 26, 27, 0 };

void rdKirbyDrop_Enter(RdWork* p) {
    Rider_ActionStateChange(p, 0x6B, rdKirbyDrop_MotionTable[Rider_GetMachineDropLevel(p)], 0, 0.0f, 1.0f, 0.0f);
}

void rdKirbyDrop_Anim(RdWork* p) {
    if (Rider_IsMachineBadLanding(p) == 0) {
        rdKirby_EnterDefaultState(p);
    } else {
        rdDrop_Anim(p);
    }
}

void rdKirbyDrop_Input(RdWork* p) {
    rdDrop_Input(p);
    if (rdKirbyPlasmaChargeStart_CheckEnter(p) != 0) {
        return;
    }
    if (rdKirbyPushStart_CheckEnter(p) != 0) {
        return;
    }
}

void rdKirbyDrop_Phys(RdWork* p) {
    rdDrop_Phys(p);
}

void rdKirbyDrop_Coll(RdWork* p) {
    rdDrop_Coll();
}

void rdKirbyDrop_PostColl(RdWork* p) {
    rdDrop_PostColl(p);
    if (rdKirbyTornadoSpin_CheckEnter(p) != 0) {
        return;
    }
    if (rdKirbySpinTurn_CheckEnter(p) != 0) {
        return;
    }
}

void rdKirbyDrop_Cam(RdWork* p) {
    rdDrop_Cam(p);
}
