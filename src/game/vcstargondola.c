#include "types.h"
#include "game/vcwork.h"
#include "game/vcstate.h"
#include "game/machine.h"

void vcStarGondola_Enter(VcWork* p) {
    Machine_ActionStateChange(p, VCSTAR_GONDOLA, -1, 0, 0.0f, 1.0f);
    vcSetAirborne(p);
    vcStarEngineOff(p);
    vcStartGondola(p);
}

void vcStarGondola_EnterFromSave(VcWork* p, VcWorkSave* save) {
    Machine_ActionStateChange(p, VCSTAR_GONDOLA, -1, 0, 0.0f, 1.0f);
    vcSetAirborne(p);
    vcStarEngineOff(p);
    vcStartGondolaFromSave(p, save);
}

void vcStarGondola_Anim(VcWork* p) {
}

void vcStarGondola_Input(VcWork* p) {
}

void vcStarGondola_Phys(VcWork* p) {
    vcFollowGondola(p);
}

void vcStarGondola_Coll(VcWork* p) {
    vcGondola_Coll(p);
}
