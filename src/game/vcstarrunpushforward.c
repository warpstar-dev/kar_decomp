#include "types.h"
#include "game/vcwork.h"
#include "game/vcdata.h"
#include "dolphin/mtx.h"
#include "game/machine.h"
#include "game/vcstate.h"

static inline s32 check(VcWork* p) {
    if (p->ground_contact && p->nml_stickX >= stc_vcCommonParam->push_forward_stick &&
        PSVECMag(&p->pos_delta) < 0.0405f) {
        return 1;
    }
    return 0;
}

s32 vcStarRunPushForward_CheckEnter(VcWork* p) {
    if (check(p)) {
        vcStarRunPushForward_Enter(p);
        return 1;
    }
    return 0;
}

void vcStarRunPushForward_Enter(VcWork* p) {
    Machine_ActionStateChange(p, VCSTAR_RUNPUSHFORWARD, -1, 0, 0.0f, 1.0f);
    vcStarStartCharge(p);
    p->run_push_forward = 1;
    p->mv.starrun.anim_rate = 1.0f;
}

void vcStarRunPushForward_Anim(VcWork* p) {
    vcSetMotionRate(p, &p->motion, p->mv.starrun.anim_rate);
}

void vcStarRunPushForward_Input(VcWork* p) {
    if (vcStarRun_CheckEnter(p) != 0) {
        return;
    }
    if (vcStarRunPush_CheckEnterFromForward(p) != 0) {
        return;
    }
}

void vcStarRunPushForward_Phys(VcWork* p) {
    f32 s;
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
    s = stc_vcCommonParam->push_forward_speed * p->nml_stickX;
    p->push_vel.x = p->forward.x * s + p->push_vel.x;
    p->push_vel.y = p->forward.y * s + p->push_vel.y;
    p->push_vel.z = p->forward.z * s + p->push_vel.z;
    p->mv.starrun.anim_rate = p->nml_stickX * stc_vcCommonParam->push_forward_anim_rate;
    vcStarAddDashAccel(p);
    vcStarAddAccelBonus(p);
    vcStarApplyPushForwardBrake(p);
    vcStarClampAccel(p);
    vcStarApplyGroundPush(p);
    vcStarChargeIfGrounded(p);
    vcStarUpdateAccelPitch(p);
    vcStarUpdatePushRoll(p);
}

void vcStarRunPushForward_Coll(VcWork* p) {
    vcStarRunPush_Coll(p);
}
