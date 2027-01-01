#include "types.h"
#include "dolphin/mtx.h"
#include "game/rider.h"
#include "game/flagbits.h"
#include "game/rdwork.h"
#include "game/rdstate.h"
#include "game/lbvector.h"

s32 rdKirby_IsFastWalk(RdWork* p) {
    if (p->state == RDKIRBY_WALK && p->walk_tier >= 2) {
        return 1;
    }
    return 0;
}

s32 rdKirbyWalk_CheckEnter(RdWork* p) {
    if (Rider_GetWalkTier(p) == 2) {
        rdKirbyWalk_Enter(p, p->anim_frame);
        return 1;
    }
    return 0;
}

s32 rdKirbyDash_CheckWalk(RdWork* p) {
    f32 x = p->mv.co.move_stick_x;
    f32 y = p->mv.co.move_stick_y;
    RdKirbyAttr* d = p->attr.kirby;
    s32 r;
    if ((x < 0.0f ? -x : x) >= p->attr.kirby->stick_dead_zone ||
        (y < 0.0f ? -y : y) >= d->stick_dead_zone) {
        if (Rider_IsInWater(p) != 0) {
            rdKirbySwim_EnterAtStart(p);
        } else {
            r = Rider_GetWalkTier(p);
            p->lean = 0;
            rdKirbyWalk_Enter(p, rdKirbyWalk_ConvertFrame(p, 2, r));
        }
        return 1;
    }
    return 0;
}

s32 rdKirby_CheckWalkOrSwim(RdWork* p) {
    f32 x = p->mv.co.move_stick_x;
    f32 y = p->mv.co.move_stick_y;
    RdKirbyAttr* d = p->attr.kirby;
    if ((x < 0.0f ? -x : x) >= p->attr.kirby->stick_dead_zone ||
        (y < 0.0f ? -y : y) >= d->stick_dead_zone) {
        if (Rider_IsInWater(p) != 0) {
            rdKirbySwim_EnterAtStart(p);
        } else {
            rdKirbyWalk_EnterAtStart(p);
        }
        return 1;
    }
    return 0;
}

void rdKirbyWalk_EnterAtStart(RdWork* p) {
    p->lean = 0;
    rdKirbyWalk_Enter(p, 0.0f);
    Rider_ClearMoveDirs(p);
    p->lean = 0;
    p->lean_timer = p->attr.kirby->lean_min_frames;
}

/* The walk tiers' (Rider_GetWalkTier: slow / normal / fast) anim frames, three per tier: rdKirbyWalk_ConvertFrame finds the
 * current frame's interval in the old tier's row and maps it onto the same interval of the new tier's row. */
f32 rdKirbyWalk_FrameTable[3][3] = {{15.0f, 38.0f, 46.0f}, {11.0f, 26.0f, 30.0f}, {8.0f, 18.0f, 20.0f}};
/* the walk motion per tier + lean column (DbCommon.dat WK_Slow / WK_Middle / WK_Run / WK_RunTurnL / WK_RunTurnR) */
s32 rdKirbyWalk_MotionTable[5] = {RDKIRBYMOTION_WKSLOW, RDKIRBYMOTION_WKMIDDLE, RDKIRBYMOTION_WKRUN,
                                  RDKIRBYMOTION_WKRUNTURNL, RDKIRBYMOTION_WKRUNTURNR};
void rdKirbyWalk_Enter(RdWork* p, f32 f) {
    p->walk_tier = Rider_GetWalkTier(p);
    Rider_ActionStateChange(p, 0x72, rdKirbyWalk_MotionTable[p->walk_tier + p->lean], 0x100, f, 1.0f, 0.0f);
    Rider_SetNullCallbacks(p);
    Rider_SetLanding(p);
    Rider_SetWaterEnterCb(p, rdKirbySwim_EnterAtStart);
}

s32 Rider_GetWalkTier(RdWork* p)
{
    f32 m;
    RdKirbyAttr* d;
    f32 hi, s, lo;
    m = PSVECMag(&p->vel);
    d = p->attr.kirby;
    hi = d->walk_fast_ratio * (s = d->walk_speed);
    lo = d->walk_mid_ratio;
    if (m >= hi) {
        return 2;
    }
    if (m >= lo * s) {
        return 1;
    }
    return 0;
}

void rdKirbyDash_UpdateLeanTimer(RdWork* p) {
    if (p->lean != 0) {
        if (p->lean_timer != 0) {
            p->lean_timer = p->lean_timer - 1;
        }
    }
}

