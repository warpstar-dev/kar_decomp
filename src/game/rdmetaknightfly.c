#include "types.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/sfxid.h"
#include "game/rdstate.h"

s32 rdMetaKnightFly_CheckEnter(RdWork* p) {
    if (Rider_GetMachineGroundOrAir(p) == 1) {
        rdMetaKnightFly_Enter(p);
        return 1;
    }
    return 0;
}

void rdMetaKnightFly_Enter(RdWork* p) {
    Rider_ActionStateChange(p, RDMETAKNIGHT_FLY, -1, 0x40, 0.0f, 1.0f, 0.0f);
    p->kv.metaknight.var_flap_toggle = 0;
    p->turn_motion = 4;
    rdFly_Enter(p);
}

static inline f32 myabs(f32 x) {
    if (x < 0.0f) {
        x = -x;
    }
    return x;
}

void rdMetaKnightFly_Anim(RdWork* p) {
    rdFly_Anim(p);
    if (rdMetaKnightPitchUp_CheckEnter(p) != 0) return;
    if (rdMetaKnightPitchDown_CheckEnter(p) != 0) return;
    {
        f32 f = p->turn_blend;
        RdMetaKnightAttr* d = p->attr.metaknight;
        if (myabs(f) < d->wing_flap_turn_max) {
            f32 g = p->anim_frame;
            if ((g >= 7.0f && g < 27.0f && !p->kv.metaknight.var_flap_toggle) ||
                (g >= 27.0f && p->kv.metaknight.var_flap_toggle)) {
                Rider_PlaySFX(p, SFX_metawing_wing1, 1.0f);
                p->kv.metaknight.var_flap_toggle ^= 1;
            }
        }
    }
}

void rdMetaKnightFly_Input(RdWork* p) {
    rdFly_Input(p);
    if (rdMetaKnightPushStart_CheckEnter(p) != 0) return;
}

void rdMetaKnightFly_Phys(RdWork* p) {
    rdFly_Phys(p);
}

void rdMetaKnightFly_Coll(struct RdWork* p) {
    rdFly_Coll();
}

void rdMetaKnightFly_PostColl(RdWork* p) {
    rdFly_PostColl(p);
    if (rdMetaKnightRebound_CheckEnter(p) == 0 && rdMetaKnightLanding_CheckEnter(p) == 0 && rdMetaKnightDrop_CheckEnter(p) == 0 && Rider_GetMachineGroundOrAir(p) == 0) {
        rdMetaKnightRun_Enter(p);
    }
}

void rdMetaKnightFly_Cam(struct RdWork* p) {
    rdFly_Cam(p);
}
