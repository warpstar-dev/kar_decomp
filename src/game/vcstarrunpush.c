#include "types.h"
#include "game/sfxid.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/vcdata.h"
#include "game/vcstate.h"

s32 vcStarIsChargeHeld(VcWork* p) {
    if (p->charge_held != 0) {
        if (p->charge_none) {
            vcPlaySFX(p, SFX_cs_beep1, 1.0f);
        }
        return 1;
    }
    return 0;
}

s32 vcStarRunPush_CheckEnter(VcWork* p) {
    if (vcStarIsChargeHeld(p)) {
        vcStarRunPush_Enter(p);
        return 1;
    }
    return 0;
}

s32 vcStarRunPush_CheckEnterFromForward(VcWork* p) {
    if (!p->ground_contact || !(p->nml_stickX >= stc_vcCommonParam->push_forward_stick)) {
        vcStarRunPush_Enter(p);
        return 1;
    }
    return 0;
}

void vcStarStartCharge(VcWork* p) {
    if (vcSetGrounded(p) != 0) {
        p->lift_accum = 0.0f;
    }
    p->charging = 1;
    p->no_body_attack |= 1;
}

void vcStarRunPush_Enter(VcWork* p) {
    Machine_ActionStateChange(p, VCSTAR_RUNPUSH, -1, 0, 0.0f, 1.0f);
    vcStarStartCharge(p);
}

void vcStarRunPush_Anim(VcWork* p) {
}

void vcStarRunPush_Input(VcWork* p) {
    if (vcStarRun_CheckEnter(p) != 0) {
        return;
    }
    if (vcStarRunPushForward_CheckEnter(p) != 0) {
        return;
    }
}

void vcStarChargeIfGrounded(VcWork* p) {
    if (p->ground_contact) {
        vcIncrementCharge(p);
    }
}

void vcStarRunPush_Phys(VcWork* p) {
    vcApplyPushDrag(p);
    vcStarApplyRoughSpeedLoss(p);
    vcUpdatePitch(p);
    vcStarAlignUp(p);
    if (p->ground_contact) {
        vcApplyLiftPush(p, 0.0f);
    } else {
        vcApplyLiftPush(p, -p->attr->star.push_sink);
    }
    vcRotateDuringCharge(p);
    vcApplyWallTurn(p);
    vcStarTurnDownhill(p);
    vcStarApplyGroundThrust(p);
    vcStarAddDashAccel(p);
    vcStarAddAccelBonus(p);
    vcStarApplySlopeGravity(p);
    vcStarApplyFriction(p);
    vcStarClampAccel(p);
    vcStarApplyGroundPush(p);
    vcStarChargeIfGrounded(p);
    vcStarUpdateAccelPitch(p);
    vcStarUpdatePushRoll(p);
    vcStarUpdateSkidLevel(p);
}

void vcStarRunPush_Coll(VcWork* p) {
    vcStarSnapDownRideHeight(p);
    vcStarPushEnvColl(p);
    vcStarUpdateDashZone(p);
    vcUpdateRough(p);
    vcCheckWallHit(p);
    if (vcStarFlyPush_CheckEnter(p) == 0) {
        vcUpdateGroundSurfaceEffect(p);
        vcRequestGroundBump(p);
        vcStarUpdateBump(p);
        vcUpdateSkidAnim(p);
        if (vcCheckSpinPanel(p) != 0) {
            return;
        }
    }
}
