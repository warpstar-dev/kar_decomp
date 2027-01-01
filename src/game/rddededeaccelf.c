#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/rdstate.h"

s32 rdDededeAccelF_CheckEnter(RdWork* p) {
    if (Rider_IsMachineDashApplied(p) != 0) {
        rdDededeAccelF_Enter(p);
        return 1;
    }
    return 0;
}

void rdDededeAccelF_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDDEDEDE_ACCELF, -1, 0x40, 0.0f, 1.0f, 0.0f);
    p->turn_motion = 13;
    rdAccelF_Enter(p);
    rdDedede_ResetFace(p);
    rdDedede_UpdateFace(p);
    p->mv.co.flick_right_frames = p->mv.co.flick_left_frames = 0xFE;
}

void rdDededeAccelF_Anim(RdWork* p) {
    rdAccelF_Anim(p);
    rdDedede_UpdateFace(p);
}

void rdDededeAccelF_Input(RdWork* p) {
    rdAccelF_Input(p);
    if (rdDededePushStart_CheckEnter(p) != 0) return;
    Rider_UpdateQuickSpinTimers(p);
    if (rdDededeQuickSpinTurn_CheckEnter(p) != 0) return;
}

void rdDededeAccelF_Phys(RdWork* p) {
    rdAccelF_Phys(p);
}

void rdDededeAccelF_Coll(RdWork* p) {
    rdAccelF_Coll();
}

void rdDededeAccelF_PostColl(RdWork* p) {
    rdAccelF_PostColl(p);
    if (rdDededeSpinTurn_CheckEnter(p) != 0) return;
    if (rdDededeFly_CheckEnter(p) != 0) return;
    if (Rider_IsMachineDashApplied(p) != 0) return;
    rdDededeAccelFEnd_Enter(p);
}

void rdDededeAccelF_Cam(RdWork* p) {
    rdAccelF_Cam(p);
}
