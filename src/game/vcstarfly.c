#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/vcstate.h"

s32 vcStarFly_CheckEnterFromPush(VcWork* p) {
    if (p->charge_held == 0) {
        vcStarFly_EnterFromPush(p);
        return 1;
    }
    return 0;
}

s32 vcStarHasNoGroundBelow(VcWork* p) {
    s32 r = vcProbeGround(p, p->attr->star.probe_dist) == 0;
    return r;
}

s32 vcStarFly_CheckEnter(VcWork* p) {
    if (vcStarHasNoGroundBelow(p)) {
        if (p->damaged || p->sleeping) {
            vcStarFly_Enter(p);
        } else {
            vcStarFly_EnterWithTakeoff(p);
        }
        return 1;
    }
    return 0;
}

void vcStarFly_EnterFromPush(VcWork* p) {
    Machine_ActionStateChange(p, VCSTAR_FLY, -1, 0, 0.0f, 1.0f);
    p->flying = 1;
    p->fly_frames = p->attr->star.fly_ramp_frames;
}

void vcStarFly_EnterWithTakeoff(VcWork* p) {
    Machine_ActionStateChange(p, VCSTAR_FLY, -1, 0, 0.0f, 1.0f);
    p->flying = 1;
    p->fly_frames = 0;
    vcTakeoff(p, 1);
}

void vcStarFly_Enter(VcWork* p) {
    Machine_ActionStateChange(p, VCSTAR_FLY, -1, 0, 0.0f, 1.0f);
    p->flying = 1;
    p->fly_frames = 0;
    vcTakeoff(p, 0);
}

void vcStarFly_Anim(VcWork* p) {
    p->fly_frames++;
}

void vcStarFly_Input(VcWork* p) {
    if (vcStarFlyPush_CheckEnterFromFly(p) == 0) {
        return;
    }
}

void vcStarFly_Phys(VcWork* p) {
    f32 t;
    vcStarApplyGrip(p);
    if (p->fly_frames > p->attr->star.fly_ramp_frames) {
        t = vcStarGetAirRecoverRatio(p);
    } else {
        t = (f32)p->fly_frames / (f32)p->attr->star.fly_ramp_frames;
    }
    vcStarApplyAirImpulse(p, &p->base_forward, &p->base_up, t);
    vcSteerGlidePitch(p);
    vcSteerRoll(p);
    vcUprightKeepHeading(p);
    vcApplyWallTurn(p);
    vcStarApplyAirThrust(p);
    vcStarAddDashAccel(p);
    vcStarAddAccelBonus(p);
    vcApplyGravity(p);
    vcStarClampAccel(p);
    vcAddChargeInAir(p, p->param.fly_charge_rate);
}

void vcStarFly_Coll(VcWork* p) {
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
        vcStarRun_Enter(p);
        return;
    }
    if (vcStarLanding_CheckEnter(p) != 0) {
        return;
    }
}
