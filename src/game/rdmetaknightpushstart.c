#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"

s32 rdMetaKnightPushStart_CheckEnter(RdWork* p) {
    if (p->button & 0x100) {
        rdMetaKnightPushStart_EnterAtStart(p);
        return 1;
    }
    return 0;
}

static void pushStart(RdWork* p, f32 f) {
    Rider_ActionStateChange(p, RDMETAKNIGHT_PUSHSTART, -1, 0x0, f, 1.0f, 0.0f);
    rdPush_Input(p);
}

void rdMetaKnightPushStart_EnterAtStart(RdWork* p) {
    pushStart(p, 0.0f);
}

void rdMetaKnightPushStart_Enter(RdWork* p, f32 f) {
    pushStart(p, f);
}

void rdMetaKnightPushStart_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdMetaKnightPush_EnterAtStart(p);
    }
}

void rdMetaKnightPushStart_Input(RdWork* p) {
    rdPush_Input(p);
    if (rdMetaKnightPushEnd_CheckEnter(p) != 0) return;
}

void rdMetaKnightPushStart_Phys(RdWork* p) {
    rdMetaKnightPush_Phys(p);
}

void rdMetaKnightPushStart_Coll(struct RdWork* p) {
    rdMetaKnightPush_Coll(p);
}

void rdMetaKnightPushStart_PostColl(RdWork* p) {
    rdMetaKnightPush_PostColl(p);
    if (rdMetaKnightSpinTurn_CheckEnter(p) != 0) return;
}

void rdMetaKnightPushStart_Cam(RdWork* p) {
    rdMetaKnightPush_Cam(p);
}
