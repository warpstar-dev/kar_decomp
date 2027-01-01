#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/vcstate.h"

s32 vcStarFlyPush_CheckEnter(VcWork* p) {
    if (vcStarHasNoGroundBelow(p) != 0) {
        vcStarFlyPush_Enter(p);
        return 1;
    }
    return 0;
}

s32 vcStarFlyPush_CheckEnterFromFly(VcWork* p) {
    if (vcStarIsChargeHeld(p) != 0) {
        vcStarFlyPush_EnterFromFly(p);
        return 1;
    }
    return 0;
}

void vcStarFlyPush_EnterFromFly(VcWork* p) {
    Machine_ActionStateChange(p, VCSTAR_FLYPUSH, -1, 0, 0.0f, 1.0f);
    p->flying = 1;
    p->charging = 1;
    p->no_body_attack |= 1;
}

void vcStarFlyPush_Enter(VcWork* p) {
    Machine_ActionStateChange(p, VCSTAR_FLYPUSH, -1, 0, 0.0f, 1.0f);
    p->flying = 1;
    p->charging = 1;
    p->no_body_attack |= 1;
    vcSetAirborne(p);
}

void vcStarFlyPush_Anim(VcWork* p) {
}

void vcStarFlyPush_Input(VcWork* p) {
    if (vcStarFly_CheckEnterFromPush(p) == 0) {
        return;
    }
}

void vcStarFlyPush_Phys(VcWork* p) {
    vcStarApplyGrip(p);
    vcLevelGlidePitch(p);
    vcLevelRoll(p);
    vcUprightKeepHeading(p);
    vcApplyWallTurn(p);
    vcStarSetPushAlongGravity(p, p->attr->star.fly_push_sink);
    vcStarAddDashAccel(p);
    vcStarAddAccelBonus(p);
    vcApplyGravity(p);
    vcStarClampAccel(p);
}

void vcStarFlyPush_Coll(VcWork* p) {
    vcStarAirEnvColl(p);
    vcStarUpdateDashZone(p);
    if (vcCheckWallStuck(p) != 0) {
        return;
    }
    fn_vcAirBounceOffWall(p);
    vcStarCheckCeiling(p);
    if (vcCheckAdhere(p) != 0) {
        return;
    }
    if (vcDrop_CheckEnter(p) != 0) {
        return;
    }
    if (vcCheckLanding(p) != 0) {
        vcStarRunPush_Enter(p);
        return;
    }
    if (vcStarLanding_CheckEnter(p) != 0) {
        return;
    }
}
