#include "types.h"
#include "game/vcwork.h"
#include "game/vcdata.h"
#include "dolphin/mtx.h"
#include "game/machine.h"
#include "game/vcstate.h"
#include "dolphin/mtxtypes.h"

s32 vcWheelRunPushForward_CheckEnter(VcWork* p) {
    s32 c;
    if (p->nml_stickX >= stc_vcCommonParam->push_forward_stick && PSVECMag((Vec3*)&p->pos_delta.x) < 0.0405f) {
        c = 1;
    } else {
        c = 0;
    }
    if (c) {
        vcWheelRunPushForward_Enter(p);
        return 1;
    }
    return 0;
}

void vcWheelRunPushForward_Enter(VcWork* p) {
    Machine_ActionStateChange(p, VCWHEEL_RUNPUSHFORWARD, -1, 0, 0.0f, 1.0f);
    p->charging = 1;
    p->no_body_attack |= 1;
    p->run_push_forward = 1;
    p->mv.wheelrun.anim_rate = 1.0f;
}

void vcWheelRunPushForward_Anim(VcWork* p) {
    vcSetMotionRate(p, &p->motion, p->mv.wheelrun.anim_rate);
}

void vcWheelRunPushForward_Input(VcWork* p) {
    if (vcWheelRunPushEnd_CheckEnter(p) != 0) {
        return;
    }
    if (vcWheelRunPush_CheckEnterFromForward(p) != 0) {
        return;
    }
}

void vcWheelRunPushForward_Phys(VcWork* p) {
    Vec3 v;
    f32 s;
    vcApplyPushDrag(p);
    vcWheelApplyGroundFriction(p);
    vcWheelApplyRoughSpeedLoss(p);
    vcWheelAddDashAccel(p);
    vcWheelAddAccelBonus(p);
    if (vcWheelUpdateLandUpright(p) == 0) {
        vcUpright(p);
    }
    vcApplyWallTurn(p);
    vcUpdatePitch(p);
    vcWheelUpdateSteer(p);
    vcWheelApplySteerTurn(p);
    vcWheelApplySideGrip(p);
    s = stc_vcCommonParam->push_forward_speed * p->nml_stickX;
    vcWheelGetGroundForward(p, &v);
    p->push_vel.x = v.x * s;
    p->push_vel.y = v.y * s;
    p->push_vel.z = v.z * s;
    p->mv.wheelrun.anim_rate = p->nml_stickX * stc_vcCommonParam->push_forward_anim_rate;
    vcWheelApplyPushForwardBrake(p);
    vcWheelUpdateSpinJoint(p);
    vcWheelClampAccel(p);
    vcWheelUpdateGroundPush(p);
    vcWheelIncrementCharge(p);
}

void vcWheelRunPushForward_Coll(struct VcWork* p) {
    vcWheelRunPush_Coll(p);
}
