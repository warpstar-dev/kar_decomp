#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/vcstate.h"
#include "game/lbvector.h"
#include "game/grlib.h"

s32 vcStarLanding_CheckEnter(VcWork* p) {
    if (p->floor_contact) {
        vcStarLanding_Enter(p);
        return 1;
    }
    return 0;
}

void vcStarLanding_Enter(VcWork* p) {
    s32 t;
    vcSetLandSlopeDir(p);
    vcUpdateLandSteep(p);
    Machine_ActionStateChange(p, VCSTAR_LANDING, vcLanding_MotionTable[p->land_slope_dir][p->land_steep], 0, 0.0f, 1.0f);
    p->landing = 1;
    vcResetProbe(p);
    vcGetUnderContactOfs(p, &p->mv.starlanding.contact_dir);
    lbvector_NormalizeWithAxisFallback(&p->mv.starlanding.contact_dir, &p->mv.starlanding.contact_dir);
    p->mv.starlanding.ground_found = 0;
    vcSetGrounded(p);
    vcPlayGroundLandingSFX(p, p->ground_material);
    t = grGetMaterialEffectColumn(p->ground_material);
    vcRequestLandingEffect(p, t);
    vcProjectVelOntoGround(p);
}

void vcStarLanding_Anim(VcWork* p) {
    if (p->motion.ended) {
        vcStarRun_Enter(p);
    }
}

void vcStarLanding_Input(VcWork* p) {
}

void vcStarLanding_Phys(VcWork* p) {
    vcApplyGroundDrag(p);
    vcStarApplyRoughSpeedLoss(p);
    vcStarAlignUp(p);
    vcRotateDuringCharge(p);
    vcApplyWallTurn(p);
    vcStarTurnDownhill(p);
    vcStarApplyGroundThrust(p);
    vcStarAddBoostAccel(p);
    vcStarAddDashAccel(p);
    vcStarAddAccelBonus(p);
    vcStarApplySlopeGravity(p);
    vcStarApplyFriction(p);
    vcStarClampAccel(p);
    vcStarApplyGroundPush(p);
    vcStarLevelBody(p);
    vcStarUpdateSkidLevel(p);
}

static inline s32 check(VcWork* p) {
    if (vcStarHasNoGroundBelow(p) != 0) {
        if (p->mv.starlanding.ground_found != 0) {
            return 1;
        }
        if (vcUpdateProbeHit(p, &p->mv.starlanding.contact_dir, p->attr->star.probe_dist) == 0) {
            return 1;
        }
    } else {
        p->mv.starlanding.ground_found = 1;
    }
    return 0;
}

void vcStarLanding_Coll(VcWork* p) {
    vcStarKeepRideHeight(p);
    vcStarGroundEnvColl(p);
    vcStarApplySlopeSpeedLoss(p);
    vcStarUpdateDashZone(p);
    vcUpdateRough(p);
    vcCheckWallHit(p);
    if (check(p)) {
        vcStarFly_Enter(p);
    } else {
        vcUpdateGroundSurfaceEffect(p);
        vcStarRequestProbeBump(p);
        vcStarUpdateBump(p);
        vcUpdateSkidAnim(p);
    }
}
