#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/rdstate.h"
#include "game/rdcommonstate.h"

void rdGetOffDamageFall_Start(RdWork* p) {
    rdGetOffDamageFall_Enter(p);
    Rider_ClearMoveVel(p);
}

void rdGetOffDamageFall_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDSTATE_GETOFFDAMAGEFALL, -1, 0, 0.0f, 1.0f, 0.0f);
    Rider_SetNullCallbacks(p);
    Rider_SetFalling(p);
    Rider_ResetAirVelMax(p);
    p->unable_ability = 1;
    p->no_bump = 1;
}

void rdGetOffDamageFall_Anim(RdWork* p) {
    rdGetOffDamage_UpdateTimer(p, 1);
}

void rdGetOffDamageFall_Input(RdWork* p)
{
}

void rdGetOffDamageFall_Phys(RdWork* p) {
    Rider_AirPhys(p);
}

void rdGetOffDamageFall_Coll(RdWork* p) {
    Rider_AirColl(p, rdGetOffDownBound_Enter);
}

void rdGetOffDamageFall_PostColl(RdWork* p)
{
}

void rdGetOffDamageFall_Cam(RdWork* p) {
    fn_rdGetOff_UpdateCam(p);
}
