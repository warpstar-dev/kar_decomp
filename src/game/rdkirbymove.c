#include "types.h"
#include "dolphin/mtx.h"
#include "dolphin/mtxtypes.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/lbvector.h"
#include "game/grlib.h"
#include "game/efrequest.h"
#include "game/lbairride.h"

void rdKirby_AirInput(RdWork* p, f32 f) {
    f32 len;
    Rider_UpdateMoveStick(p);
    if (rdKirbyWkFly_CheckEnter(p) != 0) return;
    Rider_UpdateStickDir(p, f);
    if (Rider_IsAirJump(p) != 0) {
        rdKirby_TurnTowardStickDirFull(p);
        return;
    }
    len = PSVECMag(&p->mv.co.stick_dir);
    if (len) {
        p->mv.co.move_dir = p->mv.co.stick_dir;
    } else {
        p->mv.co.move_dir = p->forward;
    }
}

void rdKirby_TurnTowardStickDir(RdWork* p, f32 f) {
    Rider_TurnTowardStickDir(p, p->attr.kirby->turn_rate, f);
}

void rdKirby_TurnTowardStickDirFull(RdWork* p) {
    Rider_TurnTowardStickDir(p, p->attr.kirby->turn_rate, 1.0f);
}

s32 rdKirby_MoveInput(RdWork* p, f32 f) {
    Rider_UpdateMoveStick(p);
    if (rdKirbyRunBrake_CheckEnter(p) != 0) return 1;
    if (rdKirbyWait_CheckEnter(p) != 0) return 1;
    if (rdKirbySquat_CheckEnter(p) != 0) return 1;
    Rider_UpdateStickDir(p, f);
    Rider_TurnTowardStickDir(p, p->attr.kirby->turn_rate, 1.0f);
    return 0;
}

void rdKirby_TurnAirVel(RdWork* p) {
    Vec3 tgt;
    Vec3 cur;
    Vec3 up;
    Vec3 out;
    f32 mt;
    f32 mc;
    f32 inv;
    f32 ang;
    f32 lim;
    f32 s;
    f32 dx, dy, dz;
    cur = p->move_vel;
    tgt = p->mv.co.move_dir;
    up.x = up.z = 0.0f;
    up.y = 1.0f;
    mt = PSVECMag(&p->mv.co.stick_dir);
    if (mt) {
        mt = PSVECMag(&tgt);
        mc = PSVECMag(&cur);
        if (mt) {
            inv = 1.0f / mt;
            tgt.x *= inv;
            tgt.y *= inv;
            tgt.z *= inv;
        }
        if (mc) {
            inv = 1.0f / mc;
            cur.x *= inv;
            cur.y *= inv;
            cur.z *= inv;
        }
        ang = lbvector_AngleBetween(&cur, &tgt);
        if (ang >= 2.9670596f) {
            lbvector_CrossNormalize(&tgt, &up, &tgt);
            ang = lbvector_AngleBetween(&cur, &tgt);
        }
        s = mc / p->move_vel_max;
        lim = 0.017453292f * p->attr.kirby->vel_turn_rate;
        s = s * (p->attr.kirby->vel_turn_scale_top - 1.0f) + 1.0f;
        if (ang > lim) {
            lbvector_Slerp(&cur, &tgt, lim * s / ang, &out);
            out.x *= mc;
            out.y *= mc;
            out.z *= mc;
        } else {
            out = tgt;
            out.x *= mc;
            out.y *= mc;
            out.z *= mc;
        }
        dx = out.x - p->move_vel.x;
        dy = out.y - p->move_vel.y;
        dz = out.z - p->move_vel.z;
        p->move_accel.x = dx + p->move_accel.x;
        p->move_accel.y = dy + p->move_accel.y;
        p->move_accel.z = dz + p->move_accel.z;
    } else if (Rider_IsAirJump(p) != 0) {
        Rider_ApplyMoveFriction(p, p->attr.kirby->friction);
    } else {
        Rider_ClearMoveVel(p);
    }
}

