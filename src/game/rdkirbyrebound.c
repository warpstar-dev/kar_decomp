#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"

s32 rdKirbyRebound_CheckEnter(RdWork* o) {
    if (Rider_IsMachineLanding(o)) {
        rdKirbyRebound_Enter(o);
        return 1;
    }
    return 0;
}

s32 rdKirbyRebound_MotionTable[][2] = {
    { 19, 20 },
    { 17, 18 },
    { 21, 22 },
    { 23, 24 },
};

/* the anim-table lookup; `volatile` on row only keeps the original's instruction order */
static inline s32 getAnim(volatile s32 row, s32 col)
{
    return rdKirbyRebound_MotionTable[row][col];
}

void rdKirbyRebound_Enter(RdWork* rider)
{
    s32 row = Rider_GetMachineLandSlopeDir(rider);
    s32 col = Rider_GetMachineLandSteep(rider);

    Rider_ActionStateChange(rider, 0x69, getAnim(row, col), 0, 0.0f, 1.0f, 0.0f);
}

void rdKirbyRebound_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirby_EnterDefaultState(p);
    } else {
        rdRebound_Anim(p);
    }
}

void rdKirbyRebound_Input(RdWork* p) {
    rdRebound_Input(p);
    if (rdKirbyPlasmaChargeStart_CheckEnter(p) != 0) {
        return;
    }
    if (rdKirbyPushStart_CheckEnter(p) != 0) {
        return;
    }
    Rider_UpdateQuickSpinTimers(p);
    if (rdKirbyTornadoSpinStart_CheckEnterByInput(p) != 0) {
        return;
    }
    if (rdKirbyQuickSpinTurn_CheckEnter(p) != 0) {
        return;
    }
}

void rdKirbyRebound_Phys(RdWork* p) {
    rdRebound_Phys(p);
}

void rdKirbyRebound_Coll(RdWork* p) {
    rdRebound_Coll();
}

void rdKirbyRebound_PostColl(RdWork* p) {
    rdRebound_PostColl(p);
    if (rdKirbyTornadoSpin_CheckEnter(p) != 0) {
        return;
    }
    if (rdKirbySpinTurn_CheckEnter(p) != 0) {
        return;
    }
}

void rdKirbyRebound_Cam(RdWork* p) {
    rdRebound_Cam(p);
}
