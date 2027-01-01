#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"

s32 rdDededeRebirth_CheckEnter(RdWork* o) {
    if (Rider_IsMachineRebirth(o)) {
        rdRebirth_Enter(o);
        return 1;
    }
    return 0;
}

void rdDededeRebirth_Enter(RdWork* p) {
    Rider_ActionStateChange(p, 0x33, -1, 0, 0.0f, 1.0f, 0.0f);
}

void rdDededeRebirth_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdDedede_EnterDefaultState(p);
    } else {
        rdRebirth_Anim(p);
    }
}

void rdDededeRebirth_Input(RdWork* p) {
    rdRebirth_Input();
}

void rdDededeRebirth_Phys(RdWork* p) {
    rdRebirth_Phys(p);
}

void rdDededeRebirth_Coll(RdWork* p) {
    rdRebirth_Coll();
}

void rdDededeRebirth_PostColl(RdWork* p) {
    rdRebirth_PostColl(p);
}

void rdDededeRebirth_Cam(RdWork* p) {
    rdRebirth_Cam(p);
}
