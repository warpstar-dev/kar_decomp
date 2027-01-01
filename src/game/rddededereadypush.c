#include "types.h"
#include "game/rider.h"
#include "game/rdstate.h"
#include "game/rdwork.h"
#include "game/machine.h"
#include "game/mpcoll.h"

void rdDededeReadyPush_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDDEDEDE_READYPUSH, -1, 0x0, 0.0f, 1.0f, 0.0f);
}

void rdDededeReadyPush_Anim(RdWork* p)
{
}

void rdDededeReadyPush_HoldCharge(RdWork* p) {
    MachineGObj_SetInput(p->machine_gobj, 0.0f, 0.0f, 1);
}

void rdDededeReadyPush_Input(RdWork* p) {
    MachineGObj_SetInput(p->machine_gobj, 0.0f, 0.0f, 1);
    if (rdDededeReadyPushEnd_CheckEnter(p) != 0) return;
}

void rdDededeReadyPush_Phys(RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdDededeReadyPush_Coll(RdWork* p) {
    rdRun_Coll(p);
}

void rdDededeReadyPush_PostColl(RdWork* p) {
    rdRun_PostColl(p);
}

void rdDededeReadyPush_Cam(RdWork* p) {
    rdRun_Cam(p);
}
