#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/vcstate.h"

s32 vcWheelWaitJump_CheckEnter(VcWork* p) {
    if (vcWheelIsAirborne(p)) {
        vcWheelWaitJump_Enter(p);
        return 1;
    }
    return 0;
}

void vcWheelWaitJump_Enter(VcWork* p) {
    Machine_ActionStateChange(p, VCWHEEL_WAITJUMP, -1, 0, 0.0f, 1.0f);
    vcWait_EnterAir(p);
}

void vcWheelWaitJump_Anim(VcWork* p) {
    if (vcWaitVanish_CheckEnter(p) == 0) {
        return;
    }
}

void vcWheelWaitJump_Input(struct VcWork* p)
{
}

void vcWheelWaitJump_Phys(VcWork* p) {
    vcApplyGravity(p);
    vcLevelGlidePitch(p);
    vcWheelUpdateSpinJoint(p);
    vcWheelClampAccel(p);
}

void vcWheelWaitJump_Coll(VcWork* p) {
    vcWheelAirEnvColl(p);
    fn_vcAirBounceOffWall(p);
    vcBounceOffCeiling(p);
    if (vcWheelWaitJump_CheckLand(p) != 0) {
        return;
    }
}

s32 vcWheelWaitJump_CheckLand(VcWork* p) {
    if (vcHasGroundContact(p)) {
        vcWheelWaitJump_Land(p);
        return 1;
    }
    return 0;
}

void vcWheelWaitJump_Land(VcWork* p) {
    vcResetProbe(p);
    vcAlignToGroundKeepSpeed(p);
    vcWheelWaitRun_Enter(p);
}
