#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/vcstate.h"

void vcWheelEnterRail(VcWork* p, f32 f) {
    vcSetRailGroundContact(p);
    p->floor_contact = 1;
    if (p->charging) {
        vcWheelRailRunPush_Enter(p);
    } else {
        vcWheelRailRun_EnterOnRail(p);
    }
}

void vcWheelRailRun_EnterOnRail(VcWork* p) {
    Machine_ActionStateChange(p, VCWHEEL_RAILRUN, -1, 0, 0.0f, 1.0f);
    p->on_rail = 1;
    p->mv.rail.stick_up_frames = p->mv.rail.stick_down_frames = 0;
}

void vcWheelRailRun_Enter(VcWork* p) {
    Machine_ActionStateChange(p, VCWHEEL_RAILRUN, -1, 0, 0.0f, 1.0f);
    p->on_rail = 1;
}

void vcWheelRailRun_Anim(VcWork* p) {
}

void vcWheelRailRun_Input(VcWork* p) {
    if (vcWheelRailRunPushStart_CheckEnter(p) != 0) {
        return;
    }
    if (vcWheelRailChange_CheckEnter(p) != 0) {
        return;
    }
}

void vcWheelRailRun_Phys(VcWork* p) {
    vcApplyRailDrag(p);
    vcUpdatePitch(p);
    vcWheelUpdateSteer(p);
    vcWheelApplyRailThrust(p);
    vcWheelApplyRailChargeBoost(p);
    vcWheelApplyRailDash(p);
    vcWheelAddAccelBonus(p);
    vcWheelUpdateSpinJoint(p);
    vcUpdateBump(p);
}

void vcWheelRailRun_Coll(struct VcWork* p) {
    vcWheelRailEnvColl(p);
    vcWheelUpdateGroundSurfaceEffect(p);
    vcRequestGroundBump(p);
}
