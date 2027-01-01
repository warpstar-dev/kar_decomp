#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"

void rdMetaKnightAccelFEnd_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDMETAKNIGHT_ACCELFEND, -1, 0x0, 0.0f, 1.0f, 0.0f);
    p->mv.co.flick_right_frames = p->mv.co.flick_left_frames = 0xFE;
}

void rdMetaKnightAccelFEnd_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdMetaKnight_EnterDefaultState(p);
    }
}

void rdMetaKnightAccelFEnd_Input(RdWork* p) {
    rdAccelF_Input(p);
    if (rdMetaKnightPushStart_CheckEnter(p) != 0) return;
    Rider_UpdateQuickSpinTimers(p);
    if (rdMetaKnightQuickSpinTurn_CheckEnter(p) != 0) return;
}

void rdMetaKnightAccelFEnd_Phys(RdWork* p) {
    rdAccelF_Phys(p);
}

void rdMetaKnightAccelFEnd_Coll(struct RdWork* p) {
    rdAccelF_Coll();
}

void rdMetaKnightAccelFEnd_PostColl(RdWork* p) {
    rdAccelF_PostColl(p);
    if (rdMetaKnightSpinTurn_CheckEnter(p) != 0 || rdMetaKnightFly_CheckEnter(p) != 0) {
        return;
    }
}

void rdMetaKnightAccelFEnd_Cam(struct RdWork* p) {
    rdAccelF_Cam(p);
}
