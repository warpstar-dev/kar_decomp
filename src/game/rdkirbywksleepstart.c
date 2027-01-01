#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"

void rdKirbyWkSleepStart_Enter(RdWork* p) {
    Rider_ActionStateChange(p, 0x7E, -1, 0, 0.0f, 1.0f, 0.0f);
}

void rdKirbyWkSleepStart_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirbyWkSleep_Enter(p);
    }
}

void rdKirbyWkSleepStart_Input(RdWork* p)
{
}

void rdKirbyWkSleepStart_Phys(RdWork* p) {
    Rider_DownPhys(p);
}

void rdKirbyWkSleepStart_Coll(RdWork* p) {
    rdGetOffDamage_Coll(p);
}

void rdKirbyWkSleepStart_PostColl(RdWork* p)
{
}

void rdKirbyWkSleepStart_Cam(RdWork* p) {
    fn_rdGetOff_UpdateCam(p);
}
