#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"

s32 rdKirbyReadyPushStart_CheckEnter(RdWork* p) {
    if (p->button & 0x100) {
        rdKirbyReadyPushStart_Enter(p);
        return 1;
    }
    return 0;
}

void rdKirbyReadyPushStart_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDKIRBY_READYPUSHSTART, -1, 0, 0.0f, 1.0f, 0.0f);
    Rider_ActivateMotionCapsule(p, &p->attr.kirby->push_coll);
    rdKirbyReadyPush_HoldCharge(p);
}

void rdKirbyReadyPushStart_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirbyReadyPush_Enter(p);
    }
}

void rdKirbyReadyPushStart_Input(RdWork* p) {
    rdKirbyReadyPush_HoldCharge(p);
    if (rdKirbyReadyPushEnd_CheckEnter(p) != 0) {
        return;
    }
}

void rdKirbyReadyPushStart_Phys(RdWork* p) {
    rdKirbyReadyPush_Phys(p);
}

void rdKirbyReadyPushStart_Coll(RdWork* p) {
    rdKirbyReadyPush_Coll(p);
}

void rdKirbyReadyPushStart_PostColl(RdWork* p) {
    rdKirbyReadyPush_PostColl(p);
}

void rdKirbyReadyPushStart_Cam(RdWork* p) {
    rdKirbyReadyPush_Cam(p);
}
