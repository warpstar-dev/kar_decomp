#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"

s32 rdDededeRebound_CheckEnter(RdWork* p) {
    if (Rider_IsMachineLanding(p) != 0) {
        rdDededeRebound_Enter(p);
        return 1;
    }
    return 0;
}

s32 rdDededeRebound_MotionTable[][2] = {
    { 19, 20 },
    { 17, 18 },
    { 21, 22 },
    { 23, 24 },
};

/* the anim-table lookup; `volatile` on row only keeps the original's instruction order */
static inline s32 getAnim(volatile s32 row, s32 col)
{
    return rdDededeRebound_MotionTable[row][col];
}

void rdDededeRebound_Enter(RdWork* rider)
{
    s32 row = Rider_GetMachineLandSlopeDir(rider);
    s32 col = Rider_GetMachineLandSteep(rider);

    Rider_ActionStateChange(rider, 0x2f, getAnim(row, col), 0, 0.0f, 1.0f, 0.0f);
}

void rdDededeRebound_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdDededeRun_Enter(p);
    } else {
        rdRebound_Anim(p);
    }
}

void rdDededeRebound_Input(RdWork* p) {
    rdRebound_Input(p);
    if (rdDededePushStart_CheckEnter(p) != 0) return;
    Rider_UpdateQuickSpinTimers(p);
    if (rdDededeQuickSpinTurn_CheckEnter(p) != 0) return;
}

void rdDededeRebound_Phys(RdWork* p) {
    rdRebound_Phys(p);
}

void rdDededeRebound_Coll(RdWork* p) {
    rdRebound_Coll();
}

void rdDededeRebound_PostColl(RdWork* p) {
    rdRebound_PostColl(p);
    if (rdDededeSpinTurn_CheckEnter(p) != 0) return;
}

void rdDededeRebound_Cam(RdWork* p) {
    rdRebound_Cam(p);
}
