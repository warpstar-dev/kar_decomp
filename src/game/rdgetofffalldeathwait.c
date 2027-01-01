#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"
#include "game/cpdata.h"
#include "game/rdcommonstate.h"

void rdGetOffFallDeathWait_Enter(RdWork* p) {
    cpCheerFallDeath(p->player);
    Rider_ActionStateChange(p, RDSTATE_GETOFFFALLDEATHWAIT, -1, 0, 0.0f, 1.0f, 0.0f);
    Rider_ClearAllVel(p);
    Rider_ResetGroundVelMax(p);
    Rider_ResetAirVelMax(p);
    Rider_ClearMoveVel(p);
    Rider_ClearPush(p);
    p->fall_death = 1;
    p->no_hit_coll = 1;
    p->hidden = 1;
}

void rdGetOffFallDeathWait_Anim(RdWork* p)
{
}

void rdGetOffFallDeathWait_Input(RdWork* p)
{
}

void rdGetOffFallDeathWait_Phys(RdWork* p)
{
}

void rdGetOffFallDeathWait_Coll(RdWork* p)
{
}

void rdGetOffFallDeathWait_PostColl(RdWork* p)
{
}

void rdGetOffFallDeathWait_Cam(RdWork* p) {
    fn_rdGetOff_UpdateCam(p);
}
