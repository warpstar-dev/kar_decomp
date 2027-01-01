#include "types.h"
#include "game/vcwork.h"
#include "game/vcstate.h"
#include "game/machine.h"

void vcWheelCannon_Enter(VcWork* p) {
    Machine_ActionStateChange(p, VCWHEEL_CANNON, -1, 0, 0.0f, 1.0f);
    vcSetAirborne(p);
    vcStartCannon(p);
}

void vcWheelCannon_Anim(struct VcWork* p)
{
}

void vcWheelCannon_Input(struct VcWork* p)
{
}

void vcWheelCannon_Phys(struct VcWork* p)
{
}

void vcWheelCannon_Coll(VcWork* p) {
    vcCannon_Coll(p);
}
