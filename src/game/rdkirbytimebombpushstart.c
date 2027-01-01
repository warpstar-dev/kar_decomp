#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"

s32 rdKirbyTimeBombPushStart_CheckEnter(RdWork* p) {
    if (p->button & 0x100) {
        rdKirbyTimeBombPushStart_Enter(p);
        return 1;
    }
    return 0;
}

void rdKirbyTimeBombPushStart_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDKIRBY_TIMEBOMBPUSHSTART, -1, 0, 0.0f, 1.0f, 0.0f);
    p->state_on_interrupt = rdKirbyTimeBomb_OnInterrupt;
    p->state_on_damage = rdKirbyTimeBomb_OnDamage;
}

void rdKirbyTimeBombPushStart_Anim(RdWork* p) {
    if (rdKirbyTimeBomb_CheckBlast(p) != 0) {
        return;
    }
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirbyTimeBombPush_Enter(p);
    }
}

void rdKirbyTimeBombPushStart_Input(RdWork* p) {
    rdKirbyTimeBombPush_Input(p);
}

void rdKirbyTimeBombPushStart_Phys(RdWork* p) {
    rdKirbyTimeBombPush_Phys(p);
}

void rdKirbyTimeBombPushStart_Coll(RdWork* p) {
    rdKirbyTimeBombPush_Coll(p);
}

void rdKirbyTimeBombPushStart_PostColl(RdWork* p) {
    rdKirbyTimeBombPush_PostColl(p);
}

void rdKirbyTimeBombPushStart_Cam(RdWork* p) {
    rdKirbyTimeBombPush_Cam(p);
}
