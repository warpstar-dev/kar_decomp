#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"

s32 rdDededeLanding_CheckEnter(RdWork* p) {
    if (Rider_IsMachinePerfectLanding(p) != 0) {
        rdDededeLanding_Enter(p);
        return 1;
    }
    return 0;
}

void rdDededeLanding_Enter(RdWork* p) {
    Rider_ActionStateChange(p, 0x30, -1, 0x0, 0.0f, 1.0f, 0.0f);
}

void rdDededeLanding_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdDedede_EnterDefaultState(p);
    } else {
        rdLanding_Anim(p);
    }
}

void rdDededeLanding_Input(RdWork* p) {
    rdLanding_Input(p);
    if (rdDededePushStart_CheckEnter(p) != 0) return;
    Rider_UpdateQuickSpinTimers(p);
    if (rdDededeQuickSpinTurn_CheckEnter(p) != 0) return;
}

void rdDededeLanding_Phys(RdWork* p) {
    rdLanding_Phys(p);
}

void rdDededeLanding_Coll(RdWork* p) {
    rdLanding_Coll();
}

void rdDededeLanding_PostColl(RdWork* p) {
    rdLanding_PostColl(p);
    if (rdDededeSpinTurn_CheckEnter(p) != 0) return;
}

void rdDededeLanding_Cam(RdWork* p) {
    rdLanding_Cam(p);
}
