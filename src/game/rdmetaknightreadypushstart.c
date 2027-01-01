#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"

s32 rdMetaKnightReadyPushStart_CheckEnter(RdWork* p) {
    if (p->button & 0x100) {
        rdMetaKnightReadyPushStart_Enter(p);
        return 1;
    }
    return 0;
}

void rdMetaKnightReadyPushStart_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDMETAKNIGHT_READYPUSHSTART, -1, 0x0, 0.0f, 1.0f, 0.0f);
    rdMetaKnightReadyPush_HoldCharge(p);
}

void rdMetaKnightReadyPushStart_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdMetaKnightReadyPush_Enter(p);
    }
}

void rdMetaKnightReadyPushStart_Input(RdWork* p) {
    rdMetaKnightReadyPush_HoldCharge(p);
    if (rdMetaKnightReadyPushEnd_CheckEnter(p) != 0) return;
}

void rdMetaKnightReadyPushStart_Phys(struct RdWork* p) {
    rdMetaKnightReadyPush_Phys(p);
}

void rdMetaKnightReadyPushStart_Coll(struct RdWork* p) {
    rdMetaKnightReadyPush_Coll(p);
}

void rdMetaKnightReadyPushStart_PostColl(struct RdWork* p) {
    rdMetaKnightReadyPush_PostColl(p);
}

void rdMetaKnightReadyPushStart_Cam(struct RdWork* p) {
    rdMetaKnightReadyPush_Cam(p);
}
