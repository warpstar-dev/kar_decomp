#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/rdstate.h"

s32 rdMetaKnightAccelN_CheckEnter(RdWork* p) {
    if (Rider_IsMachineBoostApplied(p) != 0) {
        rdMetaKnightAccelN_Enter(p);
        return 1;
    }
    return 0;
}

void rdMetaKnightAccelN_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDMETAKNIGHT_ACCELN, -1, 0x40, 0.0f, 1.0f, 0.0f);
    p->turn_motion = 9;
    rdAccelN_Enter(p);
    p->mv.co.flick_right_frames = p->mv.co.flick_left_frames = 0xFE;
}

void rdMetaKnightAccelN_Anim(RdWork* p) {
    rdAccelN_Anim(p);
}

void rdMetaKnightAccelN_Input(RdWork* p) {
    rdAccelN_Input(p);
    if (rdMetaKnightPushStart_CheckEnter(p) != 0) return;
    Rider_UpdateQuickSpinTimers(p);
    if (rdMetaKnightQuickSpinTurn_CheckEnter(p) != 0) return;
}

void rdMetaKnightAccelN_Phys(RdWork* p) {
    rdAccelN_Phys(p);
}

void rdMetaKnightAccelN_Coll(struct RdWork* p) {
    rdAccelN_Coll();
}

void rdMetaKnightAccelN_PostColl(RdWork* p) {
    rdAccelN_PostColl(p);
    if (rdMetaKnightSpinTurn_CheckEnter(p) != 0) return;
    if (rdMetaKnightFly_CheckEnter(p) != 0) return;
    if (Rider_IsMachineBoostApplied(p) != 0) return;
    rdMetaKnightAccelNEnd_Enter(p);
}

void rdMetaKnightAccelN_Cam(struct RdWork* p) {
    rdAccelN_Cam(p);
}
