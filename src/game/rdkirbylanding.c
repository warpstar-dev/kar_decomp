#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"

s32 rdKirbyLanding_CheckEnter(RdWork* o) {
    if (Rider_IsMachinePerfectLanding(o)) {
        rdKirbyLanding_Enter(o);
        return 1;
    }
    return 0;
}

void rdKirbyLanding_Enter(RdWork* p) {
    Rider_ActionStateChange(p, 0x6A, -1, 0, 0.0f, 1.0f, 0.0f);
}

void rdKirbyLanding_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirby_EnterDefaultState(p);
    } else {
        rdLanding_Anim(p);
    }
}

void rdKirbyLanding_Input(RdWork* p) {
    rdLanding_Input(p);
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

void rdKirbyLanding_Phys(RdWork* p) {
    rdLanding_Phys(p);
}

void rdKirbyLanding_Coll(RdWork* p) {
    rdLanding_Coll();
}

void rdKirbyLanding_PostColl(RdWork* p) {
    rdLanding_PostColl(p);
    if (rdKirbyTornadoSpin_CheckEnter(p) != 0) {
        return;
    }
    if (rdKirbySpinTurn_CheckEnter(p) != 0) {
        return;
    }
}

void rdKirbyLanding_Cam(RdWork* p) {
    rdLanding_Cam(p);
}
