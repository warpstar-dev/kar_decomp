#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/rdstate.h"

s32 rdDededeFly_CheckEnter(RdWork* p) {
    if (Rider_GetMachineGroundOrAir(p) == 1) {
        rdDededeFly_Enter(p);
        return 1;
    }
    return 0;
}

void rdDededeFly_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDDEDEDE_FLY, -1, 0x40, 0.0f, 1.0f, 0.0f);
    p->turn_motion = 4;
    rdFly_Enter(p);
    rdDedede_ResetFace(p);
    rdDedede_UpdateFace(p);
    p->mv.co.flick_right_frames = p->mv.co.flick_left_frames = 0xFE;
}

void rdDededeFly_Anim(RdWork* p) {
    rdFly_Anim(p);
    rdDedede_UpdateFace(p);
}

void rdDededeFly_Input(RdWork* p) {
    rdFly_Input(p);
    if (rdDededePushStart_CheckEnter(p) != 0) return;
    Rider_UpdateQuickSpinTimers(p);
}

void rdDededeFly_Phys(RdWork* p) {
    rdFly_Phys(p);
}

void rdDededeFly_Coll(RdWork* p) {
    rdFly_Coll();
}

void rdDededeFly_PostColl(RdWork* p) {
    rdFly_PostColl(p);
    if (rdDededeSpinTurn_CheckEnter(p) != 0) return;
    if (rdDededeRebound_CheckEnter(p) != 0) return;
    if (rdDededeLanding_CheckEnter(p) != 0) return;
    if (rdDededeDrop_CheckEnter(p) != 0) return;
    if (Rider_GetMachineGroundOrAir(p) != 0) return;
    rdDedede_EnterDefaultState(p);
}

void rdDededeFly_Cam(RdWork* p) {
    rdFly_Cam(p);
}
