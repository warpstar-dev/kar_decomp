#include "types.h"
#include "game/vcwork.h"
#include "game/vcstate.h"
#include "game/machine.h"

void vcWheelDrop_Enter(VcWork* p, s32 x) {
    Machine_ActionStateChange(p, VCWHEEL_DROP, x, 0, 0.0f, 1.0f);
    vcWheelPlayLandingSFX(p);
}

void vcWheelDrop_Anim(VcWork* p) {
    if (vcDrop_CheckEnd(p) != 0) {
        vcWheelJump_Enter(p);
    }
}

void vcWheelDrop_Input(struct VcWork* p)
{
}

void vcWheelDrop_Phys(VcWork* p) {
    vcApplyAirDrag(p);
    vcWheelApplyGravity(p);
    vcWheelAddDashAccel(p);
    vcWheelAddAccelBonus(p);
    vcUprightKeepHeading(p);
    vcDrop_UpdatePitch(p);
    vcDrop_UpdateRoll(p);
    vcWheelUpdateSpinJoint(p);
    vcWheelClampAccel(p);
}

void vcWheelDrop_Coll(VcWork* p) {
    vcWheelAirEnvColl(p);
    if (vcCheckWallStuck(p) != 0) {
        return;
    }
    if (vcCheckAdhere(p) != 0) {
        return;
    }
    if (p->ground_contact) {
        vcDrop_BounceOffGround(p);
    }
    vcWheelUpdateGroundSurfaceEffect(p);
}
