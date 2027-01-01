#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"

s32 rdDededePushEnd_CheckEnter(RdWork* p) {
    if (!(p->button & 0x100)) {
        rdDededePushEnd_EnterAtStart(p);
        return 1;
    }
    return 0;
}

static void pushEnd(RdWork* p, f32 f) {
    Rider_ActionStateChange(p, RDDEDEDE_PUSHEND, -1, 0x0, f, 1.0f, 0.0f);
    rdRun_Input(p);
}

void rdDededePushEnd_EnterAtStart(RdWork* p) {
    pushEnd(p, 0.0f);
}

void rdDededePushEnd_Enter(RdWork* p, f32 f) {
    pushEnd(p, f);
}

void rdDededePushEnd_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        p->spring_input_delay = p->attr.dedede->push_end_spring_delay;
        rdDedede_EnterDefaultState(p);
    }
}

void rdDededePushEnd_Input(RdWork* p) {
    rdRun_Input(p);
    if (rdDededePushStart_CheckEnter(p) != 0) return;
}

void rdDededePushEnd_Phys(RdWork* p) {
    rdDededePush_Phys(p);
}

void rdDededePushEnd_Coll(RdWork* p) {
    rdDededePush_Coll(p);
}

void rdDededePushEnd_PostColl(RdWork* p) {
    rdDededePush_PostColl(p);
    if (rdDededeSpinTurn_CheckEnter(p) != 0) return;
    if (rdDededeAccelF_CheckEnter(p) != 0) return;
    if (rdDededeAccelN_CheckEnter(p) != 0) return;
}

void rdDededePushEnd_Cam(RdWork* p) {
    rdDededePush_Cam(p);
}
