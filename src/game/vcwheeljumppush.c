#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/vcstate.h"

s32 vcWheelJumpPush_CheckEnterFromPush(VcWork* p) {
    if (vcWheelIsAirborne(p)) {
        vcWheelJumpPush_EnterFromPush(p);
        return 1;
    }
    return 0;
}

s32 vcWheelJumpPush_CheckEnter(VcWork* p) {
    if (vcIsChargeHeld(p)) {
        vcWheelJumpPush_Enter(p);
        return 1;
    }
    return 0;
}

void vcWheelJumpPush_EnterFromPush(VcWork* p) {
    Machine_ActionStateChange(p, VCWHEEL_JUMPPUSH, -1, 0, 0.0f, 1.0f);
    p->jumping = 1;
    p->charging = 1;
    p->no_body_attack |= 1;
    vcSetAirborne(p);
}

void vcWheelJumpPush_Enter(VcWork* p) {
    Machine_ActionStateChange(p, VCWHEEL_JUMPPUSH, -1, 0, 0.0f, 1.0f);
    p->jumping = 1;
    p->charging = 1;
    p->no_body_attack |= 1;
}

void vcWheelJumpPush_Anim(struct VcWork* p)
{
}

void vcWheelJumpPush_Input(VcWork* p) {
    if (vcWheelJump_CheckEnterFromPush(p) == 0) {
        return;
    }
}

void vcWheelJumpPush_Phys(VcWork* p) {
    vcApplyAirDrag(p);
    vcWheelApplyGravity(p);
    vcWheelAddDashAccel(p);
    vcWheelAddAccelBonus(p);
    vcUpright(p);
    vcApplyWallTurn(p);
    {
        f32 s = p->attr->wheel.jump_push_sink;
        p->push_vel.x = p->gravity_dir.x * s;
        p->push_vel.y = p->gravity_dir.y * s;
        p->push_vel.z = p->gravity_dir.z * s;
    }
    vcWheelUpdateAirSpin(p);
    vcWheelUpdateSpinJoint(p);
    vcWheelClampAccel(p);
}

void vcWheelJumpPush_Coll(VcWork* p) {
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
        vcWheelRunPush_EnterAtStart(p);
        return;
    }
    if (vcWheelLanding_CheckEnter(p) != 0) {
        return;
    }
}
