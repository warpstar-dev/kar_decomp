#include "types.h"
#include "game/rider.h"
#include "game/rdstate.h"
#include "game/rdwork.h"
#include "game/machine.h"
#include "game/mpcoll.h"

void rdMetaKnightReadyPush_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDMETAKNIGHT_READYPUSH, -1, 0x0, 0.0f, 1.0f, 0.0f);
}

void rdMetaKnightReadyPush_Anim(struct RdWork* p)
{
}

void rdMetaKnightReadyPush_HoldCharge(RdWork* p) {
    MachineGObj_SetInput(p->machine_gobj, 0.0f, 0.0f, 1);
}

void rdMetaKnightReadyPush_Input(RdWork* p) {
    MachineGObj_SetInput(p->machine_gobj, 0.0f, 0.0f, 1);
    if (rdMetaKnightReadyPushEnd_CheckEnter(p) != 0) return;
}

void rdMetaKnightReadyPush_Phys(struct RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdMetaKnightReadyPush_Coll(struct RdWork* p) {
    rdRun_Coll(p);
}

void rdMetaKnightReadyPush_PostColl(struct RdWork* p) {
    rdRun_PostColl(p);
}

void rdMetaKnightReadyPush_Cam(struct RdWork* p) {
    rdRun_Cam(p);
}
