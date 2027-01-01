#include "types.h"
#include "game/rider.h"
#include "game/mpcoll.h"
#include "game/rdwork.h"
#include "game/grlib.h"

void rdFallDeath_Input(void)
{
}

void rdFallDeath_Phys(RdWork* p) {
    Rider_UpdateSpringDelayedInput(p);
}

void rdFallDeath_Coll(void)
{
}

void rdFallDeath_PostColl(RdWork* p) {
    Rider_FollowMachine(p);
}

void rdFallDeath_Cam(RdWork* p) {
    Rider_UpdateCamFromMachine(p);
}

void Rider_UpdateBoundsDist(RdWork* o) {
    o->bounds_dist = grGetDistToBounds(&o->pos);
}
