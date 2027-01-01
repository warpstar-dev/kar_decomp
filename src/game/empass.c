#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/os/OSError.h"
#include "dolphin/mtx.h"
#include "msl/string.h"
#include "msl/trig_inline.h"
#include "sysdolphin/baselib/spline.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/random.h"
#include "game/emwork.h"
#include "game/flagbits.h"
#include "game/grlib.h"
#include "game/empass.h"
#include "game/enemy.h"
#include "game/lbvector.h"
#include "game/grrangespline.h"
#include "game/vecinline.h"

void EnemyPath_SetEaseSide(EmWork* p, s32 ease_side)
{
    p->ease_side = ease_side;
}

void EnemyPath_FindNearestSpline(EmWork* p) {
    Vec3 save;
    s32 idx;
    f32 u;

    save = p->pos;
    if (grFindNearestRangePosition(&p->pos, &idx, &u) == 0) {
        p->pos = save;
        p->off_course = 1;
        return;
    }
    p->pass.spline_idx = idx;
    p->pass.spline_param = u;
    if (p->pass.dir == 1) {
        p->pass.spline = grGetLeftRangeSpline(idx);
        p->pass.opp_spline = grGetRightRangeSpline(idx);
        return;
    }
    p->pass.spline = grGetRightRangeSpline(idx);
    p->pass.opp_spline = grGetLeftRangeSpline(idx);
}

/* empass.c: collect the splines that follow the current one (grGetConnectedRanges) into pass->next_idx / next_side and
 * drop the closed / blocked ones; with grIsCourseOneWay set also those on the enemy's own side, else those of the
 * current spline's group. Returns the number left (EnemyPath_PickNextSpline stores it in pass->next_num). */
s32 EnemyPath_CollectNextSplines(EmWork* anim)
{
    EmPass* pass = &anim->pass;
    s32 count;
    s32 i;
    s32 n;
    s32 side;
    s32 group;
    s32 idx[10];
    s32 sides[10];

    side = (pass->dir == 1) ? 1 : 0;
    count = grGetConnectedRanges(pass->spline_idx, side, pass->next_idx, pass->next_side);
    if (count > 1) {
        memcpy(idx, pass->next_idx, sizeof(idx));
        memcpy(sides, pass->next_side, sizeof(sides));
        if (grIsCourseOneWay() != 0) {
            i = 0;
            n = 0;
            while (i < count) {
                if (fn_800CF66C(idx[i]) == FALSE && fn_800CF600(idx[i]) == FALSE && side != sides[i]) {
                    pass->next_idx[n] = idx[i];
                    pass->next_side[n] = sides[i];
                    n++;
                }
                i++;
            }
            count = n;
        } else {
            group = grGetRangeGroup(pass->spline_idx);
            i = 0;
            n = 0;
            while (i < count) {
                if (fn_800CF66C(idx[i]) == FALSE && fn_800CF600(idx[i]) == FALSE) {
                    if (group != -1) {
                        s32 g = grGetRangeGroup(idx[i]);
                        if (g != group) {
                            pass->next_idx[n] = idx[i];
                            pass->next_side[n] = sides[i];
                            n++;
                        }
                    } else {
                        pass->next_idx[n] = idx[i];
                        pass->next_side[n] = sides[i];
                        n++;
                    }
                    count = n;
                }
                i++;
            }
        }
    }
    return count;
}

f32 EnemyPath_DistToParam(EmWork* p, f32 f) {
    HSD_Spline* q = p->pass.spline;
    f32 r = 0.0f;
    if (q != NULL && r != q->totalLength) {
        f32 s = 1.0f / q->totalLength;
        r = s * f;
    }
    return r;
}

typedef Vec3 Vec3g;

s32 EnemyPath_PickNextSpline(EmWork* anim)
{
    EmPass* camera = &anim->pass;
    s32 chosen = 0;

    camera->prev_spline_idx = camera->spline_idx;
    camera->next_num = EnemyPath_CollectNextSplines(anim);

    if (camera->next_num == 0) {
        camera->new_dir = (camera->dir == 1) ? -1 : 1;
    } else {
        if (camera->next_num > 1) {
            chosen = HSD_Randi(camera->next_num);
        }

        camera->spline_idx = camera->next_idx[chosen];
        camera->picked = camera->next_side[chosen];
        if (camera->picked == 0) {
            camera->new_dir = 1;
        } else {
            camera->new_dir = -1;
        }
    }

    if (camera->new_dir == 1) {
        camera->spline_param = 0.0f;
        camera->spline = grGetLeftRangeSpline(camera->spline_idx);
        camera->opp_spline = grGetRightRangeSpline(camera->spline_idx);
    } else {
        camera->spline_param = 1.0f;
        camera->spline = grGetRightRangeSpline(camera->spline_idx);
        camera->opp_spline = grGetLeftRangeSpline(camera->spline_idx);
    }

    if (camera->dir != camera->new_dir) {
        camera->dir = camera->new_dir;
        EnemyPath_Attach(anim, FALSE);
    } else {
        camera->dir = camera->new_dir;
    }

    {
        HSD_Spline* spline = anim->pass.spline;
        f32 value = anim->attr.speed;
        f32 scaled = 0.0f;

        if (spline != NULL) {
            f32 length = spline->totalLength;
            if (scaled != length) {
                f32 inv = 1.0f / length;
                scaled = inv * value;
            }
        }

        anim->movement_speed = anim->idle_wander_speed * scaled;
    }
    camera->spline_param += anim->movement_speed * (f32) camera->dir;
    return camera->next_num;
}

