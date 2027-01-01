#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/rdstate.h"

s32 rdKirbyAccelN_CheckEnter(RdWork* p) {
    if (Rider_IsMachineBoostApplied(p) != 0) {
        rdKirbyAccelN_Enter(p);
        return 1;
    }
    return 0;
}

void rdKirbyAccelN_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDKIRBY_ACCELN, -1, 0x40, 0.0f, 1.0f, 0.0f);
    p->turn_motion = 9;
    rdAccelN_Enter(p);
    p->mv.co.flick_right_frames = p->mv.co.flick_left_frames = 0xFE;
}

void rdKirbyAccelN_Anim(RdWork* p) {
    rdAccelN_Anim(p);
}

void rdKirbyAccelN_Input(RdWork* p) {
    rdAccelN_Input(p);
    if (rdKirbyPlasmaChargeStart_CheckEnter(p) != 0) return;
    if (rdKirbyPushStart_CheckEnter(p) != 0) return;
    Rider_UpdateQuickSpinTimers(p);
    if (rdKirbyTornadoSpinStart_CheckEnterByInput(p) != 0) return;
    if (rdKirbyQuickSpinTurn_CheckEnter(p) != 0) return;
}

void rdKirbyAccelN_Phys(RdWork* p) {
    rdAccelN_Phys(p);
}

void rdKirbyAccelN_Coll(RdWork* p) {
    rdAccelN_Coll();
}

void rdKirbyAccelN_PostColl(RdWork* p) {
    rdAccelN_PostColl(p);
    if (rdKirbyTornadoSpin_CheckEnter(p) != 0) return;
    if (rdKirbySpinTurn_CheckEnter(p) != 0) return;
    if (rdKirbyFly_CheckEnter(p) != 0) return;
    if (Rider_IsMachineBoostApplied(p) != 0) return;
    rdKirbyAccelNEnd_Enter(p);
}

void rdKirbyAccelN_Cam(RdWork* p) {
    rdAccelN_Cam(p);
}
