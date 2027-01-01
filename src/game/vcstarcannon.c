#include "types.h"
#include "game/vcwork.h"
#include "game/vcstate.h"
#include "game/machine.h"

void vcStarCannon_Enter(VcWork* p) {
    Machine_ActionStateChange(p, VCSTAR_CANNON, -1, 0, 0.0f, 1.0f);
    vcSetAirborne(p);
    vcStartCannon(p);
}

void vcStarCannon_Anim(VcWork* p) {
}

void vcStarCannon_Input(VcWork* p) {
}

void vcStarCannon_Phys(VcWork* p) {
}

void vcStarCannon_Coll(VcWork* p) {
    vcCannon_Coll(p);
}
