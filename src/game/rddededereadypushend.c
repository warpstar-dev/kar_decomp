#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"
#include "game/machine.h"
#include "game/mpcoll.h"

s32 rdDededeReadyPushEnd_CheckEnter(RdWork* p) {
    if (!(p->button & 0x100)) {
        rdDededeReadyPushEnd_Enter(p);
        return 1;
    }
    return 0;
}

void rdDededeReadyPushEnd_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDDEDEDE_READYPUSHEND, -1, 0x0, 0.0f, 1.0f, 0.0f);
    rdDededeReadyPushEnd_ClearMachineInput(p);
}

void rdDededeReadyPushEnd_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdDededeReady_Enter(p);
    }
}

void rdDededeReadyPushEnd_ClearMachineInput(RdWork* p) {
    MachineGObj_SetInput(p->machine_gobj, 0.0f, 0.0f, 0);
}

void rdDededeReadyPushEnd_Input(RdWork* p) {
    MachineGObj_SetInput(p->machine_gobj, 0.0f, 0.0f, 0);
    if (rdDededeReadyPushStart_CheckEnter(p) != 0) return;
}

void rdDededeReadyPushEnd_Phys(RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdDededeReadyPushEnd_Coll(RdWork* p) {
    rdDededeReadyPush_Coll(p);
}

void rdDededeReadyPushEnd_PostColl(RdWork* p) {
    rdDededeReadyPush_PostColl(p);
}

void rdDededeReadyPushEnd_Cam(RdWork* p) {
    rdDededeReadyPush_Cam(p);
}
