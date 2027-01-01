#include "types.h"
#include "game/vcwork.h"
#include "game/vcstate.h"
#include "game/machine.h"

void vcWheelRebirth_Enter(VcWork* p) {
    Machine_ActionStateChange(p, VCWHEEL_REBIRTH, -1, 0, 0.0f, 1.0f);
}

void vcWheelRebirth_Anim(VcWork* p) {
    if (p->motion.ended) {
        vcWheelJump_Enter(p);
    }
}

void vcWheelRebirth_Input(struct VcWork* p)
{
}

void vcWheelRebirth_Phys(struct VcWork* p)
{
}

void vcWheelRebirth_Coll(VcWork* p) {
    vcRebirth_Coll(p);
}
