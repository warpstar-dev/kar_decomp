#include "types.h"
#include "game/vcwork.h"
#include "game/vcstate.h"
#include "game/machine.h"

void vcWheelGondola_Enter(VcWork* p) {
    Machine_ActionStateChange(p, VCWHEEL_GONDOLA, -1, 0, 0.0f, 1.0f);
    vcSetAirborne(p);
    vcWheelEngineOff(p);
    vcStartGondola(p);
}

void vcWheelGondola_EnterFromSave(VcWork* p, VcWorkSave* save) {
    Machine_ActionStateChange(p, VCWHEEL_GONDOLA, -1, 0, 0.0f, 1.0f);
    vcSetAirborne(p);
    vcWheelEngineOff(p);
    vcStartGondolaFromSave(p, save);
}

void vcWheelGondola_Anim(struct VcWork* p)
{
}

void vcWheelGondola_Input(struct VcWork* p)
{
}

void vcWheelGondola_Phys(struct VcWork* o) {
    vcFollowGondola(o);
}

void vcWheelGondola_Coll(VcWork* p) {
    vcGondola_Coll(p);
}
