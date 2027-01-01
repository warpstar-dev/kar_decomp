#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/plclearcheckerlib.h"
#include "game/cpdata.h"

s32 rdDededeFallDeath_CheckEnter(RdWork* p) {
    if (!p->rebirth && !p->fall_death && Rider_IsMachineFallDeath(p)) {
        rdDededeFallDeath_Enter(p);
        return 1;
    }
    return 0;
}

void rdDededeFallDeath_Enter(RdWork* p) {
    cpCheerFallDeath(p->player);
    Rider_ActionStateChange(p, 0x32, -1, 0, 0.0f, 1.0f, 0.0f);
    p->fall_death = 1;
    plIncrementFallDeathNum(p->player);
}

void rdDededeFallDeath_Anim(RdWork* p) {
    if (rdDededeRebirth_CheckEnter(p) == 0) {
        return;
    }
}

void rdDededeFallDeath_Input(RdWork* p) {
    rdFallDeath_Input();
}

void rdDededeFallDeath_Phys(RdWork* p) {
    rdFallDeath_Phys(p);
}

void rdDededeFallDeath_Coll(RdWork* p) {
    rdFallDeath_Coll();
}

void rdDededeFallDeath_PostColl(RdWork* p) {
    rdFallDeath_PostColl(p);
}

void rdDededeFallDeath_Cam(RdWork* p) {
    rdFallDeath_Cam(p);
}
