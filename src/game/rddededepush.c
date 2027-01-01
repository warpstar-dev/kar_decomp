#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"

static void push(RdWork* p, f32 f) {
    Rider_ActionStateChange(p, RDDEDEDE_PUSH, -1, 0x40, f, 1.0f, 0.0f);
    p->turn_motion = 0x65;
    rdDedede_ResetFace(p);
    rdDededePush_UpdateTurnBlend(p);
}

void rdDededePush_EnterAtStart(RdWork* p) {
    push(p, 0.0f);
}

void rdDededePush_Enter(RdWork* p, f32 f) {
    push(p, f);
}

void rdDededePush_UpdateTurnBlend(RdWork* p) {
    Rider_UpdateTurnBlend(p, 0x66, 0x67);
    rdDedede_UpdateFace(p);
}

void rdDededePush_Anim(RdWork* p) {
    Rider_UpdateTurnBlend(p, 0x66, 0x67);
    rdDedede_UpdateFace(p);
}

void rdDededePush_Input(RdWork* p) {
    rdPush_Input(p);
    if (rdDededePushEnd_CheckEnter(p) != 0) return;
}

void rdDededePush_Phys(RdWork* p) {
    rdPush_Phys(p);
}

void rdDededePush_Coll(RdWork* p) {
    rdPush_Coll(p);
}

void rdDededePush_PostColl(RdWork* p) {
    rdPush_PostColl(p);
    if (rdDededeSpinTurn_CheckEnter(p) != 0) return;
    if (Rider_IsMachineRunPushForward(p) != 0) {
        rdDededePushForward_Enter(p);
    }
}

void rdDededePush_Cam(RdWork* p) {
    rdPush_Cam(p);
}
