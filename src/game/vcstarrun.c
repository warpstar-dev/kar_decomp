#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/vcstate.h"

s32 vcStarRun_CheckEnter(VcWork* p) {
    if (p->charge_held == 0) {
        vcStarRun_Enter(p);
        return 1;
    }
    return 0;
}

void vcStarRun_Enter(VcWork* p) {
    Machine_ActionStateChange(p, VCSTAR_RUN, -1, 0, 0.0f, 1.0f);
    vcSetGrounded(p);
}

void vcStarRun_Anim(VcWork* p) {
}

void vcStarRun_Input(VcWork* p) {
    if (vcStarRunPush_CheckEnter(p) == 0) {
        return;
    }
}

void vcStarRun_Phys(VcWork* p) {
    vcApplyGroundDrag(p);
    vcStarApplyRoughSpeedLoss(p);
    vcUpdatePitch(p);
    fn_801EC114(p);
    vcStarAlignUp(p);
    vcStarApplyLiftRise(p);
    vcRotateDuringCharge(p);
    vcApplyWallTurn(p);
    vcStarTurnDownhill(p);
    vcStarApplyAirSideBrake(p);
    vcStarApplyGroundThrust(p);
    vcStarAddBoostAccel(p);
    vcStarAddDashAccel(p);
    vcStarAddAccelBonus(p);
    vcStarApplySlopeGravity(p);
    vcStarApplyFriction(p);
    vcStarApplyStopBrake(p);
    vcStarClampAccel(p);
    vcStarApplyGroundPush(p);
    fn_801ED748(p);
    vcStarUpdateAccelPitch(p);
    vcStarUpdateRoll(p);
    vcStarUpdateSkidLevel(p);
}

void vcStarRun_Coll(VcWork* p) {
    vcStarKeepRideHeight(p);
    vcStarGroundEnvColl(p);
    vcStarApplySlopeSpeedLoss(p);
    vcStarUpdateDashZone(p);
    vcUpdateRough(p);
    vcCheckWallHit(p);
    if (vcStarFly_CheckEnter(p) == 0) {
        vcUpdateGroundSurfaceEffect(p);
        vcStarRequestProbeBump(p);
        vcStarUpdateBump(p);
        vcUpdateSkidAnim(p);
    }
}
