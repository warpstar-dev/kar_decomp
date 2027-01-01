#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/machine.h"
#include "game/mpcoll.h"

void rdRebound_Anim(RdWork* p) {
}

void rdRebound_Input(RdWork* p) {
    f32 x;
    f32 y;
    Rider_ApplyStickCurves(p, &x, &y);
    MachineGObj_SetInput(p->machine_gobj, y, x, 0);
}

void rdRebound_Phys(RdWork* p) {
    Rider_UpdateSpringDelayedInput(p);
}

void rdRebound_Coll(void)
{
}

void rdRebound_PostColl(RdWork* p) {
    Rider_FollowMachine(p);
}

void rdRebound_Cam(RdWork* p) {
    Rider_UpdateCamFromMachine(p);
}