void rdKirbyWalk_Anim(RdWork* p) {
    f32 r;
    f32 m = PSVECMag(&p->vel);
    if (p->lean) {
        r = m / p->attr.kirby->walk_fast_anim_speed;
    } else {
        switch (p->walk_tier) {
        case 0:
            r = m / p->attr.kirby->walk_slow_anim_speed;
            break;
        case 1:
            r = m / p->attr.kirby->walk_mid_anim_speed;
            break;
        case 2:
            r = m / p->attr.kirby->walk_fast_anim_speed;
            break;
        }
    }
    Rider_SetAnimRate(p, r);
    if (p->lean) {
        if (p->lean_timer != 0) {
            p->lean_timer--;
        }
    }
}

f32 rdKirbyWalk_ConvertFrame(RdWork* p, s32 a, s32 b)
{
    f32 hb;
    s32 i;
    f32 base;
    f32 ha;
    f32 lo;
    f32 v;
    for (i = 0; i < 3; i++) {
        if (p->anim_frame <= rdKirbyWalk_FrameTable[p->walk_tier][i]) {
            break;
        }
    }
    base = 0.0f;
    v = p->anim_frame;
    hb = rdKirbyWalk_FrameTable[b][i];
    ha = rdKirbyWalk_FrameTable[a][i];
    if (i > 0) {
        base = rdKirbyWalk_FrameTable[b][i - 1];
        base = base;
        hb -= base;
        lo = rdKirbyWalk_FrameTable[a][i - 1];
        v -= lo;
        ha -= lo;
    }
    base += v * hb / ha;
    return base;
}

static inline s32 turnKind(RdWork* p)
{
    Vec3 vel;
    Vec3 dir;
    Vec3 flat;
    Vec3 up;
    f32 m;
    f32 s;
    f32 angle;

    vel = p->mv.co.move_dir;
    dir = p->mv.co.last_stick_dir;
    up.x = up.z = 0.0f;
    up.y = 1.0f;
    lbvector_ProjectOntoPlane(&up, &vel, &flat);
    m = PSVECMag(&flat);
    if (m) {
        s = 1.0f / m;
        flat.x *= s;
        flat.y *= s;
        flat.z *= s;
        angle = lbvector_AngleBetween(&dir, &flat);
        if (angle > 0.017453292f * p->attr.kirby->lean_angle) {
            if (angle >= 0.017453292f * p->attr.kirby->turn_back_angle) {
                return 3;
            }
            lbvector_CrossNormalize(&flat, &dir, &up);
            if (up.y > 0.0f) {
                return 1;
            }
            return 2;
        }
    }
    return 0;
}

static inline s32 updateTurn(RdWork* p)
{
    s32 k;

    if (p->walk_tier == 2) {
        k = turnKind(p);
        if (k == 3) {
            rdKirbyRunTurn_Enter(p);
            return 0;
        }
        if (p->lean == 0) {
            if (k != 0) {
                p->lean = k;
                p->lean_timer = p->attr.kirby->lean_min_frames;
                return 1;
            }
        } else if (k == 0 && p->lean_timer == 0) {
            p->lean = 0;
            return 1;
        }
        return 0;
    }
    p->lean = 0;
    return 0;
}

void rdKirbyWalk_UpdateTierAndLean(RdWork* p)
{
    s32 old;
    s32 t;

    old = p->walk_tier;
    t = Rider_GetWalkTier(p);
    if (t != old) {
        p->lean = 0;
        rdKirbyWalk_Enter(p, rdKirbyWalk_ConvertFrame(p, old, t));
        return;
    }
    if (updateTurn(p)) {
        rdKirbyWalk_Enter(p, rdKirbyWalk_ConvertFrame(p, old, t));
    }
}

void rdKirbyWalk_Input(RdWork* p) {
    RdKirbyAttr* q = p->attr.kirby;
    if (rdKirby_MoveInput(p, q->stick_dead_zone) != 0) return;
    if (rdKirbyDash_CheckEnter(p) != 0) return;
    rdKirbyWalk_UpdateTierAndLean(p);
}

void rdKirbyWalk_Phys(RdWork* p) {
    f32 m;
    rdKirby_WalkPhys(p);
    m = PSVECMag(&p->mv.co.stick_dir);
    if (m) {
        rdKirby_ApplySlopeAccel(p);
    }
}

void rdKirbyWalk_Coll(RdWork* p) {
    Rider_GroundColl(p, rdKirbyFall_Start);
}

void rdKirbyWalk_PostColl(RdWork* p) {
    Rider_UpdateAwayFromDismount(p);
}

void rdKirbyWalk_Cam(RdWork* p) {
    fn_rdGetOff_UpdateCam(p);
}
