#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/rdstate.h"

void rdKirbyCpSleepEnd_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDKIRBY_CPSLEEPEND, -1, 4, 0.0f, 1.0f, 0.0f);
}

void rdKirbyCpSleepEnd_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        Rider_EndSleep(p);
        rdKirbyCopySleep_Remove(p);
        rdKirby_EnterDefaultState(p);
    }
}

void rdKirbyCpSleepEnd_Input(RdWork* p)
{
}

void rdKirbyCpSleepEnd_Phys(RdWork* p) {
    rdKirbyCpSleep_Phys(p);
}

void rdKirbyCpSleepEnd_Coll(RdWork* p) {
    rdKirbyCpSleep_Coll(p);
}

void rdKirbyCpSleepEnd_PostColl(RdWork* p) {
    rdKirbyCpSleep_PostColl(p);
}

void rdKirbyCpSleepEnd_Cam(RdWork* p) {
    rdKirbyCpSleep_Cam(p);
}
