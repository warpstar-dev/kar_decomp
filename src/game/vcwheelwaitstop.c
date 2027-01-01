#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/vcstate.h"
#include "game/grlib.h"

void vcWheelWait_Enter(VcWork* p) {
    vcWheelEngineOff(p);
    if (vcWheelWaitJump_CheckEnter(p) == 0) {
        vcWheelWaitRun_Enter(p);
    }
}

s32 vcWheelWaitStop_CheckEnter(VcWork* p) {
    if (vcWaitStop_CanEnter(p)) {
        vcWheelWaitStop_Enter(p);
        return 1;
    }
    return 0;
}

void vcWheelWaitStop_Enter(VcWork* p) {
    Machine_ActionStateChange(p, VCWHEEL_WAITSTOP, -1, 0, 0.0f, 1.0f);
    vcWaitStop_Enter(p);
}

void vcWheelWaitStop_Anim(VcWork* p) {
    if (vcWaitVanish_CheckEnter(p) == 0) {
        return;
    }
}

void vcWheelWaitStop_Input(struct VcWork* p)
{
}

void vcWheelWaitStop_Phys(struct VcWork* vc) {
    vcWheelUpdateGroundPush(vc);
}

void vcWheelWaitStop_Coll(VcWork* p) {
    if (grIsFaceCollidable(p->cur_ground_tri) == 0) {
        vcWheelWaitJump_Enter(p);
        return;
    }
    if (vcWheelWaitRun_CheckEnter(p) != 0) {
        return;
    }
}
