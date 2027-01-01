#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/rdstate.h"
#include "game/rdcommonstate.h"
#include "game/mpcoll.h"

void Rider_StartSleep(RdWork* p) {
    p->show_keylever = 1;
    p->sleep_frames = 0;
}

void rdSleep_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDSTATE_SLEEP, -1, 4, 0.0f, 1.0f, 0.0f);
    p->show_keylever = 1;
    p->sleep_frames = 0;
    p->state_on_interrupt = rdSleep_OnInterrupt;
    p->state_on_damage = rdSleep_OnDamage;
    p->sleeping = 1;
    p->unable_ability = 1;
}

void rdSleep_Anim(RdWork* p) {
    p->sleep_frames += 1;
}

void rdSleep_Input(RdWork* p) {
    if (Rider_IsMachineDamaged(p) == 0 || (Rider_IsMachineDamaged(p) != 0 && Rider_GetMachineDamageKind(p) != 5)) {
        p->damaged = 0;
        rdSleepEnd_Enter(p);
    }
}

void rdSleep_Phys(RdWork* p) {
    Rider_UpdateSpringDelayedInput(p);
}

void rdSleep_Coll(RdWork* p)
{
}

void rdSleep_PostColl(RdWork* p) {
    Rider_FollowMachine(p);
}

void rdSleep_Cam(RdWork* p) {
    Rider_UpdateCamFromMachine(p);
}

void rdSleep_OnDamage(RdWork* p, struct HitDamage* damage) {
}

void rdSleep_OnInterrupt(RdWork* p) {
}
