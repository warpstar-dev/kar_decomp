#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/vcstate.h"

s32 vcStarWaitRun_CheckEnter(VcWork* p) {
    if (vcHasMoved(p)) {
        vcStarWaitRun_Enter(p);
        return 1;
    }
    return 0;
}

void vcStarWaitRun_Enter(VcWork* p) {
    Machine_ActionStateChange(p, VCSTAR_WAITRUN, -1, 0, 0.0f, 1.0f);
    vcWaitRun_Enter(p);
}

void vcStarWaitRun_Anim(VcWork* p) {
    if (vcWaitVanish_CheckEnter(p) != 0) {
        return;
    }
    if (vcStarWaitStop_CheckEnter(p) != 0) {
        return;
    }
}

void vcStarWaitRun_Input(VcWork* p) {
}

void vcStarWaitRun_Phys(VcWork* p) {
    vcApplyGroundDrag(p);
    vcStarApplyRoughSpeedLoss(p);
    vcStarAlignUp(p);
    vcStarApplyLiftRise(p);
    vcStarApplyFriction(p);
    vcWaitRun_Phys(p);
    vcStarClampAccel(p);
    vcStarApplyGroundPush(p);
    vcStarUpdateAccelPitch(p);
    vcStarUpdateSkidLevel(p);
}

void vcStarWaitRun_Coll(VcWork* p) {
    vcStarSettleRideHeight(p);
    vcStarGroundEnvColl(p);
    vcStarApplySlopeSpeedLoss(p);
    vcUpdateRough(p);
    vcCheckWallHit(p);
    if (vcStarWaitFly_CheckEnter(p) == 0) {
        vcUpdateGroundSurfaceEffect(p);
        vcStarRequestProbeBump(p);
        vcStarUpdateBump(p);
        vcUpdateSkidAnim(p);
    }
}
