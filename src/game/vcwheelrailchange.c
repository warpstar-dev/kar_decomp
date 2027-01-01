#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/vcstate.h"

s32 vcWheelRailChange_CheckEnter(VcWork* p) {
    s32 r = vcCheckRailChange(p);
    if (r != -1) {
        vcWheelRailChange_Enter(p, r);
        return 1;
    }
    return 0;
}

void vcWheelRailChange_Enter(VcWork* p, s32 x) {
    Machine_ActionStateChange(p, VCWHEEL_RAILCHANGE, -1, 0, 0.0f, 1.0f);
    vcStartRailChange(p, x);
}

void vcWheelRailChange_Anim(VcWork* p) {
    if (vcTickRailChangeTimer(p) != 0) {
        vcWheelRailRun_Enter(p);
    }
}

void vcWheelRailChange_Input(struct VcWork* p) {
    vcUpdateRailStickFrames(p);
}

void vcWheelRailChange_Phys(VcWork* p) {
    vcApplyRailDrag(p);
    vcUpdatePitch(p);
    vcWheelUpdateSteer(p);
    vcWheelApplyRailThrust(p);
    vcWheelApplyRailChargeBoost(p);
    vcWheelAddAccelBonus(p);
    vcWheelUpdateSpinJoint(p);
}

void vcWheelRailChange_Coll(struct VcWork* p) {
    vcWheelRailEnvColl(p);
}
