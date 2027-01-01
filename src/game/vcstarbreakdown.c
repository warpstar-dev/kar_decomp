#include "types.h"
#include "game/vcwork.h"
#include "game/vcstate.h"
#include "game/machine.h"

void vcStarBreakDown_Enter(VcWork* p) {
    Machine_ActionStateChange(p, VCSTAR_BREAKDOWN, -1, 0x20, 0.0f, 1.0f);
}

void vcStarBreakDown_Anim(VcWork* p) {
    if (p->motion.ended) {
        vcBreakDown_Explode(p);
    }
}

void vcStarBreakDown_Input(VcWork* p) {
}

void vcStarBreakDown_Phys(VcWork* p) {
    vcStarApplyGrip(p);
    vcUprightKeepHeading(p);
    vcApplyGravity(p);
    vcStarClampAccel(p);
}

void vcStarBreakDown_Coll(VcWork* p) {
    vcStarAirEnvColl(p);
    if (p->ground_contact) {
        vcBounceOffGround(p, 1.0f);
    }
    vcUpdateGroundSurfaceEffect(p);
}
