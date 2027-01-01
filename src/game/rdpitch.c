#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/machine.h"
#include "game/mpcoll.h"

void rdPitch_Input(RdWork* p) {
    f32 x;
    f32 y;
    Rider_ApplyStickCurves(p, &x, &y);
    MachineGObj_SetInput(p->machine_gobj, y, x, 0);
}

void rdPitch_Phys(RdWork* p) {
    Rider_UpdateSpringDelayedInput(p);
}

void rdPitch_Coll(void)
{
}

void rdPitch_PostColl(RdWork* p) {
    Rider_FollowMachine(p);
}

void rdPitch_Cam(RdWork* p) {
    Rider_UpdateCamFromMachine(p);
}
