#include "types.h"
#include "game/vcwork.h"
#include "game/vcstate.h"
#include "game/machine.h"

void vcWheelRun_Enter(VcWork* p) {
    Machine_ActionStateChange(p, VCWHEEL_RUN, -1, 0, 0.0f, 1.0f);
    vcSetGrounded(p);
}

void vcWheelRun_Anim(VcWork* p) {
}

void vcWheelRun_Input(VcWork* p) {
    if (vcWheelRunPushStart_CheckEnter(p) == 0) {
        return;
    }
}

void vcWheelRun_Phys(VcWork* p) {
    vcApplyGroundDrag(p);
    vcWheelApplySlopeGravity(p);
    vcWheelApplyGroundFriction(p);
    vcWheelApplyRoughSpeedLoss(p);
    vcWheelAddDashAccel(p);
    vcWheelAddAccelBonus(p);
    if (vcWheelUpdateLandUpright(p) == 0) {
        vcUpright(p);
    }
    vcApplyWallTurn(p);
    vcUpdatePitch(p);
    vcWheelUpdateSteer(p);
    vcWheelApplySteerTurn(p);
    vcWheelTurnDownhill(p);
    vcWheelApplyGroundThrust(p, 1.0f);
    vcWheelAddBoostAccel(p);
    vcWheelApplySideGrip(p);
    vcWheelUpdateSpinJoint(p);
    vcWheelClampAccel(p);
    vcWheelUpdateGroundPush(p);
    vcUpdateSkidLevel(p);
}

void vcWheelRun_Coll(VcWork* p) {
    vcWheelKeepOnGround(p);
    vcWheelGroundEnvColl(p);
    vcUpdateDashZone(p);
    vcUpdateRough(p);
    fn_vcWheelCheckWallHit(p);
    if (vcWheelJump_CheckEnter(p) != 0) {
        return;
    }
    vcWheelUpdateGroundSurfaceEffect(p);
    vcWheelAbsorbGroundImpact(p);
    vcRequestGroundBump(p);
    vcUpdateBump(p);
    vcWheelUpdateSkidBump(p);
    vcUpdateSkidAnim(p);
    if (vcCheckSpinPanel(p) != 0) {
        return;
    }
}
