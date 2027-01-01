#include "types.h"
#include "game/vcwork.h"
#include "game/vcstate.h"
#include "game/machine.h"
#include "game/grlib.h"

void vcStarAdhere_Enter(VcWork* p) {
    Machine_ActionStateChange(p, VCSTAR_ADHERE, -1, 0, 0.0f, 1.0f);
    vcStarEngineOff(p);
}

void vcStarAdhere_Anim(VcWork* p) {
}

void vcStarAdhere_Input(VcWork* p) {
}

void vcStarAdhere_Phys(VcWork* p) {
}

void vcStarAdhere_Coll(VcWork* p) {
    vcAttachedEnvColl(p);
    if (grIsFaceCollidable(p->adhere_face) == 0) {
        vcOnKO(p);
    }
}
