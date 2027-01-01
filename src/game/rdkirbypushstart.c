#include "types.h"
#include "game/rider.h"
#include "game/flagbits.h"
#include "game/rdwork.h"
#include "game/rdstate.h"

s32 rdKirbyPushStart_CheckEnter(RdWork* p) {
    if (rdKirbyPlasmaChargeStart_CheckEnter(p) != 0) {
        return 1;
    }
    if (p->button & 0x100) {
        rdKirbyPushStart_EnterAtStart(p, (p->trigger >> 8) & 1);
        return 1;
    }
    return 0;
}

static void pushStart(RdWork* p, s32 b, f32 f) {
    Rider_ActionStateChange(p, RDKIRBY_PUSHSTART, -1, 0, f, 1.0f, 0.0f);
    if (b != 0 && p->copy_kind == COPYKIND_NONE && !p->copy_shuffle) {
        p->charging = 1;
        p->trigger_cb = rdKirbyPushStart_UpdateMotionCapsule;
        p->attack_cb = rdKirbyPushStart_TryInhale;
        Rider_ActivateMotionCapsule(p, &p->attr.kirby->push_coll);
    }
    rdPush_Input(p);
}

void rdKirbyPushStart_EnterAtStart(RdWork* p, s32 b) {
    pushStart(p, b, 0.0f);
}

void rdKirbyPushStart_Enter(RdWork* p, s32 b, f32 f) {
    pushStart(p, b, f);
}

void rdKirbyPushStart_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirbyPush_EnterAtStart(p, p->charging);
    }
}

void rdKirbyPushStart_Input(RdWork* p) {
    rdPush_Input(p);
    if (rdKirbyPushEnd_CheckEnter(p) != 0) {
        return;
    }
}

void rdKirbyPushStart_Phys(RdWork* p) {
    rdKirbyPush_Phys(p);
}

void rdKirbyPushStart_Coll(RdWork* p) {
    rdKirbyPush_Coll(p);
}

void rdKirbyPushStart_PostColl(RdWork* p) {
    rdKirbyPush_PostColl(p);
    if (rdKirbyTornadoSpin_CheckEnter(p) != 0) return;
    if (rdKirbySpinTurn_CheckEnter(p) != 0) return;
}

void rdKirbyPushStart_UpdateMotionCapsule(RdWork* p) {
    rdKirbyPush_UpdateMotionCapsule(p);
}

void rdKirbyPushStart_TryInhale(RdWork* p) {
    rdKirbyPush_TryInhale(p);
}

void rdKirbyPushStart_Cam(RdWork* p) {
    rdKirbyPush_Cam(p);
}
