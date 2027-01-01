#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/vcstate.h"

s32 vcWheelRunPushStart_CheckEnter(VcWork* p) {
    if (vcIsChargeHeld(p)) {
        vcWheelRunPushStart_EnterAtStart(p);
        return 1;
    }
    return 0;
}

static void pushStart(VcWork* p, f32 f) {
    Machine_ActionStateChange(p, VCWHEEL_RUNPUSHSTART, -1, 0, f, 1.0f);
    p->charging = 1;
    p->no_body_attack |= 1;
}

void vcWheelRunPushStart_EnterAtStart(VcWork* p) {
    pushStart(p, 0.0f);
}

void vcWheelRunPushStart_Enter(VcWork* p, f32 f) {
    pushStart(p, f);
}

void vcWheelRunPushStart_Anim(VcWork* p) {
    if (p->motion.ended) {
        vcWheelRunPush_EnterAtStart(p);
    } else {
        vcWheelRunPush_Anim(p);
    }
}

void vcWheelRunPushStart_Input(struct VcWork* p) {
    vcWheelRunPush_Input(p);
}

void vcWheelRunPushStart_Phys(struct VcWork* p) {
    vcWheelRunPush_Phys(p);
}

void vcWheelRunPushStart_Coll(struct VcWork* p) {
    vcWheelRunPush_Coll(p);
}
