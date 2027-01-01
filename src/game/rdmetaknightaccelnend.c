#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"

void rdMetaKnightAccelNEnd_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDMETAKNIGHT_ACCELNEND, -1, 0x0, 0.0f, 1.0f, 0.0f);
    p->mv.co.flick_right_frames = p->mv.co.flick_left_frames = 0xFE;
}

void rdMetaKnightAccelNEnd_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdMetaKnight_EnterDefaultState(p);
    }
}

void rdMetaKnightAccelNEnd_Input(RdWork* p) {
    rdAccelN_Input(p);
    if (rdMetaKnightPushStart_CheckEnter(p) != 0) return;
    Rider_UpdateQuickSpinTimers(p);
    if (rdMetaKnightQuickSpinTurn_CheckEnter(p) != 0) return;
}

void rdMetaKnightAccelNEnd_Phys(RdWork* p) {
    rdAccelN_Phys(p);
}

void rdMetaKnightAccelNEnd_Coll(struct RdWork* p) {
    rdAccelN_Coll();
}

void rdMetaKnightAccelNEnd_PostColl(RdWork* p) {
    rdAccelN_PostColl(p);
    if (rdMetaKnightSpinTurn_CheckEnter(p) != 0) return;
    if (rdMetaKnightFly_CheckEnter(p) != 0) return;
}

void rdMetaKnightAccelNEnd_Cam(struct RdWork* p) {
    rdAccelN_Cam(p);
}
