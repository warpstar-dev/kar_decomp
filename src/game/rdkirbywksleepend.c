#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"

void rdKirbyWkSleepEnd_Enter(RdWork* p) {
    Rider_ActionStateChange(p, 0x80, -1, 4, 0.0f, 1.0f, 0.0f);
}

void rdKirbyWkSleepEnd_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        Rider_EndSleep(p);
        rdGetOffDamage_End(p);
    }
}

void rdKirbyWkSleepEnd_Input(RdWork* p)
{
}

void rdKirbyWkSleepEnd_Phys(RdWork* p) {
    rdGetOffDamage_Phys(p);
}

void rdKirbyWkSleepEnd_Coll(RdWork* p) {
    rdGetOffDamage_Coll(p);
}

void rdKirbyWkSleepEnd_PostColl(RdWork* p)
{
}

void rdKirbyWkSleepEnd_Cam(RdWork* p) {
    fn_rdGetOff_UpdateCam(p);
}
