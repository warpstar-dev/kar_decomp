#include "types.h"
#include "game/rider.h"
#include "game/rdstate.h"
#include "game/rdwork.h"
#include "game/rdcommonstate.h"

void rdSleepStart_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDSTATE_SLEEPSTART, -1, 0, 0.0f, 1.0f, 0.0f);
    p->state_on_interrupt = rdSleep_OnInterrupt;
    p->state_on_damage = rdSleep_OnDamage;
}

void rdSleepStart_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdSleep_Enter(p);
    }
}

void rdSleepStart_Input(RdWork* p) {
    rdSleep_Input(p);
}

void rdSleepStart_Phys(RdWork* p) {
    rdSleep_Phys(p);
}

void rdSleepStart_Coll(RdWork* p) {
    rdSleep_Coll(p);
}

void rdSleepStart_PostColl(RdWork* p) {
    rdSleep_PostColl(p);
}

void rdSleepStart_Cam(RdWork* p) {
    rdSleep_Cam(p);
}
