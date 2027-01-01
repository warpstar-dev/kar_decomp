#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"

static void push(RdWork* p, f32 f) {
    Rider_ActionStateChange(p, RDMETAKNIGHT_PUSH, -1, 0x40, f, 1.0f, 0.0f);
    p->turn_motion = 0x65;
    rdMetaKnightPush_UpdateTurnBlend(p);
}

void rdMetaKnightPush_EnterAtStart(RdWork* p) {
    push(p, 0.0f);
}

void rdMetaKnightPush_Enter(RdWork* p, f32 f) {
    push(p, f);
}

void rdMetaKnightPush_UpdateTurnBlend(RdWork* p) {
    Rider_UpdateTurnBlend(p, 0x66, 0x67);
}

void rdMetaKnightPush_Anim(RdWork* p) {
    rdPush_Anim(p, 0x66, 0x67, p->attr.metaknight->push_anim_scale);
}

void rdMetaKnightPush_Input(RdWork* p) {
    rdPush_Input(p);
    if (rdMetaKnightPushEnd_CheckEnter(p) != 0) return;
}

void rdMetaKnightPush_Phys(struct RdWork* p) {
    rdPush_Phys(p);
}

void rdMetaKnightPush_Coll(struct RdWork* p) {
    rdPush_Coll(p);
}

void rdMetaKnightPush_PostColl(RdWork* p) {
    rdPush_PostColl(p);
    if (rdMetaKnightSpinTurn_CheckEnter(p) != 0) return;
    if (Rider_IsMachineRunPushForward(p) != 0) {
        rdMetaKnightPushForward_Enter(p);
    }
}

void rdMetaKnightPush_Cam(struct RdWork* p) {
    rdPush_Cam(p);
}