void EnemyPath_Attach(EmWork* p, s32 a1) {
    Vec3 a;
    Vec3 b;
    Vec3 c;
    Vec3 d;
    Vec3 n;
    Vec3 t;
    Vec3 e;
    Vec3 u;
    f32 nx;
    f32 ny;
    f32 nz;
    f32 s;
    f32 ang;
    f32 dot;

    if (p->pass.spline != NULL) {
        splArcLengthPoint(&a, p->pass.spline, p->pass.spline_param);
        splArcLengthPoint(&b, p->pass.opp_spline, p->pass.spline_param);
        s = (f32)p->pass.dir * EnemyPath_DistToParam(p, 1.0f) + p->pass.spline_param;
        if (s > 1.0f || s < 0.0f) {
            EnemyPath_PickNextSpline(p);
            s = p->pass.spline_param;
        }
        splArcLengthPoint(&c, p->pass.spline, s);
        splArcLengthPoint(&d, p->pass.opp_spline, s);
        p->pass.spline_pt = a;
        p->pass.opp_spline_pt = b;
        p->pass.travel_dir.x = c.x - a.x;
        p->pass.travel_dir.y = c.y - a.y;
        p->pass.travel_dir.z = c.z - a.z;
        if (Enemy_VecIsZero(&p->pass.travel_dir)) {
            p->pass.travel_dir = p->dir;
        }
        lbvector_NormalizeWithAxisFallback(&p->pass.travel_dir, &p->pass.travel_dir);
        n.x = c.x - d.x;
        n.y = c.y - d.y;
        n.z = c.z - d.z;
        if (Enemy_VecIsZero(&n)) {
            lbvector_CrossNormalize(&p->up, &p->pass.travel_dir, &n);
        }
        lbvector_NormalizeWithAxisFallback(&n, &n);
        nx = -n.x;
        ny = -n.y;
        nz = -n.z;
        EnemyPath_CalcUp(p, &p->pass.travel_dir, &n, &p->pass.up);
        p->pass.side_dir = n;
        if (a1) {
            splArcLengthPoint(&e, &grGetRangeSpline(p->pass.spline_idx)->spline, p->pass.spline_param);
            t.x = p->pass.opp_spline_pt.x - p->pass.spline_pt.x;
            t.y = p->pass.opp_spline_pt.y - p->pass.spline_pt.y;
            t.z = p->pass.opp_spline_pt.z - p->pass.spline_pt.z;
            lbvector_CrossNormalize(&p->pass.up, &p->pass.travel_dir, &n);
            if (t.x * p->pass.travel_dir.x + t.y * p->pass.travel_dir.y + t.z * p->pass.travel_dir.z < 0.0f) {
                t.x = p->pass.spline_pt.x - p->pass.opp_spline_pt.x;
                t.y = p->pass.spline_pt.y - p->pass.opp_spline_pt.y;
                t.z = p->pass.spline_pt.z - p->pass.opp_spline_pt.z;
                u.x = p->pos.x - e.x;
                u.y = p->pos.y - e.y;
                u.z = p->pos.z - e.z;
                ang = lbvector_AngleBetween(&t, &u);
                dot = u.x * n.x + u.y * n.y + u.z * n.z;
                if (dot < 0.0f) {
                    ang = 3.14159274f - ang;
                }
                {
                    f32 m = dot * emSin(ang);
                    HSD_Spline* q = p->pass.spline;
                    f32 r = 0.0f;
                    if (q != NULL && r != q->totalLength) {
                        f32 s2 = 1.0f / q->totalLength;
                        r = s2 * -m;
                    }
                    p->pass.spline_param += r;
                }
            } else {
                u.x = p->pos.x - e.x;
                u.y = p->pos.y - e.y;
                u.z = p->pos.z - e.z;
                ang = lbvector_AngleBetween(&t, &u);
                dot = u.x * n.x + u.y * n.y + u.z * n.z;
                if (dot > 0.0f) {
                    ang = 3.14159274f - ang;
                }
                {
                    f32 m = dot * emSin(ang);
                    p->pass.spline_param += EnemyPath_DistToParam(p, m);
                }
            }
            if (p->pass.spline_param < 9.99999975e-05f) {
                p->pass.spline_param = 9.99999975e-05f;
            } else if (p->pass.spline_param > 0.999899983f) {
                p->pass.spline_param = 0.999899983f;
            }
        }
        t.x = p->pos.x - a.x;
        t.y = p->pos.y - a.y;
        t.z = p->pos.z - a.z;
        p->pass.local_pos.x = t.x * nx + t.y * ny + t.z * nz;
        p->pass.local_pos.y = t.x * p->pass.up.x + t.y * p->pass.up.y + t.z * p->pass.up.z;
        t.x = c.x - d.x;
        t.y = c.y - d.y;
        t.z = c.z - d.z;
        dot = t.x * nx + t.y * ny + t.z * nz;
        if (dot < 0.0f) {
            dot = -dot;
        }
        p->pass.width = dot;
        {
            f32 zero = 0.0f;
            f32 den = p->pass.width;
            f32 num = p->pass.local_pos.x;
            if (den != zero) {
            s = num / den;
            p->pass.side = s;
            p->pass.side_target = s;
        } else {
            p->pass.side = 1.0f;
            p->pass.side_target = 1.0f;
        }
        }
        if (p->pass.side > 1.0f) {
            p->pass.side_target = 0.999899983f;
            p->pass.side = 0.999899983f;
        } else if (p->pass.side < 0.0f) {
            p->pass.side_target = 9.99999975e-05f;
            p->pass.side = 9.99999975e-05f;
        }
        lbvector_Lerp(&p->pass.spline_pt, &p->pass.opp_spline_pt, &p->pass.var_side_pt, p->pass.side);
        p->pass.var_vel_turn = 0.0f;
        p->pass.gravity = p->attr.gravity;
    }
    p->move_target = p->pos;
}

