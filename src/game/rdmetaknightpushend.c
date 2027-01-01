#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"
#include "game/mpcoll.h"

s32 rdMetaKnightPushEnd_CheckEnter(RdWork* p) {
    if (!(p->button & 0x100)) {
        rdMetaKnightPushEnd_EnterAtStart(p);
        return 1;
    }
    return 0;
}

static void pushEnd(RdWork* p, f32 f) {
    Rider_ActionStateChange(p, RDMETAKNIGHT_PUSHEND, -1, 0, f, 1.0f, 0.0f);
    rdRun_Input(p);
}

void rdMetaKnightPushEnd_EnterAtStart(RdWork* p) {
    pushEnd(p, 0.0f);
}

void rdMetaKnightPushEnd_Enter(RdWork* p, f32 f) {
    pushEnd(p, f);
}

void rdMetaKnightPushEnd_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        p->spring_input_delay = p->attr.metaknight->push_end_spring_delay;
        rdMetaKnight_EnterDefaultState(p);
    }
}

void rdMetaKnightPushEnd_Input(RdWork* p) {
    rdRun_Input(p);
    if (rdMetaKnightPushStart_CheckEnter(p) != 0) return;
}

void rdMetaKnightPushEnd_Phys(struct RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdMetaKnightPushEnd_Coll(struct RdWork* p) {
    rdMetaKnightPush_Coll(p);
}

void rdMetaKnightPushEnd_PostColl(RdWork* p) {
    rdMetaKnightPush_PostColl(p);
    if (rdMetaKnightSpinTurn_CheckEnter(p) != 0) return;
    if (rdMetaKnightAccelF_CheckEnter(p) != 0) return;
    if (rdMetaKnightAccelN_CheckEnter(p) != 0) return;
}

void rdMetaKnightPushEnd_Cam(RdWork* p) {
    rdMetaKnightPush_Cam(p);
}
