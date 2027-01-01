#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"

void rdKirbyGordoRun_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDKIRBY_GORDORUN, -1, 0, 0.0f, 1.0f, 0.0f);
    p->state_on_interrupt = rdKirbyGordo_OnInterrupt;
    p->state_on_damage = rdKirbyGordo_OnDamage;
}

void rdKirbyGordoRun_Anim(RdWork* p)
{
}

void rdKirbyGordoRun_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
    if (rdKirbyGordoPushStart_CheckEnter(p) != 0) {
        return;
    }
}

void rdKirbyGordoRun_Phys(RdWork* p) {
    rdKirbyRun_Phys(p);
}

void rdKirbyGordoRun_Coll(RdWork* p) {
    rdKirbyRun_Coll(p);
}

void rdKirbyGordoRun_PostColl(RdWork* p) {
    rdRun_PostColl(p);
}

void rdKirbyGordoRun_Cam(RdWork* p) {
    rdKirbyRun_Cam(p);
}
