#include "types.h"
#include "game/vcwork.h"
#include "game/vcstate.h"
#include "game/machine.h"

void vcWheelReady_Enter(VcWork* p) {
    Machine_ActionStateChange(p, VCWHEEL_READY, -1, 0, 0.0f, 1.0f);
    vcSetGrounded(p);
}

void vcWheelReady_Anim(struct VcWork* p) {
    vcReady_Anim(p);
}

void vcWheelReady_Input(VcWork* p) {
    if (p->mv.ready.push_delay == 0) {
        if (vcWheelReadyPushStart_CheckEnter(p) != 0) {
            return;
        }
    }
}

void vcWheelReady_Phys(struct VcWork* p) {
    vcReady_Phys(p);
}

void vcWheelReady_Coll(struct VcWork* p) {
    vcWheelKeepOnGround(p);
    vcWheelGroundEnvColl(p);
}
