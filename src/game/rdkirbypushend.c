#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"

s32 rdKirbyPushEnd_CheckEnter(RdWork* p) {
    if (!(p->button & 0x100)) {
        rdKirbyPushEnd_EnterAtStart(p);
        return 1;
    }
    return 0;
}

static void pushEnd(RdWork* p, f32 f) {
    Rider_ActionStateChange(p, RDKIRBY_PUSHEND, -1, 0, f, 1.0f, 0.0f);
    Rider_CopyInputToMachine(p);
}

void rdKirbyPushEnd_EnterAtStart(RdWork* p) {
    pushEnd(p, 0.0f);
}

void rdKirbyPushEnd_Enter(RdWork* p, f32 f) {
    pushEnd(p, f);
}

void rdKirbyPushEnd_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        p->spring_input_delay = p->attr.kirby->push_end_spring_delay;
        rdKirby_EnterDefaultState(p);
    }
}

void rdKirbyPushEnd_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
    if (rdKirbyPushStart_CheckEnter(p) != 0) {
        return;
    }
}

void rdKirbyPushEnd_Phys(RdWork* p) {
    rdKirbyPush_Phys(p);
}

void rdKirbyPushEnd_Coll(RdWork* p) {
    rdKirbyPush_Coll(p);
    if (rdKirbyTornadoSpin_CheckEnter(p) != 0) return;
    if (rdKirbySpinTurn_CheckEnter(p) != 0) return;
}

void rdKirbyPushEnd_PostColl(RdWork* p) {
    rdKirbyPush_PostColl(p);
    if (rdKirbyAccelF_CheckEnter(p) != 0) return;
    if (rdKirbyAccelN_CheckEnter(p) != 0) return;
}

void rdKirbyPushEnd_Cam(RdWork* p) {
    rdKirbyPush_Cam(p);
}
