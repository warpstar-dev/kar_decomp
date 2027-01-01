#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"

s32 rdKirbyCrackerPushStart_CheckEnter(RdWork* p) {
    if (p->button & 0x100) {
        rdKirbyCrackerPushStart_Enter(p);
        return 1;
    }
    return 0;
}

void rdKirbyCrackerPushStart_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDKIRBY_CRACKERPUSHSTART, -1, 0, 0.0f, p->act.firecracker.anim_rate, 0.0f);
    p->trigger_cb = rdKirbyCrackerPushStart_Trigger;
    p->state_on_interrupt = rdKirbyCracker_OnInterrupt;
    p->state_on_damage = rdKirbyCracker_OnDamage;
}

void rdKirbyCrackerPushStart_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirbyCrackerPush_Enter(p);
    }
}

void rdKirbyCrackerPushStart_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
}

void rdKirbyCrackerPushStart_Phys(RdWork* p) {
    rdKirbyCrackerPush_Phys(p);
}

void rdKirbyCrackerPushStart_Coll(RdWork* p) {
    rdKirbyCrackerPush_Coll(p);
}

void rdKirbyCrackerPushStart_PostColl(RdWork* p) {
    rdKirbyCrackerPush_PostColl(p);
}

void rdKirbyCrackerPushStart_Trigger(RdWork* p) {
    if (p->act.firecracker.timer != p->attr.kirby->cracker_fire_frame - 1.0f) {
        p->act.firecracker.timer += 1.0f;
    }
    if (p->act.firecracker.timer >= p->attr.kirby->cracker_cycle) {
        p->act.firecracker.timer = 0.0f;
    }
    if (rdKirbyCrackerPushEnd_CheckEnter(p) != 0) {
        return;
    }
}

void rdKirbyCrackerPushStart_Cam(RdWork* p) {
    rdKirbyCrackerPush_Cam(p);
}
