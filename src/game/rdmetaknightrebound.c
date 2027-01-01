#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"

s32 rdMetaKnightRebound_CheckEnter(RdWork* p) {
    if (Rider_IsMachineLanding(p)) {
        rdMetaKnightRebound_Enter(p);
        return 1;
    }
    return 0;
}

s32 rdMetaKnightRebound_MotionTable[][2] = {
    { 19, 20 },
    { 17, 18 },
    { 21, 22 },
    { 23, 24 },
};

/* the anim-table lookup; `volatile` on row only keeps the original's instruction order */
static inline s32 getAnim(volatile s32 row, s32 col)
{
    return rdMetaKnightRebound_MotionTable[row][col];
}

void rdMetaKnightRebound_Enter(struct RdWork* rider)
{
    s32 row = Rider_GetMachineLandSlopeDir(rider);
    s32 col = Rider_GetMachineLandSteep(rider);

    Rider_ActionStateChange(rider, 0x30, getAnim(row, col), 0, 0.0f, 1.0f, 0.0f);
}

void rdMetaKnightRebound_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdMetaKnightRun_Enter(p);
    } else {
        rdRebound_Anim(p);
    }
}

void rdMetaKnightRebound_Input(RdWork* p) {
    rdRebound_Input(p);
    if (rdMetaKnightPushStart_CheckEnter(p) != 0) return;
    Rider_UpdateQuickSpinTimers(p);
    if (rdMetaKnightQuickSpinTurn_CheckEnter(p) != 0) return;
}

void rdMetaKnightRebound_Phys(RdWork* p) {
    rdRebound_Phys(p);
}

void rdMetaKnightRebound_Coll(struct RdWork* p) {
    rdRebound_Coll();
}

void rdMetaKnightRebound_PostColl(RdWork* p) {
    rdRebound_PostColl(p);
    if (rdMetaKnightSpinTurn_CheckEnter(p) != 0) return;
}

void rdMetaKnightRebound_Cam(struct RdWork* p) {
    rdRebound_Cam(p);
}
