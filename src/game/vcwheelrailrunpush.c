#include "types.h"
#include "game/vcwork.h"
#include "game/vcstate.h"
#include "game/machine.h"

void vcWheelRailRunPush_Enter(VcWork* p) {
    Machine_ActionStateChange(p, VCWHEEL_RAILRUNPUSH, -1, 0, 0.0f, 1.0f);
    p->on_rail = 1;
    p->charging = 1;
    p->no_body_attack |= 1;
}

void vcWheelRailRunPush_Anim(struct VcWork* p)
{
}

void vcWheelRailRunPush_Input(VcWork* p) {
    if (vcWheelRailRunPushEnd_CheckEnter(p) == 0) {
        return;
    }
}

void vcWheelRailRunPush_Phys(VcWork* p) {
    vcApplyRailDrag(p);
    vcWheelApplyRailThrust(p);
    vcWheelApplyRailDash(p);
    vcWheelAddAccelBonus(p);
    vcWheelPushAddCharge(p, p->param.charge_rate);
    vcWheelApplyRailBrake(p);
    vcWheelUpdateSpinJoint(p);
    vcUpdateBump(p);
}

void vcWheelRailRunPush_Coll(struct VcWork* p) {
    vcWheelRailEnvColl(p);
    vcUpdateGroundSurfaceEffect(p);
    vcRequestGroundBump(p);
}
