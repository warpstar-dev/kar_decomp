#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/machine.h"
#include "game/mpcoll.h"

void rdFly_Enter(RdWork* p) {
    Rider_UpdateTurnBlend(p, 7, 8);
}

void rdFly_Anim(RdWork* p) {
    Rider_UpdateTurnBlend(p, 7, 8);
}

void rdFly_Input(RdWork* p) {
    f32 x;
    f32 y;
    Rider_ApplyStickCurves(p, &x, &y);
    MachineGObj_SetInput(p->machine_gobj, y, x, 0);
}

void rdFly_Phys(RdWork* p) {
    Rider_UpdateSpringDelayedInput(p);
}

void rdFly_Coll(void)
{
}

void rdFly_PostColl(RdWork* p) {
    Rider_FollowMachine(p);
}

void rdFly_Cam(RdWork* p) {
    Rider_UpdateCamFromMachine(p);
}
