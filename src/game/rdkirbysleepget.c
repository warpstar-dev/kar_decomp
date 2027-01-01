#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/rdstate.h"
#include "game/cpdata.h"
#include "game/mpcoll.h"

void rdKirbySleepGet_Enter(RdWork* p) {
    cpCheerSleepGet(p->player);
    Rider_ActionStateChange(p, RDKIRBY_SLEEPGET, -1, 0, 0.0f, 1.0f, 0.0f);
    Rider_SetCopyKind(p, 2, 0);
    rdKirbyCopySleep_GiveHat(p);
    Rider_SetCopyTimer(p, 0);
    p->ability_on_interrupt = rdKirbyCopySleep_OnInterrupt;
    p->ability_on_damage = rdKirbyCopySleep_OnDamage;
}

void rdKirbySleepGet_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirbyCpSleep_Enter(p);
    }
}

void rdKirbySleepGet_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
}

void rdKirbySleepGet_Phys(RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdKirbySleepGet_Coll(RdWork* p) {
    rdRun_Coll(p);
}

void rdKirbySleepGet_PostColl(RdWork* p) {
    rdRun_PostColl(p);
}

void rdKirbySleepGet_Cam(RdWork* p) {
    rdRun_Cam(p);
}
