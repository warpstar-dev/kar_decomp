#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/rdstate.h"

s32 rdDededeAccelN_CheckEnter(RdWork* p) {
    if (Rider_IsMachineBoostApplied(p) != 0) {
        rdDededeAccelN_Enter(p);
        return 1;
    }
    return 0;
}

void rdDededeAccelN_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDDEDEDE_ACCELN, -1, 0x40, 0.0f, 1.0f, 0.0f);
    p->turn_motion = 9;
    rdAccelN_Enter(p);
    rdDedede_ResetFace(p);
    rdDedede_UpdateFace(p);
    p->mv.co.flick_right_frames = p->mv.co.flick_left_frames = 0xFE;
}

void rdDededeAccelN_Anim(RdWork* p) {
    rdAccelN_Anim(p);
    rdDedede_UpdateFace(p);
}

void rdDededeAccelN_Input(RdWork* p) {
    rdAccelN_Input(p);
    if (rdDededePushStart_CheckEnter(p) != 0) return;
    Rider_UpdateQuickSpinTimers(p);
    if (rdDededeQuickSpinTurn_CheckEnter(p) != 0) return;
}

void rdDededeAccelN_Phys(RdWork* p) {
    rdAccelN_Phys(p);
}

void rdDededeAccelN_Coll(RdWork* p) {
    rdAccelN_Coll();
}

void rdDededeAccelN_PostColl(RdWork* p) {
    rdAccelN_PostColl(p);
    if (rdDededeSpinTurn_CheckEnter(p) != 0) return;
    if (rdDededeFly_CheckEnter(p) != 0) return;
    if (Rider_IsMachineBoostApplied(p) != 0) return;
    rdDededeAccelNEnd_Enter(p);
}

void rdDededeAccelN_Cam(RdWork* p) {
    rdAccelN_Cam(p);
}
