#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/vcstate.h"

s32 vcWheelRunPushEnd_CheckEnter(VcWork* p) {
    if (p->charge_held == 0) {
        vcWheelRunPushEnd_EnterAtStart(p);
        return 1;
    }
    return 0;
}

static void pushEnd(VcWork* p, f32 f) {
    Machine_ActionStateChange(p, VCWHEEL_RUNPUSHEND, -1, 0, f, 1.0f);
}

void vcWheelRunPushEnd_EnterAtStart(VcWork* p) {
    pushEnd(p, 0.0f);
}

void vcWheelRunPushEnd_Enter(VcWork* p, f32 f) {
    pushEnd(p, f);
}

void vcWheelRunPushEnd_Anim(VcWork* p) {
    if (p->motion.ended) {
        vcWheelRun_Enter(p);
    } else {
        vcWheelRun_Anim(p);
    }
}

void vcWheelRunPushEnd_Input(VcWork* p) {
    vcWheelRun_Input(p);
}

void vcWheelRunPushEnd_Phys(struct VcWork* p) {
    vcWheelRun_Phys(p);
}

void vcWheelRunPushEnd_Coll(struct VcWork* p) {
    vcWheelRun_Coll(p);
}
