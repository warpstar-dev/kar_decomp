#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/vcstate.h"

s32 vcWheelRailRunPushStart_CheckEnter(VcWork* p) {
    if (vcIsChargeHeld(p)) {
        vcWheelRailRunPushStart_Enter(p);
        return 1;
    }
    return 0;
}

void vcWheelRailRunPushStart_Enter(VcWork* p) {
    Machine_ActionStateChange(p, VCWHEEL_RAILRUNPUSHSTART, -1, 0, 0.0f, 1.0f);
    p->on_rail = 1;
    p->charging = 1;
    p->no_body_attack |= 1;
}

void vcWheelRailRunPushStart_Anim(VcWork* p) {
    if (p->motion.ended) {
        vcWheelRailRunPush_Enter(p);
    } else {
        vcWheelRailRun_Anim(p);
    }
}

void vcWheelRailRunPushStart_Input(VcWork* p) {
    vcWheelRailRunPush_Input(p);
}

void vcWheelRailRunPushStart_Phys(struct VcWork* p) {
    vcWheelRailRunPush_Phys(p);
}

void vcWheelRailRunPushStart_Coll(struct VcWork* p) {
    vcWheelRailRunPush_Coll(p);
}
