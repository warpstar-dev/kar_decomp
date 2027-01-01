#include "types.h"
#include "game/vcwork.h"
#include "game/vcstate.h"
#include "game/machine.h"

void vcStarFallDeath_Enter(VcWork* p) {
    Machine_ActionStateChange(p, VCSTAR_FALLDEATH, -1, 0x20, 0.0f, 1.0f);
}

void vcStarFallDeath_Anim(VcWork* p) {
    vcFallDeath_Anim(p);
}

void vcStarFallDeath_Input(VcWork* p) {
}

void vcStarFallDeath_Phys(VcWork* p) {
    if (p->mv.falldeath.fall_timer != 0) {
        vcUprightKeepHeading(p);
        vcApplyGravity(p);
        vcStarClampAccel(p);
    }
}

void vcStarFallDeath_Coll(VcWork* p) {
}
