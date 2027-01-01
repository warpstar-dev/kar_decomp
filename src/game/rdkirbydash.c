#include "types.h"
#include "dolphin/mtx.h"
#include "dolphin/mtxtypes.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/rdstate.h"
#include "game/sfxid.h"
#include "game/lbvector.h"

s32 rdKirby_IsDash(RdWork* p) {
    return p->state == RDKIRBY_DASH;
}

s32 rdKirbyDash_CheckEnter(RdWork* p) {
    RdKirbyAttr* q = p->attr.kirby;
    if ((p->nml_stickX >= q->dash_stick && (p->stick_frames_right) < q->dash_flick_frames) ||
        (p->nml_stickX <= -q->dash_stick && (p->stick_frames_left) < q->dash_flick_frames) ||
        (p->nml_stickY >= q->dash_stick && (p->stick_frames_up) < q->dash_flick_frames) ||
        (p->nml_stickY <= -q->dash_stick && (p->stick_frames_down) < q->dash_flick_frames)) {
        if (Rider_IsInWater(p) != 0) {
            rdKirbySwimDash_Start(p);
        } else {
            rdKirbyDash_EnterAtStart(p);
        }
        return 1;
    }
    return 0;
}

void rdKirbyDash_EnterAtStart(RdWork* p) {
    rdKirbyDash_Enter(p, 0.0f);
    Rider_ClearMoveDirs(p);
    p->lean = 0;
    p->lean_timer = p->attr.kirby->lean_min_frames;
    p->dash_timer = p->attr.kirby->dash_min_frames;
}

s32 rdKirbyDash_MotionTable[] = { 495, 496, 497, 0 };
void rdKirbyDash_Enter(RdWork* p, f32 f) {
    p->walk_tier = 0;
    Rider_ActionStateChange(p, 0x78, rdKirbyDash_MotionTable[p->walk_tier + p->lean], 0x100, f, p->attr.kirby->dash_anim_rate, 0.0f);
    Rider_PlaySFX(p, SFX_kirby_dash, 1.0f);
    Rider_SetNullCallbacks(p);
    Rider_SetLanding(p);
    Rider_SetWaterEnterCb(p, rdKirbySwimDash_Start);
}

void rdKirbyDash_Anim(RdWork* p) {
    rdKirbyDash_UpdateLeanTimer(p);
}

static inline s32 classify(RdWork* p) {
    Vec3 a;
    Vec3 b;
    Vec3 c;
    Vec3 up;
    f32 m;
    f32 s;
    f32 d;
    a = p->mv.co.move_dir;
    b = p->mv.co.last_stick_dir;
    up.z = 0.0f;
    up.x = 0.0f;
    up.y = 1.0f;
    lbvector_ProjectOntoPlane(&up, &a, &c);
    m = PSVECMag(&c);
    if (m) {
        s = 1.0f / m;
        c.x *= s;
        c.y *= s;
        c.z *= s;
        d = lbvector_AngleBetween(&b, &c);
        if (d > 0.017453292f * p->attr.kirby->lean_angle) {
            if (d >= 0.017453292f * p->attr.kirby->turn_back_angle) {
                return 3;
            }
            lbvector_CrossNormalize(&c, &b, &up);
            if (up.y > 0.0f) {
                return 1;
            }
            return 2;
        }
    }
    return 0;
}

static inline s32 update(RdWork* p, s32 lean) {
    if (lean == 3) {
        rdKirbyRunTurn_Enter(p);
        return 0;
    }
    if (!p->lean) {
        if (lean != 0) {
            p->lean = lean;
            p->lean_timer = p->attr.kirby->lean_min_frames;
            return 1;
        }
    } else if (lean == 0 && p->lean_timer == 0) {
        p->lean = 0;
        return 1;
    }
    return 0;
}

static inline void tail(RdWork* p) {
    s32 old = p->walk_tier;
    if (update(p, classify(p))) {
        rdKirbyDash_Enter(p, rdKirbyWalk_ConvertFrame(p, old, 0));
    }
}

void rdKirbyDash_Input(RdWork* p) {
    f32 lim;
    f32 v;
    lim = p->attr.kirby->dash_stick;
    if (rdKirby_MoveInput(p, lim) != 0) return;
    if (p->dash_timer != 0) {
        p->dash_timer--;
    }
    if (p->dash_timer == 0 && rdKirbyWalk_CheckEnter(p) != 0) return;
    v = p->mv.co.move_stick_x;
    if (v < 0.0f) v = -v;
    if (v < lim) {
        v = p->mv.co.move_stick_y;
        if (v < 0.0f) v = -v;
        if (v < lim && rdKirbyDash_CheckWalk(p) != 0) return;
    }
    tail(p);
}

void rdKirbyDash_Phys(RdWork* p) {
    f32 m;
    rdKirby_WalkPhys(p);
    m = PSVECMag(&p->mv.co.stick_dir);
    if (m) {
        rdKirby_ApplySlopeAccel(p);
    }
}

void rdKirbyDash_Coll(RdWork* p) {
    Rider_GroundColl(p, rdKirbyFall_Start);
}

void rdKirbyDash_PostColl(RdWork* p) {
    Rider_UpdateAwayFromDismount(p);
}

void rdKirbyDash_Cam(RdWork* p) {
    fn_rdGetOff_UpdateCam(p);
}
