#include "types.h"
#include "game/vcwork.h"
#include "game/vcstate.h"
#include "game/machine.h"

void vcWheelAdhere_Enter(VcWork* p) {
    Machine_ActionStateChange(p, VCWHEEL_ADHERE, -1, 0, 0.0f, 1.0f);
    vcWheelEngineOff(p);
}

void vcWheelAdhere_Anim(struct VcWork* p)
{
}

void vcWheelAdhere_Input(struct VcWork* p)
{
}

void vcWheelAdhere_Phys(struct VcWork* p)
{
}

void vcWheelAdhere_Coll(struct VcWork* p) {
    vcAttachedEnvColl(p);
}
