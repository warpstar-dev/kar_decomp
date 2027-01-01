#include "types.h"
#include "game/vcwork.h"
#include "game/vcstate.h"
#include "game/machine.h"

void vcStarRebirth_Enter(VcWork* p) {
    Machine_ActionStateChange(p, VCSTAR_REBIRTH, -1, 0, 0.0f, 1.0f);
}

void vcStarRebirth_Anim(VcWork* p) {
    if (p->motion.ended) {
        vcStarFly_Enter(p);
    }
}

void vcStarRebirth_Input(VcWork* p) {
}

void vcStarRebirth_Phys(VcWork* p) {
}

void vcStarRebirth_Coll(VcWork* p) {
    vcRebirth_Coll(p);
}
