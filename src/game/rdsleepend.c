#include "types.h"
#include "game/rdcommonstate.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/rdstate.h"
#include "game/cpdata.h"
#include "game/rdsignal.h"

void Rider_EndSleep(RdWork* p) {
    if ((f32)p->sleep_frames <= 120.0f) {
        cpCheerSleepEnd(p->player);
    }
    p->sleep_frames = 0;
}

void rdSleepEnd_Enter(RdWork* p) {
    Rider_ResetScriptSignals(p);
    Rider_ActionStateChange(p, RDSTATE_SLEEPEND, -1, 4, 0.0f, 1.0f, 0.0f);
    p->state_on_interrupt = rdSleep_OnInterrupt;
    p->state_on_damage = rdSleep_OnDamage;
    p->unable_ability = 1;
    p->sleeping = 1;
}

void rdSleepEnd_Anim(RdWork* p) {
    if (rdTestClearFrameSignal(p) != 0) {
        Rider_EndMachineSleep(p);
    }
    if (Rider_CheckAnimationEnd(p) != 0) {
        Rider_EndSleep(p);
        Rider_RunAbilityOnRecover(p);
        Rider_EnterDefaultState(p);
    }
}

void rdSleepEnd_Input(RdWork* p)
{
}

void rdSleepEnd_Phys(RdWork* p) {
    rdSleep_Phys(p);
}

void rdSleepEnd_Coll(RdWork* p) {
    rdSleep_Coll(p);
}

void rdSleepEnd_PostColl(RdWork* p) {
    rdSleep_PostColl(p);
}

void rdSleepEnd_Cam(RdWork* p) {
    rdSleep_Cam(p);
}
