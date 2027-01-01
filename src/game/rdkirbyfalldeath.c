#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/plclearcheckerlib.h"
#include "game/cpdata.h"

s32 rdKirbyFallDeath_CheckEnter(RdWork* p) {
    if (!p->rebirth && !p->fall_death && Rider_IsMachineFallDeath(p)) {
        rdKirbyFallDeath_Enter(p);
        return 1;
    }
    return 0;
}

void rdKirbyFallDeath_Enter(RdWork* p) {
    Rider_RunInterruptCallbacks(p);
    cpCheerFallDeath(p->player);
    Rider_ActionStateChange(p, 0x6C, -1, 0, 0.0f, 1.0f, 0.0f);
    p->fall_death = 1;
    plIncrementFallDeathNum(p->player);
}

void rdKirbyFallDeath_Anim(RdWork* p) {
    if (rdKirbyRebirth_CheckEnter(p) == 0) {
        return;
    }
}

void rdKirbyFallDeath_Input(RdWork* p) {
    rdFallDeath_Input();
}

void rdKirbyFallDeath_Phys(RdWork* p) {
    rdFallDeath_Phys(p);
}

void rdKirbyFallDeath_Coll(RdWork* p) {
    rdFallDeath_Coll();
}

void rdKirbyFallDeath_PostColl(RdWork* p) {
    rdFallDeath_PostColl(p);
}

void rdKirbyFallDeath_Cam(RdWork* p) {
    rdFallDeath_Cam(p);
}
