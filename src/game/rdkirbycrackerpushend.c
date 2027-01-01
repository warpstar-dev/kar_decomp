#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"
#include "game/mpcoll.h"

s32 rdKirbyCrackerPushEnd_CheckEnter(RdWork* p) {
    if (!(p->button & 0x100)) {
        rdKirbyCrackerPushEnd_Enter(p);
        return 1;
    }
    return 0;
}

void rdKirbyCrackerPushEnd_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDKIRBY_CRACKERPUSHEND, -1, 0, 0.0f, p->act.firecracker.anim_rate, 0.0f);
    Rider_CopyInputToMachine(p);
    p->trigger_cb = rdKirbyCrackerPushEnd_Trigger;
    p->state_on_interrupt = rdKirbyCracker_OnInterrupt;
    p->state_on_damage = rdKirbyCracker_OnDamage;
}

void rdKirbyCrackerPushEnd_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        p->spring_input_delay = p->attr.kirby->push_end_spring_delay;
        rdKirbyCrackerRun_Enter(p);
    }
}

void rdKirbyCrackerPushEnd_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
}

void rdKirbyCrackerPushEnd_Phys(RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdKirbyCrackerPushEnd_Coll(RdWork* p) {
    rdKirbyCrackerRun_Coll(p);
}

void rdKirbyCrackerPushEnd_PostColl(RdWork* p) {
    rdKirbyCrackerRun_PostColl(p);
}

void rdKirbyCrackerPushEnd_Trigger(RdWork* p) {
    if (p->act.firecracker.timer != p->attr.kirby->cracker_fire_frame - 1.0f) {
        p->act.firecracker.timer += 1.0f;
    }
    if (p->act.firecracker.timer >= p->attr.kirby->cracker_cycle) {
        p->act.firecracker.timer = 0.0f;
    }
    if (rdKirbyCrackerPushStart_CheckEnter(p) != 0) {
        return;
    }
}

void rdKirbyCrackerPushEnd_Cam(RdWork* p) {
    rdKirbyCrackerRun_Cam(p);
}
