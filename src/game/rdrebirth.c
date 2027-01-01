#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/mpcoll.h"

void rdRebirth_Enter(RdWork* o) {
    RdWorkFn f = rdKindDescTable[o->kind]->rebirth_enter;
    if (f != NULL) {
        f(o);
    }
    o->rebirth = 1;
}

void rdRebirth_Anim(RdWork* p) {
}

void rdRebirth_Input(void)
{
}

void rdRebirth_Phys(RdWork* p) {
    Rider_UpdateSpringDelayedInput(p);
}

void rdRebirth_Coll(void)
{
}

void rdRebirth_PostColl(RdWork* p) {
    Rider_FollowMachine(p);
}

void rdRebirth_Cam(RdWork* p) {
    Rider_UpdateCamFromMachine(p);
}
