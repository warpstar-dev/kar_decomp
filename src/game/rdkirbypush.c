#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"

static void push(RdWork* p, s32 b, f32 f) {
    Rider_ActionStateChange(p, RDKIRBY_PUSH, -1, 0x40, f, 1.0f, 0.0f);
    if (b != 0) {
        p->charging = 1;
        p->trigger_cb = rdKirbyPush_UpdateMotionCapsule;
        p->attack_cb = rdKirbyPush_TryInhale;
    }
    p->turn_motion = 0x65;
    rdKirbyPush_UpdateTurnBlend(p);
}

void rdKirbyPush_EnterAtStart(RdWork* p, s32 b) {
    push(p, b, 0.0f);
}

void rdKirbyPush_Enter(RdWork* p, s32 b, f32 f) {
    push(p, b, f);
}

void rdKirbyPush_UpdateTurnBlend(RdWork* p) {
    Rider_UpdateTurnBlend(p, 0x66, 0x67);
}

void rdKirbyPush_Anim(RdWork* p) {
    if (p->wing) {
        rdPush_Anim(p, 0x66, 0x67, p->attr.kirby->push_anim_scale);
    } else {
        Rider_UpdateTurnBlend(p, 0x66, 0x67);
    }
}

void rdKirbyPush_Input(RdWork* p) {
    rdPush_Input(p);
    if (rdKirbyGetOff_CheckEnter(p) != 0) return;
    if (rdKirbyTornadoSpinStart_CheckEnter(p) != 0) return;
    if (rdKirbyPushEnd_CheckEnter(p) != 0) return;
}

void rdKirbyPush_Phys(RdWork* p) {
    rdPush_Phys(p);
}

void rdKirbyPush_Coll(RdWork* p) {
    rdPush_Coll(p);
}

void rdKirbyPush_PostColl(RdWork* p) {
    rdPush_PostColl(p);
    if (rdKirbyTornadoSpin_CheckEnter(p) != 0) return;
    if (rdKirbySpinTurn_CheckEnter(p) != 0) return;
    if (Rider_IsMachineRunPushForward(p) != 0) {
        rdKirbyPushForward_Enter(p);
    }
}

void rdKirbyPush_UpdateMotionCapsule(RdWork* p) {
    Rider_UpdateMotionCapsule(p);
}

void rdKirbyPush_TryInhale(RdWork* p) {
    Rider_TryStartInhale(p);
}

void rdKirbyPush_Cam(RdWork* p) {
    rdPush_Cam(p);
}
