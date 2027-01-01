#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/efrequest.h"
#include "game/rddata.h"
#include "game/rdstate.h"

void rdKirbyCpSleep_Enter(RdWork* p) {
    s32 v = (s32)p->parts[0].jobj;
    Rider_ActionStateChange(p, RDKIRBY_CPSLEEP, -1, 4, 0.0f, 1.0f, 0.0f);
    p->sleeping = 1;
    Rider_StartSleep(p);
    Rider_StartMash(p, 0, 1, stc_rdCommonParam->sleep_mash_time);
    Rider_EnterMachineActionSleep(p);
    efRequest(p->gobj, EfKind_Copysleep, p->ef_group[1], 0xC8, v);
    efRequest(p->gobj, EfKind_CopysleepHana, p->ef_group[1], 0xC8, v);
}

void rdKirbyCpSleep_Anim(RdWork* p) {
    p->mash.timer = p->mash.timer - stc_rdCommonParam->sleep_mash_decay;
    p->sleep_frames = p->sleep_frames + 1;
}

void rdKirbyCpSleep_Input(RdWork* p) {
    Rider_UpdateMash(p, stc_rdCommonParam->sleep_mash_step);
    if (p->mash.timer <= 0.0f) {
        rdKirbyCpSleepEnd_Enter(p);
    }
}

void rdKirbyCpSleep_Phys(RdWork* p) {
    rdSleep_Phys(p);
}

void rdKirbyCpSleep_Coll(RdWork* p) {
    rdSleep_Coll(p);
}

void rdKirbyCpSleep_PostColl(RdWork* p) {
    rdSleep_PostColl(p);
}

void rdKirbyCpSleep_Cam(RdWork* p) {
    rdSleep_Cam(p);
}
