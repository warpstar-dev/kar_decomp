#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rddata.h"

void rdKirbyWkSleep_Enter(RdWork* p) {
    Rider_ActionStateChange(p, 0x7F, -1, 4, 0.0f, 1.0f, 0.0f);
    Rider_StartSleep(p);
    Rider_StartMash(p, 0, 1, stc_rdCommonParam->sleep_mash_time);
    p->sleeping = 1;
    p->unable_ability = 1;
}

void rdKirbyWkSleep_Anim(RdWork* p) {
    p->mash.timer = p->mash.timer - stc_rdCommonParam->sleep_mash_decay;
    p->sleep_frames = p->sleep_frames + 1;
}

void rdKirbyWkSleep_Input(RdWork* p) {
    Rider_UpdateMash(p, stc_rdCommonParam->sleep_mash_step);
    if (p->mash.timer <= 0.0f) {
        rdKirbyWkSleepEnd_Enter(p);
    }
}

void rdKirbyWkSleep_Phys(RdWork* p) {
    rdGetOffDamage_Phys(p);
}

void rdKirbyWkSleep_Coll(RdWork* p) {
    rdGetOffDamage_Coll(p);
}

void rdKirbyWkSleep_PostColl(RdWork* p)
{
}

void rdKirbyWkSleep_Cam(RdWork* p) {
    fn_rdGetOff_UpdateCam(p);
}
