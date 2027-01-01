#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"
#include "game/machine.h"
#include "game/mpcoll.h"

s32 rdKirbyReadyPushEnd_CheckEnter(RdWork* p) {
    if (!(p->button & 0x100)) {
        rdKirbyReadyPushEnd_Enter(p);
        return 1;
    }
    return 0;
}

void rdKirbyReadyPushEnd_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDKIRBY_READYPUSHEND, -1, 0, 0.0f, 1.0f, 0.0f);
    rdKirbyReadyPushEnd_ClearMachineInput(p);
}

void rdKirbyReadyPushEnd_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirbyReady_Enter(p);
    }
}

void rdKirbyReadyPushEnd_ClearMachineInput(RdWork* p) {
    MachineGObj_SetInput(p->machine_gobj, 0.0f, 0.0f, 0);
}

void rdKirbyReadyPushEnd_Input(RdWork* p) {
    MachineGObj_SetInput(p->machine_gobj, 0.0f, 0.0f, 0);
    if (rdKirbyReadyPushStart_CheckEnter(p) != 0) {
        return;
    }
}

void rdKirbyReadyPushEnd_Phys(RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdKirbyReadyPushEnd_Coll(RdWork* p) {
    rdKirbyReadyPush_Coll(p);
}

void rdKirbyReadyPushEnd_PostColl(RdWork* p) {
    rdKirbyReadyPush_PostColl(p);
}

void rdKirbyReadyPushEnd_Cam(RdWork* p) {
    rdKirbyReadyPush_Cam(p);
}
