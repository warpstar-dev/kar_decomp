#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"
#include "game/lbaudio.h"
#include "game/rdsignal.h"
#include "game/mpcoll.h"

void rdKirbyCrackerGet_Enter(RdWork* p) {
    p->act.firecracker.anim_rate = 30.0f / p->attr.kirby->cracker_cycle;
    Rider_ResetScriptSignals(p);
    Rider_ActionStateChange(p, RDKIRBY_CRACKERGET, -1, 0, 0.0f, 1.0f, 0.0f);
    p->state_on_interrupt = rdKirbyCracker_OnInterrupt;
    p->state_on_damage = rdKirbyCracker_OnDamage;
    p->act.firecracker.shots_left = p->attr.kirby->cracker_shots;
    p->act.firecracker.timer = 0.0f;
    p->act.firecracker.track = lbaudio_AllocRiderSingleTrack();
}

void rdKirbyCrackerGet_Anim(RdWork* p) {
    if (rdTestClearFireSignal(p)) {
        rdKirbyCracker_CreateModel(p);
    }
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirbyCrackerRun_Enter(p);
    }
}

void rdKirbyCrackerGet_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
}

void rdKirbyCrackerGet_Phys(RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdKirbyCrackerGet_Coll(RdWork* p) {
    rdRun_Coll(p);
}

void rdKirbyCrackerGet_PostColl(RdWork* p) {
    rdRun_PostColl(p);
}

void rdKirbyCrackerGet_Cam(RdWork* p) {
    rdRun_Cam(p);
}
