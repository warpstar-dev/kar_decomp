#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/vcstate.h"
#include "game/grlib.h"

s32 vcWheelLanding_CheckEnter(VcWork* p) {
    if (p->floor_contact) {
        vcWheelLanding_Enter(p);
        return 1;
    }
    return 0;
}

void vcWheelLanding_Enter(VcWork* p) {
    s32 t;
    vcSetLandSlopeDir(p);
    vcUpdateLandSteep(p);
    Machine_ActionStateChange(p, VCWHEEL_LANDING, vcLanding_MotionTable[p->land_slope_dir][p->land_steep], 0, 0.0f, 1.0f);
    p->landing = 1;
    vcSetGrounded(p);
    vcPlayGroundLandingSFX(p, p->ground_material);
    vcWheelPlayLandingSFX(p);
    t = grGetMaterialEffectColumn(p->ground_material);
    vcRequestLandingEffect(p, t);
    vcWheelApplyLanding(p);
}

void vcWheelLanding_Anim(VcWork* p) {
    if (p->motion.ended) {
        vcWheelRun_Enter(p);
    }
}

void vcWheelLanding_Input(struct VcWork* p)
{
}

void vcWheelLanding_Phys(VcWork* p) {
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

void vcWheelLanding_Coll(VcWork* p) {
    vcWheelKeepOnGround(p);
    vcWheelGroundEnvColl(p);
    if (p->ground_contact) {
        vcWheelApplyLanding(p);
    }
    vcUpdateDashZone(p);
    vcUpdateRough(p);
    fn_vcWheelCheckWallHit(p);
    if (vcWheelIsAirborne(p) != 0) {
        vcWheelJump_Enter(p);
    } else {
        vcWheelAbsorbGroundImpact(p);
        vcUpdateGroundSurfaceEffect(p);
        vcRequestGroundBump(p);
        vcUpdateBump(p);
        vcUpdateSkidAnim(p);
    }
}
