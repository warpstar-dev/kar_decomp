#include "types.h"
#include "sysdolphin/baselib/random.h"
#include "game/rider.h"
#include "game/rdwork.h"

s32 rdKirbyRun2_CheckEnter(RdWork* p) {
    if (HSD_Randi(p->attr.kirby->wave_chance) != 0) {
        return 0;
    }
    if (!p->copy_motions && !p->wing && !(p->button & 0x100) &&
        !p->nml_stickX && !p->nml_stickY) {
        rdKirbyRun2_Enter(p);
        return 1;
    }
    return 0;
}

void rdKirbyRun2_Enter(RdWork* p) {
    Rider_ActionStateChange(p, 0x22, -1, 0, 0.0f, 1.0f, 0.0f);
}

void rdKirbyRun2_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        if (rdKirbyRun_CheckEnter(p) != 0) {
            return;
        }
    }
}

void rdKirbyRun2_Input(RdWork* p) {
    rdKirbyRun_Input(p);
    if (p->nml_stickX || p->nml_stickY) {
        rdKirbyRun_Enter(p);
    }
}

void rdKirbyRun2_Phys(RdWork* p) {
    rdKirbyRun_Phys(p);
}

void rdKirbyRun2_Coll(RdWork* p) {
    rdKirbyRun_Coll(p);
}

void rdKirbyRun2_PostColl(RdWork* p) {
    rdKirbyRun_PostColl(p);
}

void rdKirbyRun2_Cam(RdWork* p) {
    rdKirbyRun_Cam(p);
}
