#include "types.h"
#include "game/rider.h"
#include "game/rdstate.h"
#include "game/rdwork.h"
#include "game/machine.h"
#include "game/mpcoll.h"

void rdKirbyReadyPush_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDKIRBY_READYPUSH, -1, 0, 0.0f, 1.0f, 0.0f);
}

void rdKirbyReadyPush_Anim(RdWork* p)
{
}

void rdKirbyReadyPush_HoldCharge(RdWork* p) {
    MachineGObj_SetInput(p->machine_gobj, 0.0f, 0.0f, 1);
}

void rdKirbyReadyPush_Input(RdWork* p) {
    MachineGObj_SetInput(p->machine_gobj, 0.0f, 0.0f, 1);
    if (rdKirbyReadyPushEnd_CheckEnter(p) != 0) {
        return;
    }
}

void rdKirbyReadyPush_Phys(RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdKirbyReadyPush_Coll(RdWork* p) {
    rdRun_Coll(p);
}

void rdKirbyReadyPush_PostColl(RdWork* p) {
    rdRun_PostColl(p);
}

void rdKirbyReadyPush_Cam(RdWork* p) {
    rdRun_Cam(p);
}
