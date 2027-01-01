#include "types.h"
#include "game/vcwork.h"
#include "game/machine.h"
#include "game/vcstate.h"

s32 vcStarReadyPush_CheckEnter(VcWork* p) {
    if (vcStarIsChargeHeld(p)) {
        vcStarReadyPush_Enter(p);
        return 1;
    }
    return 0;
}

void vcStarReadyPush_Enter(VcWork* p) {
    Machine_ActionStateChange(p, VCSTAR_READYPUSH, -1, 0, 0.0f, 1.0f);
    vcStarStartCharge(p);
}

void vcStarReadyPush_Anim(VcWork* p) {
    vcStarRunPush_Anim(p);
}

void vcStarReadyPush_Input(VcWork* p) {
    if (vcStarReady_CheckEnter(p) == 0) {
        return;
    }
}

void vcStarReadyPush_Phys(VcWork* p) {
    if (p->ground_contact) {
        vcApplyLiftPush(p, 0.0f);
    } else {
        vcApplyLiftPush(p, -p->attr->star.push_sink);
    }
    vcStarChargeIfGrounded(p);
}

void vcStarReadyPush_Coll(VcWork* p) {
    vcStarPushEnvColl(p);
}

void vcStarRaceStart(VcWork* p) {
    switch (p->state) {
    case 0xC:
        vcStarRun_Enter(p);
        break;
    case 0xD:
        vcStarRunPush_Enter(p);
        break;
    }
}
