#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/rdstate.h"

s32 rdKirbyAccelF_CheckEnter(RdWork* o) {
    if (Rider_IsMachineDashApplied(o)) {
        rdKirbyAccelF_Enter(o);
        return 1;
    }
    return 0;
}

void rdKirbyAccelF_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDKIRBY_ACCELF, -1, 0x40, 0.0f, 1.0f, 0.0f);
    p->turn_motion = 0xD;
    rdAccelF_Enter(p);
    (p->mv.co.flick_right_frames) = (p->mv.co.flick_left_frames) = 0xFE;
}

void rdKirbyAccelF_Anim(RdWork* p) {
    rdAccelF_Anim(p);
}

void rdKirbyAccelF_Input(RdWork* p) {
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

void rdKirbyAccelF_Phys(RdWork* p) {
    rdAccelF_Phys(p);
}

void rdKirbyAccelF_Coll(RdWork* p) {
    rdAccelF_Coll();
}

void rdKirbyAccelF_PostColl(RdWork* p) {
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
    if (Rider_IsMachineDashApplied(p) != 0) {
        return;
    }
    rdKirbyAccelFEnd_Enter(p);
}

void rdKirbyAccelF_Cam(RdWork* p) {
    rdAccelF_Cam(p);
}
