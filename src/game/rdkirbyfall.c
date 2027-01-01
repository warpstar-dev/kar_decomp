#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/rdstate.h"

void rdKirbyFall_Start(RdWork* a) {
    rdKirbyFall_Enter(a);
    Rider_ClearMoveVel((RdWork*)a);
}

void rdKirbyFall_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDKIRBY_FALL, -1, 0, 0.0f, 1.0f, 0.0f);
    Rider_SetNullCallbacks(p);
    Rider_SetFalling(p);
    Rider_ResetAirVelMax(p);
}

void rdKirbyFall_Anim(RdWork* p)
{
}

void rdKirbyFall_Input(RdWork* p) {
    rdKirby_AirInput(p, p->attr.kirby->stick_dead_zone);
}

void rdKirbyFall_Phys(RdWork* p) {
    rdKirby_ApplyAirAccel(p);
}

void rdKirbyFall_Coll(RdWork* p) {
    Rider_AirColl(p, rdKirbyWkLanding_Enter);
}

void rdKirbyFall_PostColl(RdWork* p) {
    Rider_UpdateAwayFromDismount(p);
}

void rdKirbyFall_Cam(RdWork* p) {
    fn_rdGetOff_UpdateCam(p);
}
