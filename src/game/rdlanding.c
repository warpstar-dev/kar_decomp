#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/machine.h"
#include "game/mpcoll.h"

void rdLanding_Anim(RdWork* p) {
}

void rdLanding_Input(RdWork* p) {
    f32 x;
    f32 y;
    Rider_ApplyStickCurves(p, &x, &y);
    MachineGObj_SetInput(p->machine_gobj, y, x, 0);
}

void rdLanding_Phys(RdWork* p) {
    Rider_UpdateSpringDelayedInput(p);
}

void rdLanding_Coll(void)
{
}

void rdLanding_PostColl(RdWork* p) {
    Rider_FollowMachine(p);
}

void rdLanding_Cam(RdWork* p) {
    Rider_UpdateCamFromMachine(p);
}
