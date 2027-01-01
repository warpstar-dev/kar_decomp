#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"

s32 rdMetaKnightLanding_CheckEnter(RdWork* p) {
    if (Rider_IsMachinePerfectLanding(p)) {
        rdMetaKnightLanding_Enter(p);
        return 1;
    }
    return 0;
}

void rdMetaKnightLanding_Enter(RdWork* p) {
    Rider_ActionStateChange(p, 0x31, -1, 0, 0.0f, 1.0f, 0.0f);
}

void rdMetaKnightLanding_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdMetaKnight_EnterDefaultState(p);
    } else {
        rdLanding_Anim(p);
    }
}

void rdMetaKnightLanding_Input(RdWork* p) {
    rdLanding_Input(p);
    if (rdMetaKnightPushStart_CheckEnter(p) != 0) return;
    Rider_UpdateQuickSpinTimers(p);
    if (rdMetaKnightQuickSpinTurn_CheckEnter(p) != 0) return;
}

void rdMetaKnightLanding_Phys(RdWork* p) {
    rdLanding_Phys(p);
}

void rdMetaKnightLanding_Coll(struct RdWork* p) {
    rdLanding_Coll();
}

void rdMetaKnightLanding_PostColl(RdWork* p) {
    rdLanding_PostColl(p);
    if (rdMetaKnightSpinTurn_CheckEnter(p) != 0) return;
}

void rdMetaKnightLanding_Cam(struct RdWork* p) {
    rdLanding_Cam(p);
}
