#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/vcstate.h"

s32 vcStarWaitFly_CheckEnter(VcWork* p) {
    if (vcStarHasNoGroundBelow(p)) {
        vcStarWaitFly_Enter(p);
        return 1;
    }
    return 0;
}

void vcStarWaitFly_Enter(VcWork* p) {
    Machine_ActionStateChange(p, VCSTAR_WAITFLY, -1, 0, 0.0f, 1.0f);
    vcWait_EnterAir(p);
}

void vcStarWaitFly_Anim(VcWork* p) {
    if (vcWaitVanish_CheckEnter(p) == 0) {
        return;
    }
}

void vcStarWaitFly_Input(VcWork* p) {
}

void vcStarWaitFly_Phys(VcWork* p) {
    vcLevelGlidePitch(p);
    vcLevelRoll(p);
    vcUprightKeepHeading(p);
    vcApplyGravity(p);
    vcStarClampAccel(p);
}

void vcStarWaitFly_Coll(VcWork* p) {
    vcStarAirEnvColl(p);
    fn_vcAirBounceOffWall(p);
    vcStarCheckCeiling(p);
    if (vcStarWaitFly_CheckLand(p) != 0) {
        return;
    }
}

s32 vcStarWaitFly_CheckLand(VcWork* p) {
    if (vcHasGroundContact(p)) {
        vcStarWaitFly_Land(p);
        return 1;
    }
    return 0;
}

void vcStarWaitFly_Land(VcWork* p) {
    vcResetProbe(p);
    vcAlignToGroundKeepSpeed(p);
    vcStarWaitRun_Enter(p);
}
