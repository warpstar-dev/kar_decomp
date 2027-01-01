#include "types.h"
#include "game/vcwork.h"
#include "game/vcstate.h"
#include "game/machine.h"

void vcWheelBreakDown_Enter(VcWork* p) {
    Machine_ActionStateChange(p, VCWHEEL_BREAKDOWN, -1, 0x20, 0.0f, 1.0f);
}

void vcWheelBreakDown_Anim(VcWork* p) {
    if (p->motion.ended) {
        vcBreakDown_Explode(p);
    }
}

void vcWheelBreakDown_Input(struct VcWork* p)
{
}

void vcWheelBreakDown_Phys(VcWork* p) {
    vcApplyGravity(p);
    vcApplyAirDrag(p);
    vcWheelClampAccel(p);
}

void vcWheelBreakDown_Coll(VcWork* p) {
    vcWheelAirEnvColl(p);
    if (p->ground_contact) {
        vcBounceOffGround(p, 1.0f);
    }
    vcUpdateGroundSurfaceEffect(p);
}
