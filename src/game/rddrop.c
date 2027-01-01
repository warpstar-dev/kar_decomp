#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/machine.h"
#include "game/mpcoll.h"

void rdDrop_Anim(RdWork* p) {
}

void rdDrop_Input(RdWork* p) {
    f32 x;
    f32 y;
    Rider_ApplyStickCurves(p, &x, &y);
    MachineGObj_SetInput(p->machine_gobj, y, x, 0);
}

void rdDrop_Phys(RdWork* p) {
    Rider_UpdateSpringDelayedInput(p);
}

void rdDrop_Coll(void)
{
}

void rdDrop_PostColl(RdWork* p) {
    Rider_FollowMachine(p);
}

void rdDrop_Cam(RdWork* p) {
    Rider_UpdateCamFromMachine(p);
}
