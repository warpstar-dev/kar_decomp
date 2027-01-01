#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/vcstate.h"

s32 vcWheelReadyPushEnd_CheckEnter(VcWork* p) {
    if (p->charge_held == 0) {
        vcWheelReadyPushEnd_Enter(p);
        return 1;
    }
    return 0;
}

void vcWheelReadyPushEnd_Enter(VcWork* p) {
    Machine_ActionStateChange(p, VCWHEEL_READYPUSHEND, -1, 0, 0.0f, 1.0f);
}

void vcWheelReadyPushEnd_Anim(VcWork* p) {
    if (p->motion.ended) {
        vcWheelReady_Enter(p);
    } else {
        vcWheelReady_Anim(p);
    }
}

void vcWheelReadyPushEnd_Input(struct VcWork* p) {
    vcWheelReady_Input(p);
}

void vcWheelReadyPushEnd_Phys(VcWork* p) {
    vcWheelReady_Phys(p);
}

void vcWheelReadyPushEnd_Coll(struct VcWork* p) {
    vcWheelReady_Coll(p);
}

void vcWheelRaceStart(VcWork* p) {
    switch (p->state) {
    case 0xC:
        vcWheelRun_Enter(p);
        break;
    case 0xD:
        vcWheelRunPushStart_Enter(p, p->motion.frame);
        break;
    case 0xE:
        vcWheelRunPush_Enter(p, p->motion.frame);
        break;
    case 0xF:
        vcWheelRunPushEnd_Enter(p, p->motion.frame);
        break;
    }
}
