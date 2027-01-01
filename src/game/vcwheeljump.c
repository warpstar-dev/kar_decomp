#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "dolphin/mtxtypes.h"
#include "game/lbvector.h"
#include "msl/math.h"
#include "game/vcstate.h"
#include "msl/math_inline.h"

s32 vcWheelJump_CheckEnterFromPush(VcWork* p) {
    if (p->charge_held == 0) {
        vcWheelJump_EnterFromPush(p);
        return 1;
    }
    return 0;
}

s32 vcWheelIsAirborne(VcWork* p) {
    s32 r = p->ground_contact == 0;
    return r;
}

s32 vcWheelJump_CheckEnter(VcWork* p) {
    s32 r;
    Vec3 v;
    f32 a;
    f32 d;

    if (vcWheelIsAirborne(p) != 0) {
        r = 1;
        if (p->damaged || p->sleeping || p->ground_frames < p->attr->wheel.takeoff_ground_frames) {
            r = 0;
        } else if (p->prev_ground_contact) {
            d = p->prev_ground_normal.x * p->forward.x + p->prev_ground_normal.y * p->forward.y + p->prev_ground_normal.z * p->forward.z;
            if (1.0 - fabs(d) < 0.000009999999747378752) {
                r = 0;
            } else {
                lbvector_CrossNormalize(&p->prev_ground_normal, &p->forward, &v);
                a = lbvector_AngleBetweenUnit(&v, &p->gravity_dir) - 1.5707963267948966;
                if (fabs(a) > 0.017453292f * p->attr->wheel.takeoff_tilt_max) {
                    r = 0;
                }
            }
        } else {
            r = 0;
        }
        if (r) {
            vcWheelJump_EnterWithTakeoff(p);
        } else {
            vcWheelJump_Enter(p);
        }
        return 1;
    }
    return 0;
}

void vcWheelJump_EnterFromPush(VcWork* p) {
    Machine_ActionStateChange(p, VCWHEEL_JUMP, -1, 0, 0.0f, 1.0f);
    p->jumping = 1;
    if (!(p->charge_max)) {
        vcResetCharge(p);
    }
}

void vcWheelJump_EnterWithTakeoff(VcWork* p) {
    Machine_ActionStateChange(p, VCWHEEL_JUMP, -1, 0, 0.0f, 1.0f);
    p->jumping = 1;
    if (!(p->charge_max)) {
        vcResetCharge(p);
    }
    vcTakeoff(p, 1);
}

void vcWheelJump_Enter(VcWork* p) {
    Machine_ActionStateChange(p, VCWHEEL_JUMP, -1, 0, 0.0f, 1.0f);
    p->jumping = 1;
    if (!(p->charge_max)) {
        vcResetCharge(p);
    }
    vcTakeoff(p, 0);
}

void vcWheelJump_Anim(struct VcWork* p)
{
}

void vcWheelJump_Input(VcWork* p) {
    if (vcWheelJumpPush_CheckEnter(p) == 0) {
        return;
    }
}

void vcWheelJump_Phys(VcWork* p) {
    vcApplyAirDrag(p);
    vcWheelApplyGravity(p);
    vcWheelAddDashAccel(p);
    vcWheelAddAccelBonus(p);
    vcUprightKeepHeading(p);
    vcApplyWallTurn(p);
    vcSteerGlidePitch(p);
    vcSteerRoll(p);
    vcWheelUpdateAirSpin(p);
    vcApplyTakeoffAccel(p);
    vcWheelUpdateSpinJoint(p);
    vcWheelClampAccel(p);
}

void vcWheelJump_Coll(VcWork* p) {
    vcWheelAirEnvColl(p);
    vcUpdateDashZone(p);
    if (vcCheckWallStuck(p) != 0) {
        return;
    }
    fn_vcAirBounceOffWall(p);
    vcBounceOffCeiling(p);
    if (vcCheckAdhere(p) != 0) {
        return;
    }
    if (vcDrop_CheckEnter(p) != 0) {
        return;
    }
    if (vcCheckLanding(p) != 0) {
        if (p->perfect_landing) {
            vcWheelApplyPerfectLandThrust(p);
            vcWheelPlayLandingSFX(p);
        }
        vcWheelRun_Enter(p);
        return;
    }
    if (vcWheelLanding_CheckEnter(p) != 0) {
        return;
    }
}
