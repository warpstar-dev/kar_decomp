#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/vcstate.h"
#include "game/grlib.h"

void vcStarWait_Enter(VcWork* p) {
    vcStarEngineOff(p);
    if (vcStarWaitFly_CheckEnter(p) != 0) return;
    vcStarWaitRun_Enter(p);
}

s32 vcStarWaitStop_CheckEnter(VcWork* p) {
    if (vcWaitStop_CanEnter(p)) {
        vcStarWaitStop_Enter(p);
        return 1;
    }
    return 0;
}

void vcStarWaitStop_Enter(VcWork* p) {
    Machine_ActionStateChange(p, VCSTAR_WAITSTOP, -1, 0, 0.0f, 1.0f);
    vcWaitStop_Enter(p);
}

void vcStarWaitStop_Anim(VcWork* p) {
    if (vcWaitVanish_CheckEnter(p) == 0) {
        return;
    }
}

void vcStarWaitStop_Input(VcWork* p) {
}

void vcStarWaitStop_Phys(VcWork* p) {
    vcStarApplyGroundPush(p);
    vcStarLevelBody(p);
}

void vcStarWaitStop_Coll(VcWork* p) {
    if (grIsFaceCollidable(p->probe_tri) == 0) {
        vcStarWaitFly_Enter(p);
    } else {
        if (vcStarWaitRun_CheckEnter(p) != 0) {
            return;
        }
    }
}