f32 emSin(f32 x)
{
    if (x) {
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 0.0f;
}

void EnemyPath_ChooseDir(EmWork* p) {
    Vec3 b;
    Vec3 a;
    f32 f;

    if (EnemyGObj_GetGimmickMode(p->gobj) != 0) {
        if (grIsCourseOneWay() != 0) {
            f = 0.0f;
        } else {
            lbvector_CrossNormalize(&p->up, &p->pass.travel_dir, &a);
            lbvector_CrossNormalize(&a, &p->up, &b);
            f = 57.2957802f * lbvector_AngleBetween(&p->dir, &b);
        }
        if (f < 90.0f) {
            p->pass.dir = 1;
            EnemyPath_FollowUpdate(p, 0);
        } else {
            p->pass.dir = -1;
            EnemyPath_FollowUpdate(p, 1);
        }
        if (p->pass.dir == 1) {
            p->pass.spline = grGetLeftRangeSpline(p->pass.spline_idx);
            p->pass.opp_spline = grGetRightRangeSpline(p->pass.spline_idx);
        } else {
            p->pass.spline = grGetRightRangeSpline(p->pass.spline_idx);
            p->pass.opp_spline = grGetLeftRangeSpline(p->pass.spline_idx);
        }
        EnemyPath_Attach(p, 0);
    }
}

void EnemyPath_StartMove(EmWork* p) {
    f32 s;

    if (p->ground_face == -1) {
        p->ground_face = Enemy_ProbeBelow(p, &p->ground_pos, 10.0f);
    }
    if (grIsFaceIdInvalid(p->ground_face) == 0) {
        Enemy_GetGroundNormal(p, &p->ground_normal);
    }
    p->move_target = p->pos;
    p->pass.path_pos = p->pos;
    EnemyPath_FollowUpdate(p, 0);
    Enemy_ClearAccelAndVelocity(p);
    p->speed_rand = p->attr.speed_rand * HSD_Randf();
    p->movement_speed = EnemyPath_DistToParam(p, p->speed_rand + p->attr.speed);
    p->speed_max = EnemyPath_DistToParam(p, p->speed_rand + p->attr.speed_max);
    p->speed_min = EnemyPath_DistToParam(p, p->speed_rand + p->attr.speed);
    p->speed_accel = EnemyPath_DistToParam(p, p->attr.speed_accel);
    s = p->movement_speed;
    p->vel.x = p->pass.travel_dir.x * s;
    p->vel.y = p->pass.travel_dir.y * s;
    p->vel.z = p->pass.travel_dir.z * s;
    if (p->ground_or_air == 1) {
        Enemy_UpdateGravity(p);
        s = p->attr.gravity;
        p->accel.x = p->gravity_dir.x * s;
        p->accel.y = p->gravity_dir.y * s;
        p->accel.z = p->gravity_dir.z * s;
    }
    p->ease_side = 1;
    p->ease_ground_offset = 1;
    p->coll_response = 1;
    p->pass.var_moving = 1;
}

s32 fn_Enemy_IsSpawnDone(EmWork* p) { return 1; }

#define ABS(x) (((x) < 0.0f) ? -(x) : (x))

void EnemyPath_UpdateSpeed(EmWork* anim)
{
    f32 max_a;
    f32 max_b;

    max_a = ABS(anim->speed_max = EnemyPath_DistToParam(anim, anim->attr.speed_max));
    max_b = ABS(anim->speed_min = EnemyPath_DistToParam(anim, anim->attr.speed));
    anim->speed_accel = EnemyPath_DistToParam(anim, anim->attr.speed_accel);
    anim->movement_speed += anim->speed_accel;

    if (anim->movement_speed > 0.0f) {
        if (anim->movement_speed > max_a) {
            anim->movement_speed = max_a;
        } else if (anim->movement_speed < max_b) {
            anim->movement_speed = max_b;
        }
    } else if (anim->movement_speed < 0.0f) {
        if (anim->movement_speed < -max_a) {
            anim->movement_speed = -max_a;
        } else if (anim->movement_speed > -max_b) {
            anim->movement_speed = -max_b;
        }
    }
}

extern Vec3 var_emZeroVec;

static inline f32 getScale(EmWork* p)
{
    HSD_Spline* q;
    f32 c;
    f32 s;
    f32 w;
    q = p->pass.spline;
    w = p->attr.speed;
    s = 0.0f;
    if (q != NULL && s != (c = q->totalLength)) {
        s = 1.0f / c * w;
    }
    return s;
}

static inline f32 __ir38(f32 v) { return v; }
s32 EnemyPath_GroundMove(EmWork* p)
{
    Vec3 out;
    Vec3 t;
    Vec3 v94;
    Vec3 v88;
    Vec3 v7C;
    Vec3 v70;
    Vec3 v64;
    Vec3 up;
    Vec3 v4C;
    Vec3 v40;
    Vec3 v34;
    Vec3 a2;
    Vec3 a;
    Vec3 save;
    f32 ff;
    s32 id;
    s32 r;
    s32 rot;
    s32 b;
    s32 sw;
    f32 d;
    f32 k;
    f32 lim;
    f32 dd;
    f32 ang;
    f32 x;
    f32 c;

    r = 1;
    rot = 0;
    if (0.0f != p->movement_speed) {
        b = 0;
        if (PSVECMag(&p->pass.follow_ground)) {
            b = 1;
            r = fn_EnemyPath_MoveToReturnPoint(p);
            if (r == 0) {
                EnemyPath_FindNearestSpline(p);
                a2 = p->pass.local_pos;
                EnemyPath_Advance(p, &a2, &out, p->movement_speed);
                up = p->ground_normal;
                if (grIsFaceIdInvalid(p->ground_face) != 0 ||
                    (0.0f == up.x && 0.0f == up.y &&
                     0.0f == up.z)) {
                    up = p->pass.up;
                }
                lbvector_CrossNormalize(&up, &p->pass.travel_dir, &v88);
                lbvector_CrossNormalize(&v88, &up, &v64);
            } else {
                return 1;
            }
        } else {
            Enemy_UpdateWanderSpeed(p, p->attr.wander_speed_min, p->attr.wander_speed_max, p->attr.wander_frames);
            if (1.0f == (k = p->idle_wander_speed)) {
                EnemyPath_UpdateSpeed(p);
            } else {
                p->movement_speed = k * getScale(p);
                if (p->movement_speed < 9.99999975e-05f) {
                    p->movement_speed = 9.99999975e-05f;
                }
            }
            t = p->pass.local_pos;
            t.y = 0.0f;
            a = t;
            EnemyPath_Advance(p, &a, &out, p->movement_speed);
            p->pass.path_pos = out;
            up = p->ground_normal;
            if (grIsFaceIdInvalid(p->ground_face) != 0 ||
                (0.0f == up.x && 0.0f == up.y &&
                 0.0f == up.z)) {
                up = p->pass.up;
            }
            lbvector_CrossNormalize(&up, &p->pass.travel_dir, &v88);
            lbvector_CrossNormalize(&v88, &up, &v64);
            {
                f32 u1;
                f32 ox;
                f32 oy;
                f32 oz;
                f32 u3;
                f32 u2;
                f32 dx;
                f32 dy;
                f32 dz;
                dx = __ir38((ox = out.x) - (p->pos.x - p->root_offset.x));
                dy = __ir38((oy = out.y) - (p->pos.y - p->root_offset.y));
                dz = (oz = out.z) - (p->pos.z - p->root_offset.z);
                d = dx * (u1 = p->pass.up.x) + dy * p->pass.up.y + dz * p->pass.up.z;
                if (d < 0.0f) {
                    d = -d;
                }
                v40.x = 5.0f * u1 + ox;
                v40.y = 5.0f * (u2 = p->pass.up.y) + oy;
                v40.z = 5.0f * (u3 = p->pass.up.z) + oz;
                if (p->prev_cone_state == 2) {
                    v34.x = ox - p->pass.up.x * (50.0f + d);
                    v34.y = oy - u2 * (50.0f + d);
                    v34.z = oz - u3 * (50.0f + d);
                } else {
                    v34.x = ox - p->pass.up.x * (10.0f + d);
                    v34.y = oy - u2 * (10.0f + d);
                    v34.z = oz - u3 * (10.0f + d);
                }
            }
            p->ground_face = Enemy_RaycastGround(&v40, &v34, &p->ground_pos);
            p->ground_probed = 1;
            if (grIsFaceIdInvalid(p->ground_face) == 0) {
                Enemy_GetGroundNormal(p, &p->ground_normal);
                lbvector_CrossNormalize(&p->ground_normal, &p->pass.travel_dir, &v88);
                lbvector_CrossNormalize(&v88, &p->ground_normal, &v4C);
                k = p->ground_offset;
                out.x = p->ground_normal.x * k + p->ground_pos.x;
                out.y = p->ground_normal.y * k + p->ground_pos.y;
                out.z = p->ground_normal.z * k + p->ground_pos.z;
                out.x += p->root_offset.x;
                out.y += p->root_offset.y;
                out.z += p->root_offset.z;
                { Vec3 e; e.x = out.x - p->pass.path_pos.x; e.y = out.y - p->pass.path_pos.y; e.z = out.z - p->pass.path_pos.z; p->pass.local_pos.y = e.x * p->pass.up.x + e.y * p->pass.up.y + e.z * p->pass.up.z; }
                lim = vlInner(&v4C, &up);
                { Vec3 e; e.x = out.x - p->pos.x; e.y = out.y - p->pos.y; e.z = out.z - p->pos.z; dd = e.x * up.x + e.y * up.y + e.z * up.z; }
                ang = 57.2957802f * lbvector_AngleBetween(&up, &p->ground_normal);
                if (dd < -2.0f ||
                    (lim < -0.200000003f &&
                     ang > 20.0f)) {
                    r = 0;
                }
            } else {
                r = 0;
            }
        }
        if (r != 0) {
            if (b == 0) {
                p->move_target = out;
                v70.x = p->move_target.x - p->pos.x;
                v70.y = p->move_target.y - p->pos.y;
                v70.z = p->move_target.z - p->pos.z;
                p->vel = v70;
            }
        } else {
            f32 sc;
            f32 sc0;
            f32 w = p->movement_speed;
            HSD_Spline* q = p->pass.spline;
            sc0 = 0.0f;
            if (q != NULL) {
                sc0 = w * q->totalLength;
            }
            sc = sc0;
            if (sc0 < 0.100000001f) {
                sc = 0.100000001f;
            }
            p->move_target.x = v64.x * sc + p->pos.x;
            p->move_target.y = v64.y * sc + p->pos.y;
            p->move_target.z = v64.z * sc + p->pos.z;
            p->pass.fall_frames = 0;
            p->vel.x = p->move_target.x - p->pos.x;
            p->vel.y = p->move_target.y - p->pos.y;
            p->vel.z = p->move_target.z - p->pos.z;
            if (0.0f != p->pass.var_vel_turn) {
                lbvector_RotateAboutAxis(&p->vel, &v88, 0.0174532924f * -p->pass.var_vel_turn);
            }
            if (0.0f == p->vel.x && 0.0f == p->vel.y &&
                0.0f == p->vel.z) {
                p->vel_dir = var_emZeroVec;
            } else {
                lbvector_NormalizeWithAxisFallback(&p->vel, &p->vel_dir);
            }
            Enemy_UpdateGravity(p);
            k = p->pass.gravity;
            p->accel.x = p->gravity_dir.x * k;
            p->accel.y = p->gravity_dir.y * k;
            p->accel.z = p->gravity_dir.z * k;
            p->move_target.x = p->vel.x * v64.x + p->vel.y * v64.y + p->vel.z * v64.z;
            lbvector_NormalizeWithAxisFallback(&p->accel, &p->spawn_gravity_dir);
            rot = 1;
        }
        if (b != 0) {
            sw = 0;
        } else {
            sw = (s32)(f32)p->attr.var_orient_mode;
        }
        switch (sw) {
        case 1:
            EnemyPath_FollowUpdate(p, 0);
            break;
        case 3:
            Enemy_UpdateGravity(p);
            up.x = -p->gravity_dir.x;
            up.y = -p->gravity_dir.y;
            up.z = -p->gravity_dir.z;
        case 2:
            lbvector_NormalizeWithAxisFallback(&v64, &v94);
            lbvector_Slerp(&p->dir, &v94, 0.200000003f, &v94);
            lbvector_Slerp(&p->up, &up, 0.200000003f, &v7C);
            lbvector_CrossNormalize(&v7C, &v94, &v88);
            lbvector_CrossNormalize(&v88, &up, &v94);
            Enemy_SetOrientation(p, &v94, &v7C);
            break;
        }
        if (p->pitch_follow && b == 0 && rot == 0) {
            lim = 0.0174532924f * p->attr.pitch_max;
            c = __ir38(0.0174532924f * p->attr.pitch_ref);
            if (lim) {
                x = EnemyPath_GetHistPitch(p, 8);
                if (c) {
                    x *= lim / c;
                }
                if (x > lim) {
                    x = lim;
                }
                if (x < -lim) {
                    x = -lim;
                }
                v7C = p->pass.up;
                v94 = p->pass.travel_dir;
                lbvector_RotateAboutAxis(&v7C, &v94, x);
                if (lbvector_AngleBetween(&p->up, &v7C)) {
                    x = p->attr.pitch_rate;
                    if (x > 1.0f) {
                        x = 1.0f;
                    }
                    lbvector_Slerp(&p->pass.pitch_up, &v7C, x, &v7C);
                    p->pass.pitch_up = v7C;
                    Enemy_SetOrientation(p, &v94, &v7C);
                }
            }
            Enemy_RecordPassHistory(p);
        }
    }
    return r;
}

s32 EnemyPath_AirMove(EmWork* p) {
    f32 k974;
    Vec3 out;
    Vec3 t3;
    Vec3 d;
    Vec3 f;
    Vec3 up;
    Vec3 n;
    Vec3 a;
    f32 s;
    f32 ang;
    f64 t;
    HSD_Spline* o;

    if (grIsFaceIdInvalid(p->tilt_face) == 0) {
        return 1;
    }
    lbvector_NormalizeWithAxisFallback(&p->up, &p->up);
    lbvector_NormalizeWithAxisFallback(&p->dir, &p->dir);
    Enemy_UpdateWanderSpeed(p, p->attr.wander_speed_min, p->attr.wander_speed_max, p->attr.wander_frames);
    if (1.0f == (k974 = p->idle_wander_speed)) {
        EnemyPath_UpdateSpeed(p);
    } else {
        p->movement_speed = k974 * getScale(p);
        if (p->movement_speed < 9.99999975e-05f) {
            p->movement_speed = 9.99999975e-05f;
        }
    }
    if (Enemy_VecIsZero(&p->vel)) {
        lbvector_NormalizeWithAxisFallback(&p->dir, &n);
    } else {
        lbvector_NormalizeWithAxisFallback(&p->vel, &n);
    }
    {
        f32 m = p->movement_speed;
        o = p->pass.spline;
        s = 0.0f;
        if (o != NULL) {
            s = m * o->totalLength;
        }
    }
    p->vel.x = n.x * s;
    p->vel.y = n.y * s;
    p->vel.z = n.z * s;
    t3 = p->pass.local_pos;
    t3.y = 0.0f;
    a = t3;
    EnemyPath_Advance(p, &a, &out, p->movement_speed);
    p->pass.path_pos = out;
    up = p->pass.up;
    lbvector_NormalizeWithAxisFallback(&p->pass.travel_dir, &f);
    lbvector_CrossNormalize(&up, &f, &n);
    lbvector_CrossNormalize(&n, &up, &f);
    if (PSVECMag(&p->vel) < 9.99999975e-06f) {
        /* the constant as a local keeps the original "x * K" operand order */
        { f32 scale = 1000.0f;
        d.x = p->vel.x * scale;
        d.y = p->vel.y * scale;
        d.z = p->vel.z * scale;
        }
        if (PSVECMag(&d) < 9.99999975e-06f) {
            d = p->dir;
        }
    } else {
        d = p->vel;
    }
    if (PSVECMag(&d) < 9.99999975e-06f) {
        ang = 0.0f;
    } else {
        ang = lbvector_AngleBetween(&d, &up);
        if (ang < 9.99999975e-06f) {
            goto zero;
        }
        t = 3.141592653589793 - ang;
        if (t < 0.0) {
            t = -t;
        }
        if (t < 9.999999747378752e-06) {
zero:
            ang = 0.0f;
        }
    }
    if (0.0f != ang && 3.141592653589793 != ang) {
        lbvector_NormalizeWithAxisFallback(&d, &d);
        lbvector_CrossNormalize(&up, &d, &n);
        lbvector_CrossNormalize(&n, &up, &d);
        if (f.x * n.x + f.y * n.y + f.z * n.z < 0.0f) {
            ang = -lbvector_AngleBetween(&d, &f);
        } else {
            ang = lbvector_AngleBetween(&d, &f);
        }
        lbvector_RotateAboutAxis(&p->vel, &p->up, ang);
        lbvector_NormalizeWithAxisFallback(&p->vel, &p->vel_dir);
    }
    Enemy_ClampFallSpeed(p, &p->accel, p->attr.max_fall_speed);
    switch ((s32)(f32)p->attr.var_orient_mode) {
    case 1:
        if (grIsFaceIdInvalid(p->ground_face) == 0) {
            EnemyPath_FollowUpdate(p, 0);
        }
        break;
    case 3:
        Enemy_UpdateGravity(p);
        p->up.x = -p->gravity_dir.x;
        p->up.y = -p->gravity_dir.y;
        p->up.z = -p->gravity_dir.z;
        Enemy_SetOrientation(p, &p->dir, &p->up);
        break;
    case 2:
        if (p->ground_or_air == 0) {
            if (Enemy_VecIsZero(&p->vel)) {
                if (Enemy_VecIsZero(&p->pass.travel_dir) == 0) {
                    p->dir = p->pass.travel_dir;
                } else {
                    lbvector_CrossNormalize(&p->up, &p->dir, &n);
                    lbvector_CrossNormalize(&n, &p->up, &p->dir);
                }
            } else {
                p->dir = p->vel;
            }
            if (Enemy_VecIsZero(&p->dir)) {
                OSReport("vec error\n");
                __assert("empass.c", 0x5A7, "0");
            }
            lbvector_NormalizeWithAxisFallback(&p->dir, &p->dir);
            lbvector_CrossNormalize(&p->pass.up, &p->dir, &n);
            lbvector_CrossNormalize(&p->dir, &n, &p->up);
            Enemy_SetOrientation(p, &p->dir, &p->up);
        }
        break;
    }
    if (p->pitch_follow) {
        Enemy_RecordPassHistory(p);
    }
    return 1;
}

static inline f32 dotSub(Vec3* a, Vec3* b, Vec3* n)
{
    f32 dx = a->x - b->x;
    f32 dy = a->y - b->y;
    f32 dz = a->z - b->z;
    return dx * n->x + dy * n->y + dz * n->z;
}

static inline f32 absDotSub(Vec3* a, Vec3* b, Vec3* n)
{
    f32 dx = a->x - b->x;
    f32 dy = a->y - b->y;
    f32 dz = a->z - b->z;
    f32 d = dx * n->x + dy * n->y + dz * n->z;
    if (d < 0.0f) {
        d = -d;
    }
    return d;
}

s32 EnemyPath_CheckLand(EmWork* p)
{
    Vec3 v98;
    Vec3 v8C;
    Vec3 v80;
    Vec3 v74;
    Vec3 v68;
    s32 id;
    f32 t;
    f32 k;
    f32 d;
    f32 m;
    s32 kind;
    f32 dist;
    s32 r;
    f32 lim;
    f32 ax;
    f32 ay;
    f32 s;
    f32 az;

    r = 0;
    if (p->pass.fall_frames < 2) {
        p->ground_face = -1;
        p->pass.fall_frames = p->pass.fall_frames + 1;
        return 0;
    }
    { f32 scale = -1.0f;
    v80.x = p->spawn_gravity_dir.x * scale;
    v80.y = p->spawn_gravity_dir.y * scale;
    v80.z = p->spawn_gravity_dir.z * scale;
    }
    if (0.0f == PSVECMag(&v80)) {
        { f32 scale = -1.0f;
        v80.x = p->gravity_dir.x * scale;
        v80.y = p->gravity_dir.y * scale;
        v80.z = p->gravity_dir.z * scale;
        }
    }
    lbvector_NormalizeWithAxisFallback(&v80, &v80);
    lbvector_CrossNormalize(&v80, &p->pass.travel_dir, &v74);
    lbvector_CrossNormalize(&v74, &v80, &v68);
    d = p->vel.x * (ax = v80.x) + p->vel.y * (ay = v80.y) + p->vel.z * (az = v80.z);
    if (d < 0.0f) {
        d = -d;
    }
    m = p->ground_offset;
    lim = d + m;
    k = 2.0f;
    s = k * lim;
    if (0.0f == s) {
        s = k * m;
    }
    v8C.x = p->pos.x - p->root_offset.x;
    v8C.y = p->pos.y - p->root_offset.y;
    v8C.z = p->pos.z - p->root_offset.z;
    v98.x = v8C.x - ax * s;
    v98.y = v8C.y - ay * s;
    v98.z = v8C.z - az * s;
    kind = p->state;
    if ((kind == 0xC && p->rail_phase == 1) ||
        (kind == 0xB && p->superjump_phase == 1)) {
        p->ground_face = Enemy_RaycastGround(&v8C, &v98, &p->ground_pos);
    } else {
        Vec3 v5C;
        Vec3 v50;
        Vec3 v44 = { 0.0f, 0.0f, 0.0f };
        Vec3 v38;
        Vec3 v2C;
        Vec3 v20;

        v38 = v80;
        lbvector_RotateAboutAxis(&v38, &v74, -0.785398185f);
        v50.x = v8C.x - v38.x * s;
        v50.y = v8C.y - v38.y * s;
        v50.z = v8C.z - v38.z * s;
        id = Enemy_RaycastWall(&v8C, &v50, &v5C);
        if (grIsFaceIdInvalid(id) == 0) {
            grGetFaceNormal(id, &v44);
            { f32 scale = 0.200000003f;
            p->pos.x = v44.x * scale + v5C.x;
            p->pos.y = v44.y * scale + v5C.y;
            p->pos.z = v44.z * scale + v5C.z;
            }
            p->pos.x = v38.x * s + p->pos.x;
            p->pos.y = v38.y * s + p->pos.y;
            p->pos.z = v38.z * s + p->pos.z;
            p->pos.x += p->root_offset.x;
            p->pos.y += p->root_offset.y;
            p->pos.z += p->root_offset.z;
            lbvector_CrossNormalize(&v44, &p->gravity_dir, &v20);
            lbvector_CrossNormalize(&v20, &v44, &v2C);
            v8C.x = p->pos.x - p->root_offset.x;
            v8C.y = p->pos.y - p->root_offset.y;
            v8C.z = p->pos.z - p->root_offset.z;
            v98.x = v2C.x * s + v8C.x;
            v98.y = v2C.y * s + v8C.y;
            v98.z = v2C.z * s + v8C.z;
        }
        p->tilt_face = id;
        p->ground_face = Enemy_RaycastGround(&v8C, &v98, &p->ground_pos);
        if (grIsFaceIdInvalid(p->ground_face) == 1) {
            t = PSVECMag(&v44);
            if (t && lbvector_AngleBetween(&v74, &v44) < 0.69813168f) {
                p->ground_face = id;
                p->ground_pos = v5C;
            }
        }
    }
    p->ground_probed = 1;
    if (grIsFaceIdInvalid(p->ground_face) == 0) {
        Vec3 v14;
        Vec3 v8;
        dist = absDotSub(&v8C, &p->ground_pos, &v80);
        Enemy_GetGroundNormal(p, &p->ground_normal);
        lbvector_CrossNormalize(&p->ground_normal, &v68, &v14);
        lbvector_CrossNormalize(&v14, &p->ground_normal, &v8);
        if (dist < lim) {
            p->move_target = p->pos;
            p->ground_offset = dotSub(&v8C, &p->ground_pos, &p->ground_normal);
            EnemyPath_AttachOnLand(p);
            p->movement_speed = p->idle_wander_speed * getScale(p);
            r = 1;
            p->pass.fall_frames = 0;
            p->tilt_face = -1;
        } else if (p->vel.x * p->accel.x + p->vel.y * p->accel.y + p->vel.z * p->accel.z >
                   9.99999975e-05f) {
            lbvector_Slerp(&p->vel, &v8, 0.300000012f, &p->vel);
        }
    }
    return r;
}

static inline s32 isZero(f32 m)
{
    if (m < 9.99999975e-06f && m > -9.99999975e-06f) {
        return 1;
    }
    return 0;
}

s32 EnemyPath_CheckLandBounce(EmWork* p)
{
    Vec3 vA4;
    Vec3 v98;
    Vec3 v8C;
    Vec3 v80;
    Vec3 v74;
    s32 id;
    s32 r;
    s32 kind;
    f32 s;
    f32 m;
    f32 k;
    f32 sc;
    f32 lim;

    r = 0;
    if (p->pass.fall_frames < 2) {
        p->pass.fall_frames = p->pass.fall_frames + 1;
        return 0;
    }
    { f32 scale = -1.0f;
    vA4.x = p->spawn_gravity_dir.x * scale;
    vA4.y = p->spawn_gravity_dir.y * scale;
    vA4.z = p->spawn_gravity_dir.z * scale;
    }
    if (0.0f == PSVECMag(&vA4)) {
        { f32 scale = -1.0f;
        vA4.x = p->gravity_dir.x * scale;
        vA4.y = p->gravity_dir.y * scale;
        vA4.z = p->gravity_dir.z * scale;
        }
    }
    lbvector_NormalizeWithAxisFallback(&vA4, &vA4);
    lbvector_CrossNormalize(&vA4, &p->pass.travel_dir, &v98);
    lbvector_CrossNormalize(&v98, &vA4, &v8C);
    s = p->attr.sphere_radius;
    v80.x = vA4.x * s + p->pos.x;
    v80.y = vA4.y * s + p->pos.y;
    v80.z = vA4.z * s + p->pos.z;
    v74 = p->pos;
    kind = p->state;
    if ((kind == 0xC && p->rail_phase == 1) ||
        (kind == 0xB && p->superjump_phase == 1)) {
        p->ground_face = Enemy_RaycastGround(&v80, &v74, &p->ground_pos);
    } else {
        Vec3 v68;
        Vec3 v5C;
        Vec3 v50 = { 0.0f, 0.0f, 0.0f };
        Vec3 v44;
        Vec3 v38;
        Vec3 v2C;

        v44 = vA4;
        lbvector_RotateAboutAxis(&v44, &v98, -0.785398185f);
        s = p->attr.sphere_radius;
        v5C.x = v44.x * s + p->pos.x;
        v5C.y = v44.y * s + p->pos.y;
        v5C.z = v44.z * s + p->pos.z;
        id = Enemy_RaycastWall(&v5C, &v74, &v68);
        if (grIsFaceIdInvalid(id) == 0) {
            grGetFaceNormal(id, &v50);
            { f32 scale = 0.200000003f;
            p->pos.x = v50.x * scale + v68.x;
            p->pos.y = v50.y * scale + v68.y;
            p->pos.z = v50.z * scale + v68.z;
            }
            lbvector_CrossNormalize(&v50, &p->gravity_dir, &v2C);
            lbvector_CrossNormalize(&v2C, &v50, &v38);
            {
            f32 x, ns, y, z;
            s = p->attr.sphere_radius; x = v38.x; y = v38.y; z = v38.z;
            v74.x = x * s + p->pos.x;
            v74.y = y * s + p->pos.y;
            v74.z = z * s + p->pos.z;
            ns = -s;
            v80.x = x * ns + p->pos.x;
            v80.y = y * ns + p->pos.y;
            v80.z = z * ns + p->pos.z;
            }
        }
        p->tilt_face = id;
        p->ground_face = Enemy_RaycastGround(&v80, &v74, &p->ground_pos);
        if (grIsFaceIdInvalid(p->ground_face) == 1 && PSVECMag(&v50) &&
            lbvector_AngleBetween(&v98, &v50) < 0.69813168f) {
            p->ground_face = id;
            p->ground_pos = v68;
        }
    }
    p->ground_probed = 1;
    if (grIsFaceIdInvalid(p->ground_face) == 0) {
        Vec3 v20;
        Vec3 v14;
        Vec3 v8;
        Enemy_GetGroundNormal(p, &p->ground_normal);
        id = 0;
        { f32 scale = 0.100000001f;
        p->pos.x = p->ground_normal.x * scale + p->ground_pos.x;
        p->pos.y = p->ground_normal.y * scale + p->ground_pos.y;
        p->pos.z = p->ground_normal.z * scale + p->ground_pos.z;
        }
        m = PSVECMag(&p->vel);
        if (isZero(m) == 0) {
            PSVECReflect(&p->vel, &p->ground_normal, &v8);
            k = m * grGetCollisionFaceReflectFactor(p->ground_face);
            v8.x *= k;
            v8.y *= k;
            v8.z *= k;
            lbvector_ProjectOntoPlane(&p->ground_normal, &v8, &v14);
            v8.x = v8.x - v14.x;
            v8.y = v8.y - v14.y;
            v8.z = v8.z - v14.z;
            m = PSVECMag(&v8);
            if (m < 0.5f) {
                id = 0;
                p->vel = v14;
            } else {
                f32 w = p->movement_speed;
                HSD_Spline* q = p->pass.spline;
                sc = 0.0f;
                if (q != NULL) {
                    sc = w * q->totalLength;
                }
                k = (m - 0.5f) / m;
                v8.x *= k;
                v8.y *= k;
                v8.z *= k;
                p->vel.x = v8.x + v14.x;
                p->vel.y = v8.y + v14.y;
                p->vel.z = v8.z + v14.z;
                lbvector_NormalizeWithAxisFallback(&p->vel, &v20);
                k = 1.5f * sc;
                v20.x *= k;
                v20.y *= k;
                v20.z *= k;
                lim = PSVECMag(&v20);
                if (PSVECMag(&p->vel) > lim) {
                    p->vel = v20;
                }
                Enemy_UpdateGravity(p);
                id = 1;
                k = p->pass.gravity;
                p->accel.x = p->gravity_dir.x * k;
                p->accel.y = p->gravity_dir.y * k;
                p->accel.z = p->gravity_dir.z * k;
            }
        }
        if (id == 0) {
            p->move_target = p->pos;
            p->ground_or_air = 0;
            p->pass.fall_frames = 0;
            EnemyPath_AttachOnLand(p);
            p->movement_speed = p->idle_wander_speed * getScale(p);
            r = 1;
            p->tilt_face = -1;
        }
    }
    return r;
}

static inline BOOL hasRangePairs(void)
{
    return grGetRangePairNum() ? TRUE : FALSE;
}

void EnemyPath_FollowUpdate(EmWork* p, s32 mode)
{
    Vec3 dir;
    Vec3 out;
    Vec3 pos = { 0.0f, 1.0f, 0.0f };
    Vec3 b;
    Vec3 a;
    f32 t0;
    f32 t1;
    HSD_Spline* spl;

    if (hasRangePairs() && -1.0f == p->bound_radius) {
        if (mode == 6) {
            if (p->pass.side < 0.5) {
                mode = 3;
            } else {
                mode = 2;
            }
        }
        if (0.0f == p->pass.travel_dir.x &&
            0.0f == p->pass.travel_dir.y &&
            0.0f == p->pass.travel_dir.z) {
            t0 = grGetRangeSplineParam(&p->pos, p->pass.spline_idx);
            if (mode == 0 || mode == 2) {
                t1 = 9.99999975e-05f * (f32)p->pass.dir + t0;
                if (t1 > 1.0f || t0 < 0.0f) {
                    EnemyPath_PickNextSpline(p);
                    t1 = p->pass.spline_param;
                }
                splArcLengthPoint(&a, p->pass.spline, t0);
                splArcLengthPoint(&b, p->pass.spline, t1);
            } else {
                t1 = t0 - 9.99999975e-05f;
                if (t1 < 0.0f) {
                    if (p->pass.dir == 1) {
                        spl = grGetLeftRangeSpline(p->pass.prev_spline_idx);
                    } else {
                        spl = grGetRightRangeSpline(p->pass.prev_spline_idx);
                    }
                    splArcLengthPoint(&a, p->pass.spline, t0);
                    splArcLengthPoint(&b, spl, 0.999899983f);
                } else {
                    splArcLengthPoint(&a, p->pass.spline, t0);
                    splArcLengthPoint(&b, p->pass.spline, t1);
                }
            }
            dir.x = b.x - a.x;
            dir.y = b.y - a.y;
            dir.z = b.z - a.z;
            lbvector_NormalizeWithAxisFallback(&dir, &dir);
            p->pass.travel_dir = dir;
        } else {
            dir = p->pass.travel_dir;
            if (mode == 1 || mode == 3) {
                dir.x = -dir.x;
                dir.y = -dir.y;
                dir.z = -dir.z;
            }
        }
        if (Enemy_VecIsZero(&p->pass.up) != 0) {
            if (Enemy_VecIsZero(&p->up) == 0) {
                pos = p->up;
            } else {
                return;
            }
        } else {
            pos = p->pass.up;
        }
        lbvector_CrossNormalize(&pos, &dir, &out);
        if (mode == 2 || mode == 3) {
            dir = out;
            lbvector_CrossNormalize(&pos, &dir, &out);
        }
        EnemyPath_CalcUp(p, &dir, &out, &pos);
        Enemy_SetOrientation(p, &dir, &pos);
    }
}

static inline void subVec(Vec3g* out, Vec3g* a, Vec3g* b)
{
    out->x = a->x - b->x;
    out->y = a->y - b->y;
    out->z = a->z - b->z;
}

void EnemyPath_Advance(EmWork* p, Vec3* local_pos, Vec3* out, f32 speed)
{
    Vec3g p0;
    Vec3g p1;
    Vec3g q0;
    Vec3g q1;
    Vec3g blend;
    Vec3g d0;
    Vec3g d1;
    Vec3g up;
    Vec3g n;
    Vec3g tmp;
    Vec3g dd;
    f32 d;
    f32 t;
    f32 sx;
    f32 sy;
    f32 sz;
    f32 w;

    if (p->pass.spline != NULL) {
        if (p->ease_side) {
            if (p->pass.side_target != p->pass.side) {
                d = p->pass.side_target - p->pass.side;
                if (d < 9.99999975e-05f && d > -9.99999975e-05f) {
                    p->pass.side = p->pass.side_target;
                } else {
                    d *= 0.200000003f;
                    p->pass.side += d;
                }
            }
        }
        if (p->ease_ground_offset) {
            if (p->ground_offset != Enemy_GetGroundOffset(p)) {
                d = Enemy_GetGroundOffset(p) - p->ground_offset;
                if (d < 9.99999975e-05f && d > -9.99999975e-05f) {
                    p->ground_offset = Enemy_GetGroundOffset(p);
                } else {
                    d *= 0.200000003f;
                    p->ground_offset += d;
                }
            }
        }
        splArcLengthPoint(&p0, p->pass.spline, p->pass.spline_param);
        splArcLengthPoint(&p1, p->pass.opp_spline, p->pass.spline_param);
        t = p->pass.spline_param + (f32)(speed * (f32)p->pass.dir);
        if (t > 1.0f || t < 0.0f) {
            EnemyPath_PickNextSpline(p);
            if (p->pass.prev_spline_idx == p->pass.spline_idx) {
                tmp = p0;
                p0 = p1;
                p1 = tmp;
                if (p->pass.dir == 1) {
                    p->pass.spline_param = 9.99999975e-05f + speed;
                } else {
                    p->pass.spline_param = 1.0f - (9.99999975e-05f + speed);
                }
            }
        } else {
            p->pass.spline_param = t;
        }
        splArcLengthPoint(&q0, p->pass.spline, p->pass.spline_param);
        splArcLengthPoint(&q1, p->pass.opp_spline, p->pass.spline_param);
        p->pass.spline_pt = q0;
        p->pass.opp_spline_pt = q1;

        subVec(&d0, &q0, &p0);
        if (0.0f == d0.x && 0.0f == d0.y && 0.0f == d0.z) {
            d0 = p->dir;
        }
        lbvector_NormalizeWithAxisFallback(&d0, &d0);

        subVec(&d1, &q1, &p1);
        if (0.0f == d1.x && 0.0f == d1.y && 0.0f == d1.z) {
            d1 = p->dir;
        }
        lbvector_NormalizeWithAxisFallback(&d1, &d1);

        lbvector_Slerp(&d0, &d1, p->pass.side, &blend);
        p->pass.travel_dir = blend;

        subVec(&n, &q0, &q1);
        if (0.0f == n.x && 0.0f == n.y && 0.0f == n.z) {
            if (p->pass.up.x || p->pass.up.y || p->pass.up.z) {
                lbvector_CrossNormalize(&p->pass.up, &blend, &n);
            } else {
                lbvector_CrossNormalize(&p->up, &blend, &n);
            }
        }
        lbvector_NormalizeWithAxisFallback(&n, &n);
        sx = -1.0f * n.x;
        sy = -1.0f * n.y;
        sz = -1.0f * n.z;
        p->pass.side_dir = n;
        EnemyPath_CalcUp(p, &blend, &n, &up);
        p->pass.up = up;

        subVec(&dd, &q0, &q1);
        d = dd.x * sx + dd.y * sy + dd.z * sz;
        if (d < 0.0f) {
            d = -d;
        }
        p->pass.width = d;
        if (0.0f == p->pass.width) {
            w = local_pos->x;
        } else {
            w = p->pass.width * p->pass.side;
        }
        sx *= w;
        sy *= w;
        sz *= w;
        up.x *= local_pos->y;
        up.y *= local_pos->y;
        up.z *= local_pos->y;
        out->x = up.x + (q0.x + sx);
        out->y = up.y + (q0.y + sy);
        out->z = up.z + (q0.z + sz);
    }
}

void EnemyPath_PlaceAtSide(EmWork* p) {
    splArcLengthPoint(&p->pass.spline_pt, p->pass.spline, p->pass.spline_param);
    splArcLengthPoint(&p->pass.opp_spline_pt, p->pass.opp_spline, p->pass.spline_param);
    p->pass.width = PSVECDistance(&p->pass.spline_pt, &p->pass.opp_spline_pt);
    lbvector_Lerp(&p->pass.spline_pt, &p->pass.opp_spline_pt, &p->pos, p->pass.side);
}

s32 EnemyPath_IsNearGoal(EmWork* p, Vec3* v) {
    f32 d = PSVECDistance(&p->pos, v);
    if (d > (p->superjump_phase ? 300.0f : 100.0f)) {
        return 0;
    }
    return 1;
}

void EnemyPath_AttachOnLand(EmWork* p) {
    Vec3 save;
    Vec3 out;
    Vec3 v;
    Vec3 d2;
    Vec3 d1;
    Vec3 d;
    Vec3 w;
    Vec3 cp;
    f32 t;
    s32 id;
    f32 s;
    if (EnemyGObj_GetGimmickMode(p->gobj) != 0) {
        save = p->pos;
        v = p->ground_normal;
        lbvector_CrossNormalize(&v, &p->pass.travel_dir, &d1);
        lbvector_CrossNormalize(&d1, &v, &d2);
        s = 20.0f * p->attr.speed;
        d2.x *= s;
        d2.y *= s;
        d2.z *= s;
        p->pos.x += d2.x;
        p->pos.y += d2.y;
        p->pos.z += d2.z;
        EnemyPath_FindNearestSpline(p);
        EnemyPath_Attach(p, 0);
        w = p->pass.local_pos;
        EnemyPath_Advance(p, &w, &out, p->movement_speed);
        p->pos = save;
        save.x = p->pos.x + p->vel.x;
        save.y = p->pos.y + p->vel.y;
        save.z = p->pos.z + p->vel.z;
        d.x = save.x - out.x;
        d.y = save.y - out.y;
        d.z = save.z - out.z;
        v.x = -p->accel.x;
        v.y = -p->accel.y;
        v.z = -p->accel.z;
        if (!v.x && !v.y && !v.z) {
            Enemy_UpdateGravity(p);
            v.x = -p->gravity_dir.x;
            v.y = -p->gravity_dir.y;
            v.z = -p->gravity_dir.z;
        }
        lbvector_NormalizeWithAxisFallback(&v, &v);
        lbvector_CrossNormalize(&p->pass.side_dir, &v, &d2);
        d.x = p->pass.opp_spline_pt.x - p->pass.spline_pt.x;
        d.y = p->pass.opp_spline_pt.y - p->pass.spline_pt.y;
        d.z = p->pass.opp_spline_pt.z - p->pass.spline_pt.z;
        lbvector_NormalizeWithAxisFallback(&d, &d);
        s = p->pass.width * p->pass.side;
        d.x *= s;
        d.y *= s;
        d.z *= s;
        p->pass.follow_ground.x = p->pass.spline_pt.x + d.x;
        p->pass.follow_ground.y = p->pass.spline_pt.y + d.y;
        p->pass.follow_ground.z = p->pass.spline_pt.z + d.z;
        p->ground_face = Enemy_RaycastDown(&out, &p->pass.up, 10.0f, &p->ground_pos);
    }
}

typedef Vec3g Vec3;

void EnemyPath_CalcUp(EmWork* p, Vec3* a, Vec3* b, Vec3* c) {
    Vec3 t;
    Vec3 u;
    lbvector_CrossNormalize(a, b, c);
    if (c->y < -0.75f) {
        if (p->ground_face == -1) {
            t.x = 0.0f;
            t.y = 1.0f;
            t.z = 0.0f;
        } else {
            grGetFaceNormal(p->ground_face, &t);
        }
        lbvector_CrossNormalize(b, &t, &u);
        lbvector_CrossNormalize(&u, b, c);
        if (0.0f == c->x && -1.0f == c->y && 0.0f == c->z) {
            OSReport("*** Error : Why? Enemy Up Vector Illegal\n");
            __assert("empass.c", 0xa56, "0");
        }
    }
}

void Enemy_UpdateWanderSpeed(EmWork* obj, f32 lo, f32 hi, f32 frames) {
    f32 d;
    s32 r;
    f32 t;

    if (0.0f == frames) {
        return;
    }
    if (-1.0f == (t = obj->wander_timer)) {
        return;
    }
    if (0.0f == t) {
        d = hi - lo;
        if (d < 0.0f) {
            d = -d;
        }
        r = HSD_Randi((s32)(100.0f * d));
        obj->wander_timer = frames;
        obj->wander_speed_step = (0.00999999978f * (f32)r + lo - obj->idle_wander_speed) / obj->wander_timer;
        return;
    }
    obj->idle_wander_speed = obj->idle_wander_speed + obj->wander_speed_step;
    if (obj->idle_wander_speed < lo) {
        obj->idle_wander_speed = lo;
        obj->wander_speed_step = 0.0f;
    }
    if (obj->idle_wander_speed > hi) {
        obj->idle_wander_speed = hi;
        obj->wander_speed_step = 0.0f;
    }
    obj->wander_timer = obj->wander_timer - 1.0f;
    if (obj->wander_timer < 0.0f) {
        obj->wander_timer = 0.0f;
    }
}

void Enemy_StopWander(EmWork* p) {
    p->wander_timer = -1.0f;
}

void Enemy_RecordPassHistory(EmWork* p) {
    EmPass* s = &p->pass;
    if (s->hist_timer > s->hist_period) {
        s->hist[s->hist_idx].travel_dir = s->travel_dir;
        s->hist[s->hist_idx].up = s->up;
        s->hist_idx++;
        if (s->hist_idx > 16) {
            s->hist_idx = 0;
        }
        s->hist_timer = 0;
        s->hist_period = 4;
        if (s->hist_period > 8) {
            s->hist_period = 8;
        }
    } else {
        s->hist_timer++;
    }
}

void Enemy_ClearPassHistory(EmWork* p) {
    memset(p->pass.hist, 0, sizeof(p->pass.hist));
    p->pass.hist_idx = 0;
    p->pass.hist_timer = 0;
    p->pass.hist_period = 0;
    p->pass.pitch_up = p->up;
}

static inline f32 sdot2(f32 k, Vec3* a, Vec3* b) { f32 x = a->x * k; f32 y = a->y * k; f32 z = a->z * k; return x * b->x + y * b->y + z * b->z; }

f32 EnemyPath_GetHistPitch(EmWork* p, s32 n) {
    Vec3* vb;
    EmPass* s;
    f32 r = 0.0f;
    s32 i;
    s32 j;
    f32 len;
    Vec3 d2;
    Vec3 d;
    s = &p->pass;
    if (n > 16) n = 16;
    i = s->hist_idx;
    for (j = 0; j < n; j++) {
        if (--i < 0) i = 15;
    }
    vb = &s->hist[i].travel_dir;
    len = PSVECMag(vb);
    if (len) {
        Vec3* va = &s->hist[i].up;
        lbvector_CrossNormalize(va, &s->travel_dir, &d);
        lbvector_CrossNormalize(&d, va, &d2);
        r = lbvector_AngleBetween(vb, &d2);
        lbvector_CrossNormalize(va, vb, &d);
        if (sdot2(-1.0f, &d, &d2) < 0.0f) {
            r *= -1.0f;
        }
    }
    return r;
}

void EnemyPath_EnablePitch(EmWork* p) {
    p->pitch_follow = 1;
}

void EnemyPath_DisablePitch(EmWork* p) {
    p->pitch_follow = 0;
}

void EnemyPath_InitPos(EmWork* p) {
    s32 id;
    Vec3 dir;
    Vec3 out;
    Vec3 save;
    Vec3 pt;
    f32 t;
    f32 dx, dy, dz;
    if (p->pass.spline != NULL) {
        save = p->pos;
        p->ground_face = Enemy_RaycastDown(&p->pos, &p->pass.up, 10.0f, &p->ground_pos);
        dir.x = p->pass.opp_spline_pt.x - p->pass.spline_pt.x;
        dir.y = p->pass.opp_spline_pt.y - p->pass.spline_pt.y;
        dir.z = p->pass.opp_spline_pt.z - p->pass.spline_pt.z;
        lbvector_NormalizeWithAxisFallback(&dir, &dir);
        t = p->pass.width * p->pass.side;
        pt.x = dir.x * t + p->pass.spline_pt.x;
        pt.y = dir.y * t + p->pass.spline_pt.y;
        pt.z = dir.z * t + p->pass.spline_pt.z;
        id = Enemy_RaycastDown(&pt, &p->pass.up, 10.0f, &out);
        if (grIsFaceIdInvalid(p->ground_face) == 0 && grIsFaceIdInvalid(id) == 0) {
            dx = out.x - p->ground_pos.x;
            dy = out.y - p->ground_pos.y;
            dz = out.z - p->ground_pos.z;
            p->pos.x = save.x + dx;
            p->pos.y = save.y + dy;
            p->pos.z = save.z + dz;
            p->ground_face = id;
            p->ground_pos = out;
        } else {
            p->pos = save;
        }
    }
}

static inline Vec3 pick(EmWork* p) {
    if (Enemy_VecEqual(&p->pos, &p->pass.spline_pt) == 0) {
        return p->pass.spline_pt;
    }
    return p->pass.opp_spline_pt;
}

s32 fn_EnemyPath_MoveToReturnPoint(EmWork* p) {
    Vec3 base;
    Vec3 v;
    Vec3 tmp;
    Vec3 vel;
    Vec3 dir;
    f32 d0;
    f32 s;
    f32 d;
    f64 t;
    f32 by;
    f32 bz;

    if (Enemy_SnapToGroundWithin(p, p->ground_offset + PSVECMag(&p->root_offset), 5.0f) == 0) {
        return 0;
    }
    base = pick(p);
    dir.x = p->pos.x - base.x;
    by = base.y;
    bz = base.z;
    dir.y = p->pos.y - by;
    dir.z = p->pos.z - bz;
    lbvector_NormalizeWithAxisFallback(&dir, &dir);
    lbvector_CrossNormalize(&p->pass.up, &dir, &tmp);
    lbvector_CrossNormalize(&tmp, &p->pass.up, &dir);
    d0 = p->pass.travel_dir.x * dir.x + p->pass.travel_dir.y * dir.y + p->pass.travel_dir.z * dir.z;
    v.x = p->pass.follow_ground.x - p->pos.x;
    v.y = p->pass.follow_ground.y - p->pos.y;
    v.z = p->pass.follow_ground.z - p->pos.z;
    if (0.0f == PSVECMag(&v)) {
        if (Enemy_VecEqual(&p->pos, &p->prev_pos) == 0) {
            v.x = p->pass.follow_ground.x - p->prev_pos.x;
            v.y = p->pass.follow_ground.y - p->prev_pos.y;
            v.z = p->pass.follow_ground.z - p->prev_pos.z;
        } else {
            v = p->dir;
        }
    }
    lbvector_NormalizeWithAxisFallback(&v, &v);
    d = lbvector_AngleBetween(&p->pass.up, &v);
    if (d < 9.99999975e-06f) {
        goto adjust;
    }
    t = 3.141592653589793 - d;
    if (t < 0.0) {
        t = -t;
    }
    if (t < 9.999999747378752e-06) {
adjust:
        { f32 scale = 0.100000001f;
        v.x += p->pass.travel_dir.x * scale;
        v.y += p->pass.travel_dir.y * scale;
        v.z += p->pass.travel_dir.z * scale;
        }
        lbvector_NormalizeWithAxisFallback(&v, &v);
    }
    lbvector_CrossNormalize(&p->pass.up, &v, &tmp);
    lbvector_CrossNormalize(&tmp, &p->pass.up, &v);
    s = p->idle_wander_speed * p->attr.speed;
    vel.x = v.x * s;
    vel.y = v.y * s;
    vel.z = v.z * s;
    {
        f32 ny = p->pos.y + vel.y;
        f32 nz = p->pos.z + vel.z;
        f32 nx = p->pos.x + vel.x;
        dir.x = nx - base.x;
        dir.y = ny - by;
        dir.z = nz - bz;
    }
    lbvector_NormalizeWithAxisFallback(&dir, &dir);
    lbvector_CrossNormalize(&p->pass.up, &dir, &tmp);
    lbvector_CrossNormalize(&tmp, &p->pass.up, &dir);
    d = p->pass.travel_dir.x * dir.x + p->pass.travel_dir.y * dir.y + p->pass.travel_dir.z * dir.z;
    if (d0 > 0.0f || d > 0.0f) {
        memset(&p->pass.follow_ground, 0, 0xC);
        if (-1.0f != p->wander_timer) {
            p->wander_timer = p->attr.wander_frames;
        }
    } else {
        lbvector_CrossNormalize(&p->up, &vel, &tmp);
        lbvector_CrossNormalize(&tmp, &p->up, &vel);
            {
            f32 sy, sz, px;
            sy = p->pos.y + vel.y;
            sz = p->pos.z + vel.z;
            px = p->pos.x;
            dir.x = (px + vel.x) - px;
            dir.y = sy - p->pos.y;
            dir.z = sz - p->pos.z;
            }
        if (p->dir.x * dir.x + p->dir.y * dir.y + p->dir.z * dir.z < 0.0f) {
            memset(&p->pass.follow_ground, 0, 0xC);
            if (-1.0f != p->wander_timer) {
                p->wander_timer = p->attr.wander_frames;
            }
            Enemy_ClearAccelAndVelocity(p);
        } else {
            p->vel = vel;
        }
    }
    return 1;
}

void EnemyActor_CombatMovement(EmWork* p) {
    f32 s;
    if (p->ground_or_air == 0) {
        if (EnemyPath_GroundMove(p) == 0) {
            p->ground_or_air = 1;
        }
    } else {
        Enemy_UpdateGravity(p);
        s = p->attr.gravity;
        p->accel.x = p->gravity_dir.x * s;
        p->accel.y = p->gravity_dir.y * s;
        p->accel.z = p->gravity_dir.z * s;
        if (EnemyPath_AirMove(p) == 0) {
            p->ground_or_air = 0;
        }
    }
}
