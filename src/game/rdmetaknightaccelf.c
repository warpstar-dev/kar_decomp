#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/rdstate.h"

s32 rdMetaKnightAccelF_CheckEnter(RdWork* p) {
    if (Rider_IsMachineDashApplied(p) != 0) {
        rdMetaKnightAccelF_Enter(p);
        return 1;
    }
    return 0;
}

void rdMetaKnightAccelF_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDMETAKNIGHT_ACCELF, -1, 0x40, 0.0f, 1.0f, 0.0f);
    p->turn_motion = 0xD;
    rdAccelF_Enter(p);
    p->mv.co.flick_right_frames = p->mv.co.flick_left_frames = 0xFE;
}

void rdMetaKnightAccelF_Anim(RdWork* p) {
    rdAccelF_Anim(p);
}

void rdMetaKnightAccelF_Input(RdWork* p) {
    rdAccelF_Input(p);
    if (rdMetaKnightPushStart_CheckEnter(p) != 0) return;
    Rider_UpdateQuickSpinTimers(p);
    if (rdMetaKnightQuickSpinTurn_CheckEnter(p) != 0) return;
}

void rdMetaKnightAccelF_Phys(RdWork* p) {
    rdAccelF_Phys(p);
}

void rdMetaKnightAccelF_Coll(struct RdWork* p) {
    rdAccelF_Coll();
}

void rdMetaKnightAccelF_PostColl(RdWork* p) {
    rdAccelF_PostColl(p);
    if (rdMetaKnightSpinTurn_CheckEnter(p) != 0) return;
    if (rdMetaKnightFly_CheckEnter(p) != 0) return;
    if (Rider_IsMachineDashApplied(p) != 0) return;
    rdMetaKnightAccelFEnd_Enter(p);
}

void rdMetaKnightAccelF_Cam(struct RdWork* p) {
    rdAccelF_Cam(p);
}
