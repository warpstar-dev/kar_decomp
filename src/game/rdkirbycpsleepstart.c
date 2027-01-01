#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"

void rdKirbyCpSleepStart_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirbyCpSleep_Enter(p);
    }
}

void rdKirbyCpSleepStart_Input(RdWork* p) {
    rdKirbyCpSleep_Input(p);
}

void rdKirbyCpSleepStart_Phys(RdWork* p) {
    rdKirbyCpSleep_Phys(p);
}

void rdKirbyCpSleepStart_Coll(RdWork* p) {
    rdKirbyCpSleep_Coll(p);
}

void rdKirbyCpSleepStart_PostColl(RdWork* p) {
    rdKirbyCpSleep_PostColl(p);
}

void rdKirbyCpSleepStart_Cam(RdWork* p) {
    rdKirbyCpSleep_Cam(p);
}
