#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"

s32 rdDededePushStart_CheckEnter(RdWork* p) {
    if (p->button & 0x100) {
        rdDededePushStart_EnterAtStart(p);
        return 1;
    }
    return 0;
}

static void pushStart(RdWork* p, f32 f) {
    Rider_ActionStateChange(p, RDDEDEDE_PUSHSTART, -1, 0x0, f, 1.0f, 0.0f);
    rdPush_Input(p);
}

void rdDededePushStart_EnterAtStart(RdWork* p) {
    pushStart(p, 0.0f);
}

void rdDededePushStart_Enter(RdWork* p, f32 f) {
    pushStart(p, f);
}

void rdDededePushStart_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdDededePush_EnterAtStart(p);
    }
}

void rdDededePushStart_Input(RdWork* p) {
    rdPush_Input(p);
    if (rdDededePushEnd_CheckEnter(p) != 0) return;
}

void rdDededePushStart_Phys(RdWork* p) {
    rdDededePush_Phys(p);
}

void rdDededePushStart_Coll(RdWork* p) {
    rdDededePush_Coll(p);
}

void rdDededePushStart_PostColl(RdWork* p) {
    rdDededePush_PostColl(p);
    if (rdDededeSpinTurn_CheckEnter(p) != 0) return;
}

void rdDededePushStart_Cam(RdWork* p) {
    rdDededePush_Cam(p);
}
