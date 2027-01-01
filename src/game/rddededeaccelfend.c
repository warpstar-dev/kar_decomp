#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"

void rdDededeAccelFEnd_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDDEDEDE_ACCELFEND, -1, 0x0, 0.0f, 1.0f, 0.0f);
    p->mv.co.flick_right_frames = p->mv.co.flick_left_frames = 0xFE;
}

void rdDededeAccelFEnd_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdDedede_EnterDefaultState(p);
    }
}

void rdDededeAccelFEnd_Input(RdWork* p) {
    rdAccelF_Input(p);
    if (rdDededePushStart_CheckEnter(p) != 0) return;
    Rider_UpdateQuickSpinTimers(p);
    if (rdDededeQuickSpinTurn_CheckEnter(p) != 0) return;
}

void rdDededeAccelFEnd_Phys(RdWork* p) {
    rdAccelF_Phys(p);
}

void rdDededeAccelFEnd_Coll(RdWork* p) {
    rdAccelF_Coll();
}

void rdDededeAccelFEnd_PostColl(RdWork* p) {
    rdAccelF_PostColl(p);
    if (rdDededeSpinTurn_CheckEnter(p) != 0) return;
    if (rdDededeFly_CheckEnter(p) != 0) return;
}

void rdDededeAccelFEnd_Cam(RdWork* p) {
    rdAccelF_Cam(p);
}
