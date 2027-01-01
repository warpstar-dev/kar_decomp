#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/vcstate.h"

s32 vcStarReady_CheckEnter(VcWork* p) {
    if (p->charge_held == 0) {
        vcStarReady_Enter(p);
        return 1;
    }
    return 0;
}

void vcStarReady_Enter(VcWork* p) {
    Machine_ActionStateChange(p, VCSTAR_READY, -1, 0, 0.0f, 1.0f);
    vcSetGrounded(p);
}

void vcStarReady_Anim(VcWork* p) {
    vcReady_Anim(p);
}

void vcStarReady_Input(VcWork* p) {
    if (p->mv.ready.push_delay == 0) {
        if (vcStarReadyPush_CheckEnter(p) != 0) {
            return;
        }
    }
}

void vcStarReady_Phys(VcWork* p) {
    vcStarApplyLiftRise(p);
    vcReady_Phys(p);
}

void vcStarReady_Coll(VcWork* p) {
    vcStarKeepRideHeight(p);
    vcStarGroundEnvColl(p);
}