void rdKirby_ApplyAirAccel(RdWork* p) {
    Vec3 v;
    Vec3 q;
    Vec3 r;
    f32 x;
    f32 m;
    f32 z;
    f32 sc;
    f32 t;
    m = PSVECMag(&p->mv.co.stick_dir);
    PSVECMag(&p->vel);
    if (m) {
        v = p->mv.co.move_dir;
        r.x = v.x ? v.x * p->attr.kirby->air_accel : 0.0f;
        z = v.z;
        if (z) {
            r.z = z * p->attr.kirby->air_accel;
        } else {
            r.z = 0.0f;
        }
        r.y = 0.0f;
        if (Rider_IsAirJump(p) != 0) {
            sc = p->attr.kirby->air_jump_speed;
        } else {
            sc = p->attr.kirby->air_speed;
        }
        q.x = v.x * sc;
        q.y = 0.0f;
        q.z = z * sc;
        if (q.x) {
            t = p->move_vel.x / q.x;
            if (t > 0.0f && t < 1.0f) {
                t = 1.0f - t;
                r.x = r.x * (t * p->attr.kirby->air_accel_falloff);
            }
        }
        if (q.z) {
            t = p->move_vel.z / q.z;
            if (t > 0.0f && t < 1.0f) {
                t = 1.0f - t;
                r.z = r.z * (t * p->attr.kirby->air_accel_falloff);
            }
        }
        t = PSVECMag(&r);
        if (t) {
            p->move_vel_max = PSVECMag(&q);
        }
        p->move_accel.x = r.x;
        p->move_accel.y = 0.0f;
        p->move_accel.z = r.z;
    }
    t = PSVECMag(&p->vel);
    if (t) {
        rdKirby_TurnAirVel(p);
    }
    if (m) {
        Rider_ClampMoveAccel(p);
    }
    Rider_AirPhys(p);
}

static inline s32 inRange(RdWork* p) {
    f32 x = p->vel.x - p->accel.x;
    f32 y = p->vel.y - p->accel.y;
    f32 z = p->vel.z - p->accel.z;
    if (x >= 0.00001f || x <= (-0.00001f) ||
        y >= 0.00001f || y <= (-0.00001f) ||
        z >= 0.00001f || z <= (-0.00001f)) {
        return 0;
    }
    return 1;
}

static inline f32 fabs_(f32 x) {
    if (x < 0.0f) return -x;
    return x;
}

void rdKirby_ApplySlopeAccel(RdWork* p) {
    Vec3 n;
    Vec3 w;
    Vec3 d;
    f32 dot;
    f32 dx;
    f32 s;
    if (inRange(p) != 0) return;
    dot = grGetGravity(&p->pos, &n);
    if (!dot) return;
    d = p->forward;
    Rider_GetGroundNormal(p, &w);
    lbvector_ProjectOntoPlane(&w, &d, &d);
    lbvector_NormalizeWithAxisFallback(&d, &d);
    dx = d.x;
    dot = dx * n.x + d.y * n.y + d.z * n.z;
    if (fabs_(dot) > 0.1f) {
        if (dot < 0.0f) {
            s = dot * p->attr.kirby->slope_accel;
        } else if (dot > 0.0f) {
            s = dot * p->attr.kirby->slope_accel;
        }
        p->accel.x = dx * s + p->accel.x;
        p->accel.y = d.y * s + p->accel.y;
        p->accel.z = d.z * s + p->accel.z;
    }
}

void rdKirby_TurnGroundVel(RdWork* p) {
    Vec3 tgt;
    Vec3 w;
    Vec3 dir;
    Vec3 cur;
    Vec3 up;
    Vec3 out;
    f32 mt;
    f32 mc;
    f32 invc;
    f32 inv;
    f32 ang;
    f32 lim;
    f32 s;
    f32 dx, dy, dz;
    cur = p->vel;
    tgt = p->mv.co.move_dir;
    up.x = up.z = 0.0f;
    up.y = 1.0f;
    mt = PSVECMag(&p->mv.co.stick_dir);
    if (mt) {
        mt = PSVECMag(&tgt);
        mc = PSVECMag(&cur);
        inv = 1.0f / mt;
        invc = 1.0f / mc;
        cur.x *= invc;
        cur.y *= invc;
        cur.z *= invc;
        tgt.x *= inv;
        tgt.y *= inv;
        tgt.z *= inv;
        Rider_GetGroundNormal(p, &w);
        lbvector_ProjectOntoPlane(&w, &tgt, &dir);
        inv = 1.0f / PSVECMag(&dir);
        dir.x *= inv;
        dir.y *= inv;
        dir.z *= inv;
        ang = lbvector_AngleBetween(&cur, &dir);
        if (ang >= 2.9670596f) {
            lbvector_CrossNormalize(&dir, &up, &dir);
            ang = lbvector_AngleBetween(&cur, &dir);
        }
        s = mc / p->ground_vel_max;
        lim = 0.017453292f * p->attr.kirby->vel_turn_rate;
        s = s * (p->attr.kirby->vel_turn_scale_top - 1.0f) + 1.0f;
        if (ang > lim) {
            lbvector_Slerp(&cur, &dir, lim * s / ang, &out);
            out.x *= mc;
            out.y *= mc;
            out.z *= mc;
        } else {
            out = dir;
            out.x *= mc;
            out.y *= mc;
            out.z *= mc;
        }
        dx = out.x - p->vel.x;
        dy = out.y - p->vel.y;
        dz = out.z - p->vel.z;
        p->accel.x = dx + p->accel.x;
        p->accel.y = dy + p->accel.y;
        p->accel.z = dz + p->accel.z;
    } else {
        Rider_ApplyFriction(p, p->attr.kirby->friction);
    }
}

