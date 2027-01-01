#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"

s32 rdDededeReadyPushStart_CheckEnter(RdWork* p) {
    if (p->button & 0x100) {
        rdDededeReadyPushStart_Enter(p);
        return 1;
    }
    return 0;
}

void rdDededeReadyPushStart_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDDEDEDE_READYPUSHSTART, -1, 0x0, 0.0f, 1.0f, 0.0f);
    rdDededeReadyPush_HoldCharge(p);
}

void rdDededeReadyPushStart_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdDededeReadyPush_Enter(p);
    }
}

void rdDededeReadyPushStart_Input(RdWork* p) {
    rdDededeReadyPush_HoldCharge(p);
    if (rdDededeReadyPushEnd_CheckEnter(p) != 0) return;
}

void rdDededeReadyPushStart_Phys(RdWork* p) {
    rdDededeReadyPush_Phys(p);
}

void rdDededeReadyPushStart_Coll(RdWork* p) {
    rdDededeReadyPush_Coll(p);
}

void rdDededeReadyPushStart_PostColl(RdWork* p) {
    rdDededeReadyPush_PostColl(p);
}

void rdDededeReadyPushStart_Cam(RdWork* p) {
    rdDededeReadyPush_Cam(p);
}
