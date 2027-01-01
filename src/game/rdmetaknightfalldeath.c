#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/plclearcheckerlib.h"
#include "game/cpdata.h"

s32 rdMetaKnightFallDeath_CheckEnter(RdWork* p) {
    if (!p->rebirth && !p->fall_death && Rider_IsMachineFallDeath(p)) {
        rdMetaKnightFallDeath_Enter(p);
        return 1;
    }
    return 0;
}

void rdMetaKnightFallDeath_Enter(RdWork* p) {
    cpCheerFallDeath(p->player);
    Rider_ActionStateChange(p, 0x33, -1, 0, 0.0f, 1.0f, 0.0f);
    p->fall_death = 1;
    plIncrementFallDeathNum(p->player);
}

void rdMetaKnightFallDeath_Anim(struct RdWork* p) {
    if (rdMetaKnightRebirth_CheckEnter(p) == 0) {
        return;
    }
}

void rdMetaKnightFallDeath_Input(struct RdWork* p) {
    rdFallDeath_Input();
}

void rdMetaKnightFallDeath_Phys(RdWork* p) {
    rdFallDeath_Phys(p);
}

void rdMetaKnightFallDeath_Coll(struct RdWork* p) {
    rdFallDeath_Coll();
}

void rdMetaKnightFallDeath_PostColl(struct RdWork* p) {
    rdFallDeath_PostColl(p);
}

void rdMetaKnightFallDeath_Cam(struct RdWork* p) {
    rdFallDeath_Cam(p);
}
