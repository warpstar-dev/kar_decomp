#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/vcstate.h"

s32 vcWheelWaitRun_CheckEnter(VcWork* p) {
    if (vcHasMoved(p)) {
        vcWheelWaitRun_Enter(p);
        return 1;
    }
    return 0;
}

void vcWheelWaitRun_Enter(VcWork* p) {
    Machine_ActionStateChange(p, VCWHEEL_WAITRUN, -1, 0, 0.0f, 1.0f);
    vcWaitRun_Enter(p);
}

void vcWheelWaitRun_Anim(VcWork* p) {
    if (vcWaitVanish_CheckEnter(p) != 0 || vcWheelWaitStop_CheckEnter(p) != 0) {
        return;
    }
}

void vcWheelWaitRun_Input(struct VcWork* p)
{
}

void vcWheelWaitRun_Phys(VcWork* p) {
    vcApplyGroundDrag(p);
    vcWheelApplyRoughSpeedLoss(p);
    vcUpright(p);
    vcWaitRun_Phys(p);
    vcWheelClampAccel(p);
    vcWheelUpdateSpinJoint(p);
    vcWheelClampAccel(p);
    vcWheelUpdateGroundPush(p);
    vcUpdateSkidLevel(p);
}

void vcWheelWaitRun_Coll(VcWork* p) {
    vcWheelKeepOnGround(p);
    vcWheelGroundEnvColl(p);
    vcUpdateDashZone(p);
    vcUpdateRough(p);
    fn_vcWheelCheckWallHit(p);
    if (vcWheelWaitJump_CheckEnter(p) == 0) {
        vcRequestGroundBump(p);
        vcUpdateBump(p);
        vcUpdateSkidAnim(p);
    }
}
