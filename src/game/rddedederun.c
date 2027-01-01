#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"

void rdDedede_RaceStart(RdWork* p) {
    rdDedede_EnableSwing(p);
    switch (p->state) {
    case 0x1D:
        rdDededeRun_Enter(p);
        break;
    case 0x1E:
        rdDededePushStart_Enter(p, p->anim_frame);
        break;
    case 0x1F:
        rdDededePush_Enter(p, p->anim_frame);
        break;
    case 0x20:
        rdDededePushEnd_Enter(p, p->anim_frame);
        break;
    }
}

s32 rdDededeRun_CheckEnter(RdWork* p) {
    if (!(p->button & 0x100)) {
        rdDededeRun_Enter(p);
        return 1;
    }
    return 0;
}

void rdDededeRun_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDDEDEDE_RUN, -1, 0x40, 0.0f, 1.0f, 0.0f);
    p->turn_motion = 3;
    rdRun_Enter(p);
    rdDedede_ResetFace(p);
    rdDedede_UpdateFace(p);
    p->mv.co.flick_right_frames = p->mv.co.flick_left_frames = 0xFE;
    p->mv.co.wave_count = p->attr.dedede->wave_loops;
}

void rdDededeRun_Anim(RdWork* p) {
    rdRun_Anim(p);
    rdDedede_UpdateFace(p);
    if (Rider_IsAnimRewinded(p) != 0) {
        p->mv.co.wave_count--;
        if (p->mv.co.wave_count == 0) {
            p->mv.co.wave_count = p->attr.dedede->wave_loops;
            if (rdDededeRun2_CheckEnter(p) != 0) return;
        }
    }
}

void rdDededeRun_Input(RdWork* p) {
    rdRun_Input(p);
    if (rdDededePushStart_CheckEnter(p) != 0) return;
    Rider_UpdateQuickSpinTimers(p);
    if (rdDededeQuickSpinTurn_CheckEnter(p) != 0) return;
}

void rdDededeRun_Phys(RdWork* p) {
    rdRun_Phys(p);
}

void rdDededeRun_Coll(RdWork* p) {
    rdRun_Coll(p);
}

void rdDededeRun_PostColl(RdWork* p) {
    rdRun_PostColl(p);
    if (rdDededeSpinTurn_CheckEnter(p) != 0) return;
    if (rdDededeFly_CheckEnter(p) != 0) return;
    if (rdDededeAccelF_CheckEnter(p) != 0) return;
    if (rdDededeAccelN_CheckEnter(p) != 0) return;
}

void rdDededeRun_Cam(RdWork* p) {
    rdRun_Cam(p);
}
