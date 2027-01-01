#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/vcstate.h"

s32 vcWheelReadyPushStart_CheckEnter(VcWork* p) {
    if (vcIsChargeHeld(p)) {
        vcWheelReadyPushStart_Enter(p);
        return 1;
    }
    return 0;
}

void vcWheelReadyPushStart_Enter(VcWork* p) {
    Machine_ActionStateChange(p, VCWHEEL_READYPUSHSTART, -1, 0, 0.0f, 1.0f);
    p->charging = 1;
    p->no_body_attack |= 1;
}

void vcWheelReadyPushStart_Anim(VcWork* p) {
    if (p->motion.ended) {
        vcWheelReadyPush_Enter(p);
    } else {
        vcWheelReadyPush_Anim(p);
    }
}

void vcWheelReadyPushStart_Input(VcWork* p) {
    vcWheelReadyPush_Input(p);
}

void vcWheelReadyPushStart_Phys(struct VcWork* p) {
    vcWheelReadyPush_Phys(p);
}

void vcWheelReadyPushStart_Coll(struct VcWork* p) {
    vcWheelReadyPush_Coll(p);
}
