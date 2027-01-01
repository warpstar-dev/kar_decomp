#include "types.h"
#include "game/sfxid.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"

void rdMetaKnightRun_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDMETAKNIGHT_RUN, -1, 0x40, 0.0f, 1.0f, 0.0f);
    p->kv.metaknight.var_flap_toggle = 0;
    p->turn_motion = 3;
    rdRun_Enter(p);
    (p->mv.co.flick_right_frames) = (p->mv.co.flick_left_frames) = 0xFE;
}

static inline f32 myabs(f32 x) {
    if (x < 0.0f) {
        x = -x;
    }
    return x;
}

void rdMetaKnightRun_Anim(RdWork* p) {
    rdRun_Anim(p);
    {
        f32 f = p->turn_blend;
        RdMetaKnightAttr* d = p->attr.metaknight;
        if (myabs(f) < d->wing_flap_turn_max) {
            f32 g = p->anim_frame;
            if ((g >= 7.0f && g < 27.0f && !p->kv.metaknight.var_flap_toggle) ||
                (g >= 27.0f && p->kv.metaknight.var_flap_toggle)) {
                Rider_PlaySFX(p, SFX_cp_wing_wing1, 1.0f);
                p->kv.metaknight.var_flap_toggle ^= 1;
            }
        }
    }
}

void rdMetaKnightRun_Input(RdWork* p) {
    rdRun_Input(p);
    if (rdMetaKnightPushStart_CheckEnter(p) != 0) return;
    Rider_UpdateQuickSpinTimers(p);
    if (rdMetaKnightQuickSpinTurn_CheckEnter(p) != 0) return;
}

void rdMetaKnightRun_Phys(RdWork* p) {
    rdRun_Phys(p);
}

void rdMetaKnightRun_Coll(struct RdWork* p) {
    rdRun_Coll(p);
}

void rdMetaKnightRun_PostColl(RdWork* p) {
    rdRun_PostColl(p);
    if (rdMetaKnightSpinTurn_CheckEnter(p) != 0) return;
    if (rdMetaKnightFly_CheckEnter(p) != 0) return;
    if (rdMetaKnightAccelF_CheckEnter(p) != 0) return;
    if (rdMetaKnightAccelN_CheckEnter(p) != 0) return;
}

void rdMetaKnightRun_Cam(struct RdWork* p) {
    rdRun_Cam(p);
}