void rdKirby_WalkPhys(RdWork* p) {
    Vec3 v;
    Vec3 q;
    Vec3 r;
    Vec3 w2;
    Vec3 w;
    f32 z;
    f32 t;
    f32 m;
    t = PSVECMag(&p->mv.co.stick_dir);
    if (t) {
        v = p->mv.co.move_dir;
        r.x = v.x ? v.x * p->attr.kirby->walk_accel : 0.0f;
        z = v.z;
        if (z) {
            r.z = z * p->attr.kirby->walk_accel;
        } else {
            r.z = 0.0f;
        }
        r.y = 0.0f;
        q.x = v.x * p->attr.kirby->walk_speed;
        q.y = 0.0f;
        q.z = z * p->attr.kirby->walk_speed;
        if (q.x) {
            t = p->vel.x / q.x;
            if (t > 0.0f && t < 1.0f) {
                t = 1.0f - t;
                r.x = r.x * (t * p->attr.kirby->walk_accel_falloff);
            }
        }
        if (q.z) {
            t = p->vel.z / q.z;
            if (t > 0.0f && t < 1.0f) {
                t = 1.0f - t;
                r.z = r.z * (t * p->attr.kirby->walk_accel_falloff);
            }
        }
        Rider_GetGroundNormal(p, &w);
        m = PSVECMag(&r);
        lbvector_ProjectOntoPlane(&w, &r, &w2);
        t = PSVECMag(&w2);
        if (t) {
            lbvector_NormalizeWithAxisFallback(&w2, &w2);
            r.x = w2.x * m;
            r.y = w2.y * m;
            r.z = w2.z * m;
            p->ground_vel_max = PSVECMag(&q);
        }
        p->accel = r;
    }
    t = PSVECMag(&p->vel);
    if (t) {
        rdKirby_TurnGroundVel(p);
    }
    Rider_GroundPhys(p);
}

void rdKirby_TurnSwimVel(RdWork* p) {
    Vec3 tgt;
    Vec3 w;
    Vec3 dir;
    Vec3 cur;
    Vec3 up;
    Vec3 out;
    f32 mt;
    f32 mc;
    f32 invc;
    f32 inv;
    f32 ang;
    f32 lim;
    f32 s;
    f32 dx, dy, dz;
    cur = p->vel;
    tgt = p->mv.co.move_dir;
    up.x = up.z = 0.0f;
    up.y = 1.0f;
    mt = PSVECMag(&p->mv.co.stick_dir);
    if (mt) {
        mt = PSVECMag(&tgt);
        mc = PSVECMag(&cur);
        inv = 1.0f / mt;
        invc = 1.0f / mc;
        cur.x *= invc;
        cur.y *= invc;
        cur.z *= invc;
        tgt.x *= inv;
        tgt.y *= inv;
        tgt.z *= inv;
        Rider_GetGroundNormal(p, &w);
        lbvector_ProjectOntoPlane(&w, &tgt, &dir);
        inv = 1.0f / PSVECMag(&dir);
        dir.x *= inv;
        dir.y *= inv;
        dir.z *= inv;
        ang = lbvector_AngleBetween(&cur, &dir);
        if (ang >= 2.9670596f) {
            lbvector_CrossNormalize(&dir, &up, &dir);
            ang = lbvector_AngleBetween(&cur, &dir);
        }
        s = mc / p->ground_vel_max;
        lim = 0.017453292f * p->attr.kirby->vel_turn_rate;
        s = s * (p->attr.kirby->vel_turn_scale_top - 1.0f) + 1.0f;
        if (ang > lim) {
            lbvector_Slerp(&cur, &dir, lim * s / ang, &out);
            out.x *= mc;
            out.y *= mc;
            out.z *= mc;
        } else {
            out = dir;
            out.x *= mc;
            out.y *= mc;
            out.z *= mc;
        }
        dx = out.x - p->vel.x;
        dy = out.y - p->vel.y;
        dz = out.z - p->vel.z;
        p->accel.x = dx + p->accel.x;
        p->accel.y = dy + p->accel.y;
        p->accel.z = dz + p->accel.z;
    } else {
        Rider_ApplyFriction(p, p->attr.kirby->friction);
    }
}

