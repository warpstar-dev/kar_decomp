#include "types.h"
#include "game/rider.h"
#include "game/flagbits.h"
#include "game/rdwork.h"
#include "game/rdstate.h"

s32 rdKirbySquat_CheckEnter(RdWork* p) {
    if (p->trigger & 0x100) {
        rdKirbySquat_Enter(p);
        return 1;
    }
    return 0;
}

void rdKirbySquat_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDKIRBY_SQUAT, -1, 0, 0.0f, 1.0f, 0.0f);
    Rider_SetNullCallbacks(p);
    Rider_SetLanding(p);
    p->full_jump = 1;
    p->accel.x = p->accel.y = p->accel.z = 0.0f;
}

void rdKirbySquat_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirbyJump_Enter(p);
    }
}

void rdKirbySquat_Input(RdWork* p) {
    if (!(p->button & 0x100)) {
        p->full_jump = 0;
    }
}

void rdKirbySquat_Phys(RdWork* p) {
    Rider_GroundPhys(p);
}

void rdKirbySquat_Coll(RdWork* p) {
    Rider_GroundColl(p, rdKirbyFall_Start);
}

void rdKirbySquat_PostColl(RdWork* p) {
    Rider_UpdateAwayFromDismount(p);
}

void rdKirbySquat_Cam(RdWork* p) {
    fn_rdGetOff_UpdateCam(p);
}
