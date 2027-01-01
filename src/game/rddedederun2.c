#include "types.h"
#include "sysdolphin/baselib/random.h"
#include "game/rider.h"
#include "game/rdwork.h"

s32 rdDededeRun2_CheckEnter(RdWork* p) {
    if (HSD_Randi(p->attr.dedede->wave_chance) != 0) {
        return 0;
    }
    if (!(p->button & 0x100) && !p->nml_stickX && !p->nml_stickY) {
        rdDededeRun2_Enter(p);
        return 1;
    }
    return 0;
}

void rdDededeRun2_Enter(RdWork* p) {
    Rider_ActionStateChange(p, 0x22, -1, 0x0, 0.0f, 1.0f, 0.0f);
}

void rdDededeRun2_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        if (rdDededeRun_CheckEnter(p) != 0) {
            return;
        }
    }
}

void rdDededeRun2_Input(RdWork* p) {
    rdDededeRun_Input(p);
    if (p->nml_stickX || p->nml_stickY) {
        rdDededeRun_Enter(p);
    }
}

void rdDededeRun2_Phys(RdWork* p) {
    rdDededeRun_Phys(p);
}

void rdDededeRun2_Coll(RdWork* p) {
    rdDededeRun_Coll(p);
}

void rdDededeRun2_PostColl(RdWork* p) {
    rdDededeRun_PostColl(p);
}

void rdDededeRun2_Cam(RdWork* p) {
    rdDededeRun_Cam(p);
}