void rdKirby_SwimPhys(RdWork* p) {
    Vec3 v;
    Vec3 q;
    Vec3 r;
    Vec3 w2;
    Vec3 w;
    f32 z;
    f32 t;
    f32 m;
    t = PSVECMag(&p->mv.co.stick_dir);
    if (t) {
        v = p->mv.co.move_dir;
        r.x = v.x ? v.x * p->attr.kirby->swim_accel : 0.0f;
        z = v.z;
        if (z) {
            r.z = z * p->attr.kirby->swim_accel;
        } else {
            r.z = 0.0f;
        }
        r.y = 0.0f;
        q.x = v.x * p->attr.kirby->swim_speed;
        q.y = 0.0f;
        q.z = z * p->attr.kirby->swim_speed;
        if (q.x) {
            t = p->vel.x / q.x;
            if (t > 0.0f && t < 1.0f) {
                t = 1.0f - t;
                r.x = r.x * (t * p->attr.kirby->swim_accel_falloff);
            }
        }
        if (q.z) {
            t = p->vel.z / q.z;
            if (t > 0.0f && t < 1.0f) {
                t = 1.0f - t;
                r.z = r.z * (t * p->attr.kirby->swim_accel_falloff);
            }
        }
        Rider_GetGroundNormal(p, &w);
        m = PSVECMag(&r);
        lbvector_ProjectOntoPlane(&w, &r, &w2);
        t = PSVECMag(&w2);
        if (t) {
            lbvector_NormalizeWithAxisFallback(&w2, &w2);
            r.x = w2.x * m;
            r.y = w2.y * m;
            r.z = w2.z * m;
            p->ground_vel_max = PSVECMag(&q);
        }
        p->accel = r;
    }
    t = PSVECMag(&p->vel);
    if (t) {
        rdKirby_TurnSwimVel(p);
    }
    Rider_GroundPhys(p);
}

void Rider_UpdateAwayFromDismount(RdWork* p) {
    Vec3 v;
    if (p->away_from_dismount) return;
    v.x = p->pos.x - p->dismount_pos.x;
    v.y = p->pos.y - p->dismount_pos.y;
    v.z = p->pos.z - p->dismount_pos.z;
    PSVECMag(&v);
    if (v.x * v.x + v.y * v.y + v.z * v.z > p->attr.kirby->remount_dist * p->attr.kirby->remount_dist) {
        p->away_from_dismount = 1;
    }
}

void Rider_ResetJumps(RdWork* p) {
    p->land_jump_timer = p->attr.kirby->land_jump_delay;
    p->jump_queued = 0;
    p->full_jump = 1;
    p->jumps_used = 0;
    p->star_bump_id = 0;
    p->star_bump_timer = p->attr.kirby->star_bump_frames;
}

void Rider_RequestWaterRippleEffect(RdWork* p) {
    Vec3 b;
    Vec3 a;
    Vec3 c;
    Vec3 e;
    Vec3 d;
    f32 g;
    a.z = 0.0f;
    a.x = 0.0f;
    a.y = 0.8f;
    JObj_GetWorldPosition(*(void**)p->parts, &a, &b);
    Rider_GetGroundNormal(p, &c);
    lbvector_CrossNormalize(&c, &p->forward, &d);
    lbvector_CrossNormalize(&d, &c, &e);
    g = 1.0f;
    efRequest(p->gobj, EfKind_Kirbywaterripple, p->ef_group[0], 0x6d, &b, &e, &c, &g);
}
