#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/machine.h"
#include "game/mpcoll.h"

void rdAccelN_Enter(RdWork* p) {
    Rider_UpdateTurnBlend(p, 10, 11);
}

void rdAccelN_Anim(RdWork* p) {
    Rider_UpdateTurnBlend(p, 10, 11);
}

void rdAccelN_Input(RdWork* p) {
    f32 x;
    f32 y;
    Rider_ApplyStickCurves(p, &x, &y);
    MachineGObj_SetInput(p->machine_gobj, y, x, 0);
}

void rdAccelN_Phys(RdWork* p) {
    Rider_UpdateSpringDelayedInput(p);
}

void rdAccelN_Coll(void)
{
}

void rdAccelN_PostColl(RdWork* p) {
    Rider_FollowMachine(p);
}

void rdAccelN_Cam(RdWork* p) {
    Rider_UpdateCamFromMachine(p);
}
