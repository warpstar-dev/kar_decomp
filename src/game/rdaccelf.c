#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/machine.h"
#include "game/mpcoll.h"

void rdAccelF_Enter(RdWork* p) {
    Rider_UpdateTurnBlend(p, 14, 15);
}

void rdAccelF_Anim(RdWork* p) {
    Rider_UpdateTurnBlend(p, 14, 15);
}

void rdAccelF_Input(RdWork* p) {
    f32 x;
    f32 y;
    Rider_ApplyStickCurves(p, &x, &y);
    MachineGObj_SetInput(p->machine_gobj, y, x, 0);
}

void rdAccelF_Phys(RdWork* p) {
    Rider_UpdateSpringDelayedInput(p);
}

void rdAccelF_Coll(void)
{
}

void rdAccelF_PostColl(RdWork* p) {
    Rider_FollowMachine(p);
}

void rdAccelF_Cam(RdWork* p) {
    Rider_UpdateCamFromMachine(p);
}
