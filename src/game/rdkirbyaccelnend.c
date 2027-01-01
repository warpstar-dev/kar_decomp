#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"

void rdKirbyAccelNEnd_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDKIRBY_ACCELNEND, -1, 0, 0.0f, 1.0f, 0.0f);
    p->mv.co.flick_right_frames = p->mv.co.flick_left_frames = 0xFE;
}

void rdKirbyAccelNEnd_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirby_EnterDefaultState(p);
    }
}

void rdKirbyAccelNEnd_Input(RdWork* p) {
    rdAccelN_Input(p);
    if (rdKirbyPlasmaChargeStart_CheckEnter(p) != 0) {
        return;
    }
    if (rdKirbyPushStart_CheckEnter(p) != 0) {
        return;
    }
    Rider_UpdateQuickSpinTimers(p);
    if (rdKirbyTornadoSpinStart_CheckEnterByInput(p) != 0) {
        return;
    }
    if (rdKirbyQuickSpinTurn_CheckEnter(p) != 0) {
        return;
    }
}

void rdKirbyAccelNEnd_Phys(RdWork* p) {
    rdAccelN_Phys(p);
}

void rdKirbyAccelNEnd_Coll(RdWork* p) {
    rdAccelN_Coll();
}

void rdKirbyAccelNEnd_PostColl(RdWork* p) {
    rdAccelN_PostColl(p);
    if (rdKirbyTornadoSpin_CheckEnter(p) != 0) {
        return;
    }
    if (rdKirbySpinTurn_CheckEnter(p) != 0) {
        return;
    }
    if (rdKirbyFly_CheckEnter(p) != 0) {
        return;
    }
}

void rdKirbyAccelNEnd_Cam(RdWork* p) {
    rdAccelN_Cam(p);
}
