#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"

void rdKirbyTimeBombRun_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDKIRBY_TIMEBOMBRUN, -1, 0, 0.0f, 1.0f, 0.0f);
    p->state_on_interrupt = rdKirbyTimeBomb_OnInterrupt;
    p->state_on_damage = rdKirbyTimeBomb_OnDamage;
}

void rdKirbyTimeBombRun_Anim(RdWork* p) {
    if (rdKirbyTimeBomb_CheckBlast(p) == 0) {
        return;
    }
}

void rdKirbyTimeBombRun_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
    if (rdKirbyTimeBombPushStart_CheckEnter(p) != 0) {
        return;
    }
}

void rdKirbyTimeBombRun_Phys(RdWork* p) {
    rdKirbyRun_Phys(p);
}

void rdKirbyTimeBombRun_Coll(RdWork* p) {
    rdKirbyRun_Coll(p);
}

void rdKirbyTimeBombRun_PostColl(RdWork* p) {
    rdRun_PostColl(p);
}

void rdKirbyTimeBombRun_Cam(RdWork* p) {
    rdKirbyRun_Cam(p);
}
