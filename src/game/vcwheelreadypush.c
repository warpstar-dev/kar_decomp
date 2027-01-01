#include "types.h"
#include "game/vcwork.h"
#include "game/vcstate.h"
#include "game/machine.h"

void vcWheelReadyPush_Enter(VcWork* p) {
    Machine_ActionStateChange(p, VCWHEEL_READYPUSH, -1, 0, 0.0f, 1.0f);
    p->charging = 1;
    p->no_body_attack |= 1;
}

void vcWheelReadyPush_Anim(VcWork* p) {
    vcWheelRunPush_Anim(p);
}

void vcWheelReadyPush_Input(VcWork* p) {
    if (vcWheelReadyPushEnd_CheckEnter(p) == 0) {
        return;
    }
}

void vcWheelReadyPush_Phys(VcWork* p) {
    vcWheelPushAddCharge(p, p->param.charge_rate);
}

void vcWheelReadyPush_Coll(struct VcWork* p) {
    vcWheelKeepOnGround(p);
    vcWheelGroundEnvColl(p);
}
