#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "msl/math.h"
#include "msl/trig_inline.h"
#include "msl/math_ppc.h"
#include "sysdolphin/baselib/spline.h"
#include "game/rider.h"
#include "game/flagbits.h"
#include "game/rdwork.h"
#include "game/mpcoll.h"
#include "game/lbvector.h"
#include "game/lbairride.h"
#include "game/grrangespline.h"
#include "game/grlib.h"
#include "game/rdsignal.h"

s32 rdKirbyBombThrow_CheckEnter(RdWork* p) {
    if (!(p->button & 0x100)) {
        rdKirbyBombThrow_Enter(p);
        return 1;
    }
    return 0;
}

/* Kirby Bomb ability: the throw state (rdKirbyBombThrow_Enter enters it; rdKirbyBombThrow_Throw throws,
   rdKirbyBombThrow_OnInterrupt / rdKirbyBombThrow_OnDamage end it). throwSpeed is a plain static: its constants are pooled
   at its definition, ahead of rdKirbyBombThrow_Throw's; -inline auto expands it into both call sites. */

void rdKirbyBombThrow_Enter(RdWork* p) {
    Rider_ActionStateChange(p, 0x5D, -1, 0, 0.0f, 1.0f, 0.0f);
    p->trigger_cb = rdKirbyBombThrow_Throw;
    p->state_on_interrupt = rdKirbyBombThrow_OnInterrupt;
    p->state_on_damage = rdKirbyBombThrow_OnDamage;
}

void rdKirbyBombThrow_Anim(RdWork* p) {
    if (Rider_CheckAnimationEnd(p) != 0) {
        rdKirbyCopyBomb_Remove(p);
        rdKirby_EnterDefaultState(p);
    }
}

void rdKirbyBombThrow_Input(RdWork* p) {
    Rider_CopyInputToMachine(p);
}

void rdKirbyBombThrow_Phys(RdWork* p) {
    Rider_UpdateSpringNoInput(p);
}

void rdKirbyBombThrow_Coll(RdWork* p) {
    rdKirbyRun_Coll(p);
}

void rdKirbyBombThrow_PostColl(RdWork* p) {
    rdRun_PostColl(p);
}

static f32 throwSpeed(RdWork* p, f32 dist, f32 h, f32 angle) {
    f32 t = (f32)tan(angle);
    f32 d = dist * t - h;
    if (d > 0.00001f) {
        d = (p->gravity * (t * t + 1.0f)) / (2.0f * d);
        return dist * sqrtf(d);
    }
    return 0.0f;
}

static inline f32 lerp(f32 t, f32 a, f32 b) { return t * (b - a) + a; }

void rdKirbyBombThrow_Throw(RdWork* p) {
    Vec3 vel;
    Vec3 dir;
    Vec3 tgt;
    Vec3 pos;
    Vec3 diff;
    Vec3 arc;
    Vec3 a;
    Vec3 b;
    Vec3 d1;
    Vec3 c;
    Vec3 d2;
    Vec3 out;
    Vec3 tmp;
    Vec3 axis;
    s32 idx;
    f32 u;
    Vec3* res;
    s32 done;
    s32 hit;
    f32 dist;
    f32 angle;
    f32 speed;
    f32 len;
    f32 s;

    if (!rdTestClearFireSignal(p)) {
        return;
    }
    JObj_GetWorldPosition(p->parts[p->data->model->weapon_part].jobj, NULL, &pos);
    {
        RdKirbyAttr* q;
        f32 r = Rider_GetBombChargeRatio(p);
        q = p->attr.kirby;
        dist = lerp(r, q->bomb_dist_min, q->bomb_dist_max);
        angle = 0.017453292f * q->bomb_angle;
    }
    Rider_GetMachinePosDelta(p, &vel);
    speed = throwSpeed(p, dist, 0.0f, angle);
    len = speed * rdKirbyBombThrow_cos(angle);
    if (len > 0.00001f) {
        s = dist / len;
        pos.x = vel.x * s + pos.x;
        pos.y = vel.y * s + pos.y;
        pos.z = vel.z * s + pos.z;
    }
    lbvector_ProjectOntoPlane(&p->gravity_dir, &p->forward, &dir);
    len = PSVECMag(&dir);
    res = NULL;
    hit = 0;
    done = 0;
    if (len > 0.00001f) {
        s = dist / len;
        tgt.x = dir.x * s + pos.x;
        tgt.y = dir.y * s + pos.y;
        tgt.z = dir.z * s + pos.z;
        if (grHasRangeData() != 0 && grGetCurrentCourseKind() != 9 && grFindNearestRangePosition(&tgt, &idx, &u) != 0) {
            splArcLengthPoint(&arc, &grGetRangeSpline(idx)->spline, u);
            lbvector_ProjectOntoPlane(&p->gravity_dir, &tgt, &a);
            lbvector_ProjectOntoPlane(&p->gravity_dir, &arc, &b);
            d1.x = b.x - a.x;
            d1.y = b.y - a.y;
            d1.z = b.z - a.z;
            if (PSVECMag(&d1) <= p->attr.kirby->bomb_aim_dist) {
                lbvector_ProjectOntoPlane(&p->gravity_dir, &pos, &c);
                d2.x = b.x - c.x;
                d2.y = b.y - c.y;
                d2.z = b.z - c.z;
                if (lbvector_AngleBetween(&dir, &d2) <= 0.017453292f * p->attr.kirby->bomb_aim_angle) {
                    hit = 1;
                    tgt = arc;
                }
            }
        } else {
            hit = 1;
        }
        if (hit != 0) {
            f32 down = 20.0f;
            tmp.x = p->gravity_dir.x * down + tgt.x;
            tmp.y = p->gravity_dir.y * down + tgt.y;
            tmp.z = p->gravity_dir.z * down + tgt.z;
            if (grIsFaceIdInvalid(EnvColl_Raycast(&tgt, &tmp, &out)) == 0) {
                res = &tgt;
                tgt = out;
            }
        }
        diff.x = tgt.x - pos.x;
        diff.y = tgt.y - pos.y;
        diff.z = tgt.z - pos.z;
        speed = -lbvector_ProjectOntoPlane(&p->gravity_dir, &diff, &diff);
        dist = PSVECMag(&diff);
        if (dist > 0.00001f) {
            speed = throwSpeed(p, dist, speed, angle);
            lbvector_CrossNormalize(&p->gravity_dir, &diff, &axis);
            lbvector_RotateAboutAxisAndScale(&diff, &axis, angle, 1.0f);
            done = 1;
            vel.x = diff.x * speed + vel.x;
            vel.y = diff.y * speed + vel.y;
            vel.z = diff.z * speed + vel.z;
        }
    }
    if (done == 0) {
        f32 k = -5.0f;
        vel.x = p->gravity_dir.x * k;
        vel.y = p->gravity_dir.y * k;
        vel.z = p->gravity_dir.z * k;
    }
    Rider_ThrowBomb(p->ability.bomb.bomb, &vel, res);
    p->ability.bomb.bomb = 0;
}

f32 rdKirbyBombThrow_cos(f32 x)
{
    if (x) {
        x += 1.5707963267948966;
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 1.0f;
}

void rdKirbyBombThrow_Cam(RdWork* p) {
    rdKirbyRun_Cam(p);
}

void rdKirbyBombThrow_OnDamage(RdWork* p, struct HitDamage* damage) {
    rdKirbyBombThrow_OnInterrupt(p);
}

void rdKirbyBombThrow_OnInterrupt(RdWork* p) {
    Rider_DropBomb(p);
    rdKirbyCopyBomb_Remove(p);
}
