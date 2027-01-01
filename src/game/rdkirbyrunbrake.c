#include "types.h"
#include "dolphin/mtx.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rddata.h"
#include "game/rdstate.h"

static inline f32 absf(f32 x) { return x < 0.0f ? -x : x; }
s32 rdKirbyRunBrake_CheckEnter(RdWork* p) {
    f32 a = p->nml_stickX;
    f32 b = p->nml_stickY;
    f32 c = p->last_nml_stickX;
    f32 d = p->last_nml_stickY;
    if (rdKirby_IsFastWalk(p) != 0 || rdKirby_IsDash(p) != 0) {
        if (absf(a) < stc_rdCommonParam->dzx &&
            absf(b) < stc_rdCommonParam->dzy &&
            absf(c) < stc_rdCommonParam->dzx &&
            absf(d) < stc_rdCommonParam->dzy) {
            if (Rider_IsInWater(p) != 0) {
                rdKirbySwim_EnterAtStart(p);
            } else {
                rdKirbyRunBrake_Enter(p);
            }
            return 1;
        }
    }
    return 0;
}

void rdKirbyRunBrake_Enter(RdWork* p) {
    p->cmd_vars[0] = 0;
    Rider_ActionStateChange(p, RDKIRBY_RUNBRAKE, -1, 0, 0.0f, 1.0f, 0.0f);
    Rider_SetNullCallbacks(p);
    Rider_SetLanding(p);
}

void rdKirbyRunBrake_Anim(RdWork* p) {
    if (p->anim_frame > 17.0f) {
        p->cmd_vars[0] = 1;
    }
    if (Rider_CheckAnimationEnd(p) != 0) {
        if (PSVECMag(&p->vel) < p->attr.kirby->brake_stop_speed) {
            rdKirbyWait_Enter(p);
        }
    }
}

void rdKirbyRunBrake_Input(RdWork* p) {
    RdKirbyAttr* q;
    if (rdKirbySquat_CheckEnter(p) != 0) return;
    if (p->cmd_vars[0] != 0) return;
    Rider_UpdateMoveStick(p);
    q = p->attr.kirby;
    Rider_UpdateStickDir(p, q->stick_dead_zone);
    if (rdKirbyRunTurn_CheckEnter(p) != 0) return;
}

void rdKirbyRunBrake_Phys(RdWork* p) {
    RdKirbyAttr* q = p->attr.kirby;
    Rider_ApplyFriction(p, q->brake_friction);
    Rider_GroundPhys(p);
}

void rdKirbyRunBrake_Coll(RdWork* p) {
    Rider_GroundColl(p, rdKirbyFall_Start);
}

void rdKirbyRunBrake_PostColl(RdWork* p) {
    Rider_UpdateAwayFromDismount(p);
}

void rdKirbyRunBrake_Cam(RdWork* p) {
    fn_rdGetOff_UpdateCam(p);
}
