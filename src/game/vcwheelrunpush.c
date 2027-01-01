#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/vcdata.h"
#include "game/vcstate.h"

s32 vcIsChargeHeld(VcWork* p) {
    return p->charge_held != 0;
}

s32 vcWheelRunPush_CheckEnterFromForward(VcWork* p) {
    if (p->nml_stickX < stc_vcCommonParam->push_forward_stick) {
        vcWheelRunPush_EnterAtStart(p);
        return 1;
    }
    return 0;
}

static void push(VcWork* p, f32 f) {
    Machine_ActionStateChange(p, VCWHEEL_RUNPUSH, -1, 0, f, 1.0f);
    p->charging = 1;
    p->no_body_attack |= 1;
}

void vcWheelRunPush_EnterAtStart(VcWork* p) {
    push(p, 0.0f);
    vcSetGrounded(p);
}

void vcWheelRunPush_Enter(VcWork* p, f32 f) {
    push(p, f);
}

void vcWheelRunPush_Anim(VcWork* p) {
}

void vcWheelRunPush_Input(VcWork* p) {
    if (vcWheelRunPushEnd_CheckEnter(p) != 0) {
        return;
    }
    if (vcWheelRunPushForward_CheckEnter(p) != 0) {
        return;
    }
}

void vcWheelIncrementCharge(VcWork* p) {
    vcIncrementCharge(p);
}

void vcWheelRunPush_Phys(VcWork* p) {
    vcApplyPushDrag(p);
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
    vcWheelApplyPushThrust(p, 1.0f);
    vcWheelApplySideGrip(p);
    vcWheelApplyBrake(p, 1.0f);
    vcWheelUpdateSpinJoint(p);
    vcWheelClampAccel(p);
    vcWheelUpdateGroundPush(p);
    vcIncrementCharge(p);
    vcUpdateSkidLevel(p);
}

void vcWheelRunPush_Coll(VcWork* p) {
    vcWheelKeepOnGround(p);
    vcWheelGroundEnvColl(p);
    vcUpdateDashZone(p);
    vcUpdateRough(p);
    fn_vcWheelCheckWallHit(p);
    if (vcWheelJumpPush_CheckEnterFromPush(p) != 0) {
        return;
    }
    vcUpdateGroundSurfaceEffect(p);
    vcWheelAbsorbGroundImpact(p);
    vcRequestGroundBump(p);
    vcUpdateBump(p);
    vcUpdateSkidAnim(p);
    if (vcCheckSpinPanel(p) != 0) {
        return;
    }
}
