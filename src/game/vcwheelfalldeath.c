#include "types.h"
#include "game/vcwork.h"
#include "game/vcstate.h"
#include "game/machine.h"

void vcWheelFallDeath_Enter(VcWork* p) {
    Machine_ActionStateChange(p, VCWHEEL_FALLDEATH, -1, 32, 0.0f, 1.0f);
}

void vcWheelFallDeath_Anim(struct VcWork* p) {
    vcFallDeath_Anim(p);
}

void vcWheelFallDeath_Input(struct VcWork* p)
{
}

void vcWheelFallDeath_Phys(VcWork* p) {
    if (p->mv.falldeath.fall_timer != 0) {
        vcWheelApplyGravity(p);
        vcWheelSpinUp(p);
        vcWheelClampAccel(p);
    }
}

void vcWheelFallDeath_Coll(struct VcWork* p)
{
}
