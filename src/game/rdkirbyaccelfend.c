#include "types.h"
#include "game/rider.h"
#include "game/rdstate.h"
#include "game/rdwork.h"

void rdKirbyAccelFEnd_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDKIRBY_ACCELFEND, -1, 0, 0.0f, 1.0f, 0.0f);
    p->mv.co.flick_right_frames = p->mv.co.flick_left_frames = 0xFE;
}

void rdKirbyAccelFEnd_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirby_EnterDefaultState(p);
    }
}

void rdKirbyAccelFEnd_Input(RdWork* p) {
    rdAccelF_Input(p);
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

void rdKirbyAccelFEnd_Phys(RdWork* p) {
    rdAccelF_Phys(p);
}

void rdKirbyAccelFEnd_Coll(RdWork* p) {
    rdAccelF_Coll();
}

void rdKirbyAccelFEnd_PostColl(RdWork* p) {
    rdAccelF_PostColl(p);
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

void rdKirbyAccelFEnd_Cam(RdWork* p) {
    rdAccelF_Cam(p);
}
