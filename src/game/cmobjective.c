#include "types.h"
#include "msl/math.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/spline.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/mtx.h"
#include "sysdolphin/baselib/cobj.h"
#include "game/cmwork.h"
#include "game/lbcamera.h"
#include "game/lbvector.h"
#include "game/cmlib.h"
#include "game/emwork.h"
#include "game/greventgenerator.h"
#include "game/camera.h"
#include "game/lbquake.h"
#include "game/grlib.h"
#include "game/machine.h"
#include "game/vecinline.h"
#include "game/gmglobal.h"

static inline f32 clamp01(f32 x) {
return (x < 0.0f) ? 0.0f : ((x > 1.0f) ? 1.0f : x);
}

static inline CmMainParam* getMainParam(void) {
    return (CmMainParam*)cmGlobal.param;
}

static inline f32 calcFadedPitch(f32 d, f32 a, f32 b) {
f32 x = 1.0f - d / b; f32 m = 0.017453292f * a; return m * clamp01(x);
}

static f32 camObjectiveGetEventPitch(CmMainData* p) {
    Vec3 tgt;
    Vec3 pos;
    f32 r;
    f32 d;
    s32 kind;
    HSD_GObj* o;
    HSD_JObj* j;
    HSD_GObj* q;

    kind = CityEvent_GetActiveKind();
    pos.x = p->goal_param.eye.x;
    pos.y = 0.0f;
    pos.z = p->goal_param.eye.z;
    if (kind == 0) {
        for (o = HSD_GObjPLinkHead[12]; o != NULL; o = o->next) {
            if (Enemy_GetKind(o) == 0x4D) {
                break;
            }
        }
        if (o != NULL) {
            Enemy_GetPos(o, &tgt);
            tgt.y = 0.0f;
            d = PSVECDistance(&tgt, &pos);
            r = calcFadedPitch(d, getMainParam()->dyna_blade_pitch, getMainParam()->dyna_blade_pitch_dist);
        }
    } else if (kind == 0xC) {
        q = grEventUFO_GetGObj();
        if (q != NULL && (j = q->hsd_obj) != NULL) {
            HSD_MtxGetTranslate(HSD_JObjGetMtxPtr(j), &tgt);
            tgt.y = 0.0f;
            d = PSVECDistance(&tgt, &pos);
            r = calcFadedPitch(d, getMainParam()->ufo_pitch, getMainParam()->ufo_pitch_dist);
        }
    } else if (kind == 2) {
        r = 0.017453292f * getMainParam()->meteor_pitch;
    } else if (kind == 0xB) {
        if (vcGetFreeFormationMachinePos(&tgt)) {
            tgt.y = 0.0f;
            d = PSVECDistance(&tgt, &pos);
            r = calcFadedPitch(d, getMainParam()->formation_pitch, getMainParam()->formation_pitch_dist);
        }
    } else {
        r = 0.0f;
    }
    return r;
}

static inline void project(Vec3* v, Vec3* n, Vec3* out)
{
    f32 d = -vlInner(v, n);
    out->x = n->x * d + v->x;
    out->y = n->y * d + v->y;
    out->z = n->z * d + v->z;
}

/* Steps of camObjectiveUpdateGoal and camObjectiveProbeCourse as plain statics ahead of camObjectiveUpdateMoveDir: this file's pool has their constants at this
 * place, before the literals of the functions that follow (the callers inline them, the linker drops the out-of-line copies). The body
 * around getUpStepMax's constant is not recovered: with more of the up vector's step in it the caller's registers change. */
static void updateCoursePos(CmMainData* cam, Vec3* spl)
{
    if (grIsCourse() == 0) {
        cam->u.k1.course.id = -1;
    } else {
        if (cam->u.k1.course_far_timer > 30) {
            cam->u.k1.course.id = -1;
            cam->u.k1.course_far_timer = 0;
        }
        if (grFindCoursePosition(&cam->u.k1.pos, &cam->u.k1.course) == 0) {
            cam->u.k1.course.id = -1;
        }
        if (cam->u.k1.course.id != -1) {
            HSD_Spline* sp = grGetConnectSpline(cam->u.k1.course.id);
            if (sp != NULL) {
                splArcLengthPoint(spl, sp, cam->u.k1.course.t);
                if (PSVECSquareDistance(spl, &cam->u.k1.pos) > 900.0f) {
                    cam->u.k1.course_far_timer++;
                } else {
                    cam->u.k1.course_far_timer = 0;
                }
            }
        }
    }
}

static void turnToward(Vec3* dir, Vec3* d, s32 flag) {
    Vec3 c;
    if (flag) {
        *dir = *d;
    } else {
        vecCrossTo(dir, d, &c);
        if (cmVec_Normalize(&c, &c) > 0.0001f) {
            f32 ang = lbvector_AngleBetween(dir, d);
            ang *= 0.1f;
            lbvector_RotateAboutAxis(dir, &c, ang);
            cmVec_Normalize(dir, dir);
            *d = *dir;
        } else {
            *dir = *d;
        }
    }
}

static f32 getUpStepMax(void) { return 1.5707964f; }

static void updateDown(CmMainData* cam, Vec3* vp2, Vec3* d)
{
    d->x = vp2->x - cam->u.k1.down.x;
    d->y = vp2->y - cam->u.k1.down.y;
    d->z = vp2->z - cam->u.k1.down.z;
    if (PSVECMag(d) < 0.0001f) {
        cam->u.k1.down = *vp2;
    } else {
        vecAddScaled(&cam->u.k1.down, d, 0.2f);
        if (cmVec_Normalize(&cam->u.k1.down, &cam->u.k1.down) < 0.0001f) {
            cam->u.k1.down = *vp2;
        }
    }
}

static void camObjectiveUpdateMoveDir(CmMainData* o, Vec3* n, s32 reset)
{
    CmCam* s = o->node;
    f32 ang;
    Vec3 a;
    Vec3 b;
    Vec3 ax;
    Vec3 c;
    Vec3 neg;

    a = s->pos_delta;
    project(&a, n, &a);
    if (cmVec_Normalize(&a, &a) < 0.001f) {
        project(&s->front, n, &a);
        if (cmVec_Normalize(&a, &a) < 0.001f) {
            project(&s->up, n, &a);
            if (cmVec_Normalize(&a, &a) > 0.001f) {
                a.x = -a.x;
                a.y = -a.y;
                a.z = -a.z;
            } else {
                a.x = 0.0f;
                a.y = 0.0f;
                a.z = -1.0f;
            }
        }
    }
    project(&o->u.k1.move_dir, n, &b);
    if (cmVec_Normalize(&b, &b) < 0.0001f) {
        o->u.k1.move_dir = a;
        return;
    }
    vecCrossTo(&b, &a, &ax);
    if (cmVec_Normalize(&ax, &ax) < 0.0001f) {
        ax = *n;
    }
    ang = lbvector_AngleBetween(&b, &a);
    neg.x = -s->front.x;
    neg.y = -s->front.y;
    neg.z = -s->front.z;
    vecCrossTo(&b, &neg, &c);
    if (PSVECMag(&c) > 0.0001f && vlInner(&ax, &c) > 0.0f &&
        ang > lbvector_AngleBetween(&b, &neg))
    {
        ang = 6.283185307179586 - ang;
        ax.x = -ax.x;
        ax.y = -ax.y;
        ax.z = -ax.z;
    }
    if (ang < 0.05235988f) {
        b = a;
    } else {
        (void*)lbvector_RotateAboutAxis(&b, &ax, 0.05235988f);
        cmVec_Normalize(&ax, &ax);
    }
    o->u.k1.move_dir = b;
}

static inline s32 probeCourseDir(CmMainData* obj, f32 k, CmKind1Ray* o, Vec3* res) {
    s32 idx = obj->u.k1.course.id;
    f32 t;
    HSD_Spline* spl;
    f32 u;
    Vec3 p;
    Vec3 dv;
    if (idx == -1) {
        return 0;
    }
    t = obj->u.k1.course.t;
    spl = grGetConnectSpline(idx);
    splArcLengthPoint(&p, spl, t);
    dv.x = obj->u.k1.pos.x - p.x;
    dv.y = obj->u.k1.pos.y - p.y;
    dv.z = obj->u.k1.pos.z - p.z;
    if (cmVec_Normalize(&dv, &dv) > 0.0001f) {
        f32 s = 1.0f;
        dv.x *= s;
        dv.y *= s;
        dv.z *= s;
    }
    if (camGetCoursePointAhead(idx, &dv, &spl, &u, t, k) == 0) {
        return 0;
    }
    splArcLengthTangent(res, spl, u);
    cmVec_Normalize(res, res);
    if (&o->pos != NULL) {
        splArcLengthPoint(&o->pos, spl, u);
    }
    return 1;
}

static inline s32 probeCourseRay(CmMainData* obj, f32 k, CmKind1Ray* o, s32 flag, Vec3* d) {
    if (probeCourseDir(obj, k, o, d)) {
        turnToward(&o->dir, d, flag);
        return 1;
    }
    return 0;
}

static inline s32 projectOnCoursePlane(CmMainData* obj, Vec3* pos, Vec3* proj, Vec3* dirOut, s32 flag, Vec3* d, CmCam* src, f32* kp) {
    if (obj->u.k1.course.id == -1) {
        *proj = *pos;
        *dirOut = src->front;
        return 0;
    } else {
        s32 idx = obj->u.k1.course.id;
        HSD_Spline* spl;
        f32 vlInner;
        *kp = obj->u.k1.course.t;
        spl = grGetConnectSpline(idx);
        splArcLengthTangent(d, spl, *kp);
        cmVec_Normalize(d, d);
        turnToward(&obj->u.k1.course_dir, d, flag);
        *dirOut = *d;
        vlInner = pos->x * d->x + pos->y * d->y + pos->z * d->z;
        vlInner = -vlInner;
        proj->x = d->x * vlInner + pos->x;
        proj->y = d->y * vlInner + pos->y;
        proj->z = d->z * vlInner + pos->z;
        if (cmVec_Normalize(proj, proj) < 0.0001f) {
            *proj = *pos;
            *dirOut = src->front;
            return 0;
        } else {
            return 1;
        }
    }
}

static inline f32 signByDot(Vec3* a, Vec3* b, f32 p) {
    return p * ((a->x * b->x + a->y * b->y + a->z * b->z) > 0.0f
                    ? 1.0f : -1.0f);
}

static s32 camObjectiveProbeCourse(CmMainData* obj, Vec3* v31, Vec3* pos, Vec3* proj, Vec3* dirOut, CmKind1Ray* o0, CmKind1Ray* o1, CmKind1Ray* o2, s32 flag) {
    CmCam* src = obj->node;
    CmGlobal* pd;
    s32 res;
    f32 k;
    Vec3 d;
    Vec3 d1;
    Vec3 d2;
    Vec3 d3;

    res = projectOnCoursePlane(obj, pos, proj, dirOut, flag, &d, src, &k);
    pd = &cmGlobal;
    k = signByDot(v31, dirOut, pd->param->var_probe_dist_near);
    res |= probeCourseRay(obj, k, o0, flag, &d1);
    res |= probeCourseRay(obj, signByDot(v31, dirOut, pd->param->var_probe_dist_mid), o1, flag, &d2);
    res |= probeCourseRay(obj, signByDot(v31, dirOut, pd->param->var_probe_dist_far), o2, flag, &d3);
    return res;
}

static inline f32 clampf(f32 x, f32 lo, f32 hi)
{
    if (x < lo) {
        return lo;
    }
    if (x > hi) {
        return hi;
    }
    return x;
}

/* pooled ahead of camObjectiveGetSlopePitch, see updateCoursePos */
static f32 getFrontPitch(Vec3* up, Vec3* front)
{
    return 1.5707963267948966 - lbvector_AngleBetween(up, front);
}

static f32 camObjectiveGetSlopePitch(CmMainData* cam, Vec3* up, Vec3* va, Vec3* vb)
{
    Vec3 s;
    Vec3 a;
    Vec3 b;
    Vec3 c;
    Vec3 d;
    CmGlobal* pd;
    f32 ang;
    f32 lim;
    f32 w;
    f32 e;
    f32 r;

    d.x = cam->goal_param.interest.x - cam->goal_param.eye.x;
    d.y = cam->goal_param.interest.y - cam->goal_param.eye.y;
    d.z = cam->goal_param.interest.z - cam->goal_param.eye.z;
    a = *va;
    b = *vb;
    if (vlInner(&a, &d) < 0.0f) {
        a.x = -a.x;
        a.y = -a.y;
        a.z = -a.z;
        b.x = -b.x;
        b.y = -b.y;
        b.z = -b.z;
    }
    vecCrossTo(&a, up, &s);
    if (cmVec_Normalize(&s, &s) > 0.0001f) {
        vecCrossTo(up, &s, &a);
        if (cmVec_Normalize(&a, &a) > 0.0001f) {
            project(&d, up, &d);
            if (cmVec_Normalize(&d, &d) > 0.0001f) {
                ang = lbvector_AngleBetween(&a, &d);
                pd = &cmGlobal;
                lim = 0.017453292f * pd->param->slope_view_angle_max;
                if (ang < lim) {
                    if (ang < 0.17453292f) {
                        w = 1.0f;
                    } else {
                        w = 1.0f - (ang - 0.17453292f) / (lim - 0.17453292f);
                    }
                    project(&b, &s, &b);
                    if (cmVec_Normalize(&b, &b) > 0.0001f) {
                        vecCrossTo(&b, &a, &c);
                        e = asin(clampf(vlInner(&s, &c), -1.0f, 1.0f));
                        lim = 0.017453292f * pd->param->slope_deadzone;
                        if (e < -lim) {
                            r = pd->param->slope_pitch_gain_neg * (e + lim);
                        } else if (e > lim) {
                            r = pd->param->slope_pitch_gain_pos * (e - lim);
                        } else {
                            r = 0.0f;
                        }
                        r *= w;
                        return r;
                    } else {
                        return 0.0f;
                    }
                } else {
                    return 0.0f;
                }
            } else {
                return 0.0f;
            }
        } else {
            return 0.0f;
        }
    } else {
        return 0.0f;
    }
}

static s32 camObjectiveApplyPitch(CmMainData* cam, f32 target, void* unused, Vec3* axis, Vec3* a, Vec3* b, Vec3* out, s32 force)
{
    Vec3 pos;
    Vec3 c;
    Vec3 t;
    Vec3 d;
    Vec3 n;
    Vec3 e;
    f32 diff;
    f32 k;
    CmCam* obj;
    CmGlobal* pd;

    pd = &cmGlobal;
    diff = target - cam->u.k1.pitch;
    e.x = b->x - a->x;
    e.y = b->y - a->y;
    e.z = b->z - a->z;
    obj = cam->node;
    cam->u.k1.pitch_vel = cmCalcApproachVel(diff, cam->u.k1.pitch_vel, 0.017453292f * pd->param->pitch_accel,
                            0.017453292f * pd->param->pitch_speed);
    if ((diff < 0.0f && diff > cam->u.k1.pitch_vel) ||
        (diff > 0.0f && diff < cam->u.k1.pitch_vel) || force != 0) {
        cam->u.k1.pitch = target;
        cam->u.k1.pitch_vel = 0.0f;
    } else {
        cam->u.k1.pitch += cam->u.k1.pitch_vel;
    }
    if (0.0f != cam->u.k1.pitch) {
    n = vecCross(axis, &e);
    if (cmVec_Normalize(&n, &n) < 0.0001f) {
        return 0;
    }
    pos = obj->pos;
    d.x = cam->u.k1.eye_base.x - pos.x;
    d.y = cam->u.k1.eye_base.y - pos.y;
    d.z = cam->u.k1.eye_base.z - pos.z;
    if (cmVec_Normalize(&d, &d) > 0.0001f) {
        if (cam->u.k1.pitch > 0.0f) {
            k = -pd->param->pitch_pivot_dist_pos;
            c.x = d.x * k + cam->u.k1.pos.x;
            c.y = d.y * k + cam->u.k1.pos.y;
            c.z = d.z * k + cam->u.k1.pos.z;
        } else {
            k = -pd->param->pitch_pivot_dist_neg;
            c.x = d.x * k + cam->u.k1.pos.x;
            c.y = d.y * k + cam->u.k1.pos.y;
            c.z = d.z * k + cam->u.k1.pos.z;
        }
    } else {
        c = cam->u.k1.pos;
    }
    d.x = b->x - c.x;
    d.y = b->y - c.y;
    d.z = b->z - c.z;
    (void*)lbvector_RotateAboutAxis(&d, &n, cam->u.k1.pitch);
    b->x = c.x + d.x;
    b->y = c.y + d.y;
    b->z = c.z + d.z;
    d.x = a->x - c.x;
    d.y = a->y - c.y;
    d.z = a->z - c.z;
    (void*)lbvector_RotateAboutAxis(&d, &n, cam->u.k1.pitch);
    t.x = c.x + d.x;
    t.y = c.y + d.y;
    t.z = c.z + d.z;
    *a = t;
    (void*)lbvector_RotateAboutAxis(out, &n, cam->u.k1.pitch);
    cmVec_Normalize(out, out);
    }
    return 0;
}

static inline f32 dotp_be3(Vec3* a, Vec3* b) {
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

#define CLAMP(x, lo, hi) ((x) < (lo) ? (lo) : ((x) > (hi) ? (hi) : (x)))

/* pooled ahead of camObjectiveApplyLift, see updateCoursePos */
static f32 blendCos(f32 lo, f32 hi, f32 ang)
{
    f32 c = 0.5f * (hi + lo) * cmCos(ang);
    return 0.5f * (hi - lo) + c;
}

static void camObjectiveApplyLift(CmMainData* o, Vec3* a, Vec3* b, Vec3* n) {
    CmCam* sub;
    Vec3 d;
    Vec3 p2;
    Vec3 p1;
    f32 vlInner;
    f32 f;
    f32 lo;
    f32 hi;
    f32 t;
    f32 s;

    sub = o->node;
    if (o->u.k1.airborne != 0) {
        o->u.k1.eye_drop_max = o->u.k1.eye_drop;
        o->u.k1.eye_drop_max -= 0.01f;
        if (o->u.k1.eye_drop_max < 0.0f) {
            o->u.k1.eye_drop_max = 0.0f;
        }
        o->u.k1.interest_lift_max = o->u.k1.interest_lift;
        o->u.k1.interest_lift_max -= 0.01f;
        if (o->u.k1.interest_lift_max < 0.0f) {
            o->u.k1.interest_lift_max = 0.0f;
        }
    } else {
        o->u.k1.eye_drop_max += 0.01f;
        if (o->u.k1.eye_drop_max > cmGlobal.param->eye_drop_max) {
            o->u.k1.eye_drop_max = cmGlobal.param->eye_drop_max;
        }
        o->u.k1.interest_lift_max += 0.01f;
        if (o->u.k1.interest_lift_max > cmGlobal.param->interest_lift_max) {
            o->u.k1.interest_lift_max = cmGlobal.param->interest_lift_max;
        }
    }
    d.x = b->x - a->x;
    d.y = b->y - a->y;
    d.z = b->z - a->z;
    if (cmVec_Normalize(&d, &d) < 0.0001f) {
        return;
    }
    vlInner = -dotp_be3(n, &d);
    p1.x = d.x * vlInner + n->x;
    p1.y = d.y * vlInner + n->y;
    p1.z = d.z * vlInner + n->z;
    if (cmVec_Normalize(&p1, &p1) < 0.0001f) {
        return;
    }
    vlInner = -dotp_be3(&sub->up, &d);
    p2.x = d.x * vlInner + sub->up.x;
    p2.y = d.y * vlInner + sub->up.y;
    p2.z = d.z * vlInner + sub->up.z;
    if (cmVec_Normalize(&p2, &p2) < 0.0001f) {
        return;
    }
    f = lbvector_AngleBetween(&p2, &p1);
    lo = 0.017453292f * cmGlobal.param->drop_angle_min;
    if (f < lo) {
        t = 0.0f;
    } else {
        hi = 0.017453292f * cmGlobal.param->drop_angle_max;
        if (f > hi) {
            t = 1.0f;
        } else {
            t = (f - lo) / (hi - lo);
            t = CLAMP(t, 0.0f, 1.0f);
        }
    }
    s = t * (cmGlobal.param->eye_drop_max - cmGlobal.param->eye_drop_min) + cmGlobal.param->eye_drop_min;
    s = CLAMP(s, 0.0f, o->u.k1.eye_drop_max);
    a->x += p2.x * -s;
    a->y += p2.y * -s;
    a->z += p2.z * -s;
    o->u.k1.eye_drop = s;
    s = t * (cmGlobal.param->interest_lift_max - cmGlobal.param->interest_lift_min) + cmGlobal.param->interest_lift_min;
    s = CLAMP(s, 0.0f, o->u.k1.interest_lift_max);
    b->x += p2.x * s;
    b->y += p2.y * s;
    b->z += p2.z * s;
    o->u.k1.interest_lift = s;
}

static inline void cross_be6(Vec3* out, Vec3* a, Vec3* b) {
    Vec3 t;
    t.x = a->y * b->z - a->z * b->y;
    t.y = a->z * b->x - a->x * b->z;
    t.z = a->x * b->y - a->y * b->x;
    *out = t;
}

static inline f32 lim_be6(f32 x) { return 0.017453292f * x; }
static f32 camObjectiveUpdateRollGoal(CmMainData* o, Vec3* p, void* unused, Vec3* v, s32 flag) {
    CmCam* sub;
    Vec3 axis;
    Vec3 up;
    f32 d;
    f32 ang;
    f32 diff;
    f32 lim;

    sub = o->node;
    if (flag != 0) {
        o->u.k1.prev_eye = *p;
        o->u.k1.prev_side_move = 0.0f;
    }
    up = sub->front;
    ang = o->u.k1.roll_goal;
    cross_be6(&axis, v, &up);
    if (cmVec_Normalize(&axis, &axis) > 0.0001f && !sub->var_no_roll) {
        up = sub->hist[sub->tail];
        d = vlInner(&axis, &up);
        diff = d - o->u.k1.prev_side_move;
        if ((diff < 0.0f && d > 0.0f) || (diff > 0.0f && d < 0.0f)) {
            diff *= cmGlobal.param->roll_goal_gain_back;
        } else {
            diff *= cmGlobal.param->roll_goal_gain;
        }
        ang += diff;
    }
    lim = lim_be6(cmGlobal.param->var_roll_goal_wrap);
    if (ang > lim) {
        ang -= lim;
    } else if (ang < -lim) {
        ang += lim;
    }
    lim = lim_be6(cmGlobal.param->roll_goal_max);
    if (ang > lim) {
        ang = lim;
    } else if (ang < -lim) {
        ang = -lim;
    }
    o->u.k1.roll_goal = ang;
    o->u.k1.prev_eye = *p;
    o->u.k1.prev_side_move = d;
    return ang;
}

/* pooled ahead of camObjectiveUpdateQuake, see updateCoursePos: the distance when the ray under the machine finds no face, the step of
 * lag_dir per frame (camObjectiveUpdateUpOfs), the turn of the front per frame */
static f32 getNoHitDist(void) { return 3.4028235e+38f; }

static f32 getLagStep(void) { return 0.02617994f; }

static f32 getTurnStep(f32 a)
{
    f32 k = 0.2f * (a < 0.0f ? -a : a);
    if (k > 0.5235988f) {
        k = a - 0.5235988f;
    }
    return k;
}

void camObjectiveUpdateQuake(CmMainData* o, f32* out, s32 flag, f32 v) {
    CmCam* sub = o->node;
    f32 a;
    f32 res;
    f32 spd;
    f32 t;
    f32 lim;

    if (v > 0.0001f) {
        v += sub->charge * cmGlobal.param->quake_charge_gain;
    }
    if (o->u.k1.quake_level < v) {
        o->u.k1.quake_level = v;
    }
    o->u.k1.quake_level = o->u.k1.quake_level * cmGlobal.param->quake_decay;
    if (o->u.k1.quake_level < 0.0001f) {
        o->u.k1.quake_level = 0.0f;
        o->u.k1.quake_timer = cmGlobal.param->quake_hold + o->u.k1.quake_fade_len;
    } else {
        o->u.k1.quake_timer = 0;
    }
    if (o->u.k1.quake != 0) {
        o->u.k1.quake_timer++;
        if (o->u.k1.quake_timer > (lim = cmGlobal.param->quake_hold + o->u.k1.quake_fade_len)) {
            res = 0.0f;
            if (flag != 0 && o->u.k1.quake != 0) {
                lbQuakeFreeSrc(o->u.k1.quake);
                o->u.k1.quake = 0;
            }
            goto end;
        } else if (o->u.k1.quake_timer > cmGlobal.param->quake_hold) {
            t = (o->u.k1.quake_timer - cmGlobal.param->quake_hold) / (lim - cmGlobal.param->quake_hold);
            res = cmGlobal.param->quake_fade_amp * (1.0f - t);
            spd = t * (cmGlobal.param->quake_speed_end - cmGlobal.param->quake_speed) + cmGlobal.param->quake_speed;
        } else {
            o->u.k1.quake_fade_len++;
            if (o->u.k1.quake_fade_len > cmGlobal.param->quake_fade_max) {
                o->u.k1.quake_fade_len = cmGlobal.param->quake_fade_max;
            }
            res = o->u.k1.quake_level * cmGlobal.param->quake_gain;
            if (res > cmGlobal.param->quake_amp_max) {
                res = cmGlobal.param->quake_amp_max;
            }
            spd = cmGlobal.param->quake_speed;
        }
        o->u.k1.quake_phase += spd;
        {
            a = res * cmSin(o->u.k1.quake_phase);
            res = res * cmSin(1.5707963267948966 + o->u.k1.quake_phase);
            lbQuakeSetSrcOffset(o->u.k1.quake, 0.0f, a);
        }
    } else {
        res = 0.0f;
    }
end:
    *out = res;
}

#define TWO_PI 6.283185307179586
#define PI 3.141592653589793
#define QUARTER_PI ((0.7853981633974483))

static inline f32 sinPoly(f32 x)
{
    return x * (1.0f - (x * x) * (0.16666669f - (x * x) * (0.008332824f - 0.00019587841f * (x * x))));
}

static inline f32 cosPoly2(f32 x2)
{
    return 0.9999998f - x2 * (0.49999395f - x2 * (0.04163633f - 0.0013400711f * x2));
}

static inline f32 cosPoly(f32 x)
{
    return cosPoly2(x * x);
}

static inline f32 sinQuarter(f32 x, f64 h)
{
    if (x <= QUARTER_PI) {
        return sinPoly(x);
    }
    return cosPoly(h - x);
}

static inline f32 sinHalf(f32 x)
{
    f64 h = 1.5707963267948966;
    if (x <= h) {
        return sinQuarter(x, h);
    }
    return sinQuarter(PI - x, h);
}

static inline f32 sinPos(f32 x)
{
    while (x > TWO_PI) {
        x -= TWO_PI;
    }
    if (x <= PI) {
        return sinHalf(x);
    }
    return -sinHalf(x - PI);
}

f32 cmSin(f32 x)
{
    if (x) {
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 0.0f;
}

static f32 camObjectiveCalcEyeDist(CmMainData* o, s32 reset, f32* out1, f32* out2, f32 spd, f32 f2) {
    CmCam* s;
    CmGlobal* pd;
    f32 quake_dist;
    s32 flag;
    f32 tgt;
    f32 dist;
    f32 t;
    f32 d;
    f32 lim;
    f32 lo;
    f32 c;

    s = o->node;
    quake_dist = 0.0f;
    flag = 1;
    if (reset != 0) {
        o->u.k1.pullback = 0.0f;
        o->u.k1.pullback_vel = 0.0f;
        *out1 = 0.0f;
    } else {
        tgt = 0.0f;
        dist = PSVECMag(&s->dash_accel);
        pd = &cmGlobal;
        if (dist < pd->param->dash_accel_min) {
            dist = PSVECMag(&s->charge_boost);
            if (dist < pd->param->dash_accel_min) {
                dist = 0.0f;
            }
        }
        if (dist > 0.0001f) {
            if (dist < pd->param->dash_accel_max) {
                t = (dist - pd->param->dash_accel_min) / (pd->param->dash_accel_max - pd->param->dash_accel_min);
            } else {
                t = 1.0f;
            }
            dist = t * (pd->param->pullback_impulse_max - pd->param->pullback_impulse_min) + pd->param->pullback_impulse_min;
            o->u.k1.pullback_vel += dist;
            tgt = 0.017453292f * pd->param->look_pitch_dash * t;
            if (o->u.k1.quake == 0) {
                o->u.k1.quake = lbQuakeCreateOffsetSrc(o->cp->quake_listener, 0, 0.0f, 0.0f);
                fn_lbQuakeSetNoVol2(o->u.k1.quake, 1);
                o->u.k1.quake_timer = 0;
                o->u.k1.quake_fade_len = pd->param->quake_fade_min;
                o->u.k1.quake_phase = 0.0f;
            }
            flag = 0;
        } else if (s->charging && spd > pd->param->look_pitch_charge_speed) {
            d = o->u.k1.prev_speed - spd;
            if (d > pd->param->look_pitch_decel_min) {
                if (d > pd->param->look_pitch_decel_max) {
                    t = 1.0f;
                } else if (d < pd->param->look_pitch_decel_min) {
                    t = 0.0f;
                } else {
                    t = (d - pd->param->look_pitch_decel_min) / (pd->param->look_pitch_decel_max - pd->param->look_pitch_decel_min);
                }
                lo = 0.017453292f * pd->param->look_pitch_charge_min;
                tgt = t * (0.017453292f * pd->param->look_pitch_charge_max - lo) + lo;
                c = 1.0f - f2 / 0.7853982f;
                tgt *= (c < 0.0f) ? 0.0f : ((c > 1.0f) ? 1.0f : c);
            }
        } else if (o->u.k1.quake != 0) {
            if ((f32)o->u.k1.quake_timer < pd->param->quake_hold) {
                o->u.k1.quake_timer = pd->param->quake_hold;
            }
        }
        camObjectiveUpdateQuake(o, &quake_dist, flag, dist);
        o->u.k1.pullback_vel = cmCalcApproachVel(-o->u.k1.pullback, o->u.k1.pullback_vel, pd->param->pullback_speed, pd->param->pullback_accel);
        o->u.k1.pullback += o->u.k1.pullback_vel;
        if (o->u.k1.pullback > pd->param->pullback_max) {
            o->u.k1.pullback = pd->param->pullback_max;
        }
        d = tgt - *out1;
        if ((tgt > 0.0f && d > 0.0f) || (tgt < 0.0f && d < 0.0f)) {
            lim = 0.017453292f * pd->param->look_pitch_step;
        } else {
            lim = 0.017453292f * pd->param->look_pitch_return;
        }
        if (d > lim) {
            *out1 += lim;
        } else if (d < -lim) {
            *out1 -= lim;
        } else {
            *out1 = tgt;
        }
        *out2 = o->u.k1.pullback * pd->param->pullback_fov;
        if (*out2 > pd->param->fov_speed_max) {
            *out2 = pd->param->fov_speed_max;
        }
    }
    {
        CmMainParam* p = cmGlobal.param;
        f32 r = o->u.k1.dist_ratio * (p->eye_dist_max - p->eye_dist_min) + p->eye_dist_min;
        r += o->u.k1.pullback;
        o->u.k1.quake_dist = quake_dist * p->quake_dist_scale;
        return r;
    }
}

static f32 camObjectiveGetAirSideShift(CmMainData* cam, Vec3* n) {
    Vec3 a;
    Vec3 b;
    Vec3 c;
    CmCam* t;
    f32 d;
    f32 ang;
    f32 lo, hi;
    f32 r;

    t = cam->node;
    a.x = cam->goal_param.interest.x - cam->goal_param.eye.x;
    a.y = cam->goal_param.interest.y - cam->goal_param.eye.y;
    a.z = cam->goal_param.interest.z - cam->goal_param.eye.z;
    project(&a, n, &a);
    if (cmVec_Normalize(&a, &a) < 0.0001f) {
        return 0.0f;
    }
    project(&t->front, n, &b);
    if (cmVec_Normalize(&b, &b) < 0.0001f) {
        return 0.0f;
    }
    ang = lbvector_AngleBetween(&a, &b);
    lo = 0.017453292f * cmGlobal.param->side_air_angle_min;
    if (ang < lo) {
        r = 0.0f;
    } else {
        hi = 0.017453292f * cmGlobal.param->side_air_angle_max;
        if (ang > hi) {
            r = 1.0f;
        } else {
            r = (ang - lo) / (hi - lo);
        }
    }
    ang = r * cmGlobal.param->side_air_gain;
    vecCrossTo(&a, &b, &c);
    if (vlInner(&c, n) < 0.0f) {
        ang = -ang;
    }
    return ang;
}

static f32 camObjectiveGetCourseSideShift(CmMainData* cam, Vec3* n, f32 speed) {
    Vec3 a;
    Vec3 b;
    Vec3 pt;
    Vec3 c;
    Vec3 p;
    CmGlobal* pds;
    HSD_Spline* spl;
    f32 ang;
    f32 lo, hi;
    f32 r;

    if (cam->u.k1.course.id == -1) {
        return 0.0f;
    }
    pds = &cmGlobal;
    if (speed < pds->param->side_course_speed_min) {
        return 0.0f;
    }
    p = cam->u.k1.ray[2].pos;
    a.x = cam->goal_param.interest.x - cam->goal_param.eye.x;
    a.y = cam->goal_param.interest.y - cam->goal_param.eye.y;
    a.z = cam->goal_param.interest.z - cam->goal_param.eye.z;
    project(&a, n, &a);
    if (cmVec_Normalize(&a, &a) < 0.0001f) {
        return 0.0f;
    }
    spl = grGetConnectSpline(cam->u.k1.course.id);
    if (spl == NULL) {
        return 0.0f;
    }
    splArcLengthPoint(&pt, spl, cam->u.k1.course.t);
    b.x = p.x - pt.x;
    b.y = p.y - pt.y;
    b.z = p.z - pt.z;
    project(&b, n, &b);
    if (cmVec_Normalize(&b, &b) < 0.0001f) {
        return 0.0f;
    }
    ang = lbvector_AngleBetween(&a, &b);
    lo = 0.017453292f * pds->param->side_course_angle_min;
    if (ang < lo) {
        r = 0.0f;
    } else {
        hi = 0.017453292f * pds->param->side_course_angle_max;
        if (ang > hi) {
            r = 1.0f;
        } else {
            r = (ang - lo) / (hi - lo);
        }
    }
    ang = r * pds->param->side_course_gain;
    vecCrossTo(&a, &b, &c);
    if (vlInner(&c, n) < 0.0f) {
        ang = -ang;
    }
    return ang;
}

/* mwld strips this unreferenced weak function; it pools 2.0f ahead of camObjectiveUpdateUpOfs's own literals. */
__declspec(weak) f32 tu_800BCBA4_pool(f32 x) { return x > 2.0f ? 2.0f : x; }

static void camObjectiveUpdateUpOfs(CmMainData* o, void* unused, Vec3* fwd, s32 flag, f32 f) {
    Vec3 n, c, e;
    CmCam *sp;
    f32 one, lim, dx, dy, dz, k, ang, t, l;
    k = f; k *= 1.2f;
    dx = o->goal_param.interest.x - o->goal_param.eye.x;
    dy = o->goal_param.interest.y - o->goal_param.eye.y;
    sp = o->node;
    dz = o->goal_param.interest.z - o->goal_param.eye.z;
    if (k > 2.0f) k = 2.0f;
    n.x = o->u.k1.pos.x - o->u.k1.prev.x;
    n.y = o->u.k1.pos.y - o->u.k1.prev.y;
    n.z = o->u.k1.pos.z - o->u.k1.prev.z;
    l = cmVec_Normalize(&n, &n);
    if (l < 0.0001f || l < 0.2f) {
        n = sp->front;
    }
    ang = lbvector_AngleBetween(&sp->front, &n);
    if (ang > 1.0471976f) {
        c = vecCross(&n, &sp->front);
        if (cmVec_Normalize(&c, &c) > 0.0001f) {
            (void*)lbvector_RotateAboutAxis(&n, &c, ang - 1.0471976f);
        } else {
            n = sp->front;
        }
    }
    if (flag != 0) {
        o->u.k1.lag_dir = sp->front;
        o->u.k1.up_ofs = 0.0f;
        return;
    }
    if (n.z * dz + (n.x * dx + n.y * dy) > 0.0f) {
        c = vecCross(fwd, &n);
        if (cmVec_Normalize(&c, &c) < 0.0001f) return;
        t = o->u.k1.lag_dir.z * c.z + (o->u.k1.lag_dir.x * c.x + o->u.k1.lag_dir.y * c.y);
        t = -t;
        o->u.k1.lag_dir.x = c.x * t + o->u.k1.lag_dir.x;
        o->u.k1.lag_dir.y = c.y * t + o->u.k1.lag_dir.y;
        o->u.k1.lag_dir.z = c.z * t + o->u.k1.lag_dir.z;
        if (cmVec_Normalize(&o->u.k1.lag_dir, &o->u.k1.lag_dir) < 0.0001f) {
            o->u.k1.lag_dir = n;
        }
        ang = lbvector_AngleBetween(&o->u.k1.lag_dir, &n);
        e = vecCross(&o->u.k1.lag_dir, &n);
        if (cmVec_Normalize(&e, &e) < 0.0001f) {
            o->u.k1.lag_dir = n;
            goto tail;
        }
        t = c.z * e.z + (c.x * e.x + c.y * e.y);
        if (t > 0.0f) lim = getLagStep();
        else if (t < 0.0f) lim = getLagStep();
        else return;
        {
            if (ang < lim) {
                o->u.k1.lag_dir = n;
            } else {
                (void*)lbvector_RotateAboutAxis(&o->u.k1.lag_dir, &e, lim);
                cmVec_Normalize(&o->u.k1.lag_dir, &o->u.k1.lag_dir);
            }
tail:
            l = k * cmSin(lbvector_AngleBetween(&o->u.k1.lag_dir, &n));
            t = c.z * e.z + (c.x * e.x + c.y * e.y);
            if (t > 0.0f) {
                o->u.k1.up_ofs = o->u.k1.up_ofs + l;
            } else if (t < 0.0f) {
                o->u.k1.up_ofs = o->u.k1.up_ofs - l;
            }
            goto fin;
        }
    } else {
        o->u.k1.lag_dir = n;
fin:
        one = 1.0f;
        o->u.k1.up_ofs *= 0.85f;
        if (o->u.k1.up_ofs > one) {
            o->u.k1.up_ofs = one;
            o->u.k1.lag_dir = n;
            return;
        }
        if (o->u.k1.up_ofs < -1.5f) {
            o->u.k1.up_ofs = -1.5f;
            o->u.k1.lag_dir = n;
        }
    }
}

void camObjectiveUpdateTilt(CmMainData* o, Vec3* n, f32 spd, f32 ang)
{
    CmCam* s = o->node;
    s32 flag;
    f32 f;
    f64 r;
    f32 z = 0.0f;
    Vec3 a;
    Vec3 b;

    if (s->charging) {
        flag = 1;
        a = s->front;
        project(&a, n, &a);
        if (cmVec_Normalize(&a, &a) < 0.0001f) {
            r = z;
        } else {
            project(&s->pos_delta, n, &b);
            if (cmVec_Normalize(&b, &b) < 0.0001f) {
                r = z;
            } else {
                f = lbvector_AngleBetween(&a, &b);
                if (f < 0.0f) {
                    r = 0.0;
                } else {
                    r = 6.283185307179586;
                    r = (f > r) ? r : f;
                }
                r = (f32)r;
            }
        }
        if (r > 0.017453292f * cmGlobal.param->tilt_slip_angle) {
            if (o->u.k1.tilt_state == 0) {
                o->u.k1.tilt_state = 1;
            }
        }
    } else {
        flag = 0;
        if (ang > cmGlobal.param->tilt_accel_min) {
            if (PSVECMag(&s->dash_accel) > cmGlobal.param->tilt_accel_min || PSVECMag(&s->charge_boost) > cmGlobal.param->tilt_accel_min) {
                if (o->u.k1.tilt > 0.0f && o->u.k1.tilt_state == 0) {
                    o->u.k1.tilt_state = 1;
                }
            }
        }
    }
    if (o->u.k1.tilt_state == 1) {
        o->u.k1.tilt -= cmGlobal.param->tilt_drop;
        if (o->u.k1.tilt < cmGlobal.param->tilt_drop_min) {
            o->u.k1.tilt_state = 2;
        }
    } else if (o->u.k1.tilt_state == 2) {
        o->u.k1.tilt += cmGlobal.param->tilt_return;
        if (o->u.k1.tilt > 0.0f) {
            o->u.k1.tilt = 0.0f;
            if (flag == 0) {
                o->u.k1.tilt_state = 0;
            }
        }
    } else if (flag == 0 || spd < cmGlobal.param->tilt_speed_min) {
        o->u.k1.tilt -= cmGlobal.param->tilt_return;
        if (o->u.k1.tilt < 0.0f) {
            o->u.k1.tilt = 0.0f;
        }
    } else {
        o->u.k1.tilt += cmGlobal.param->tilt_rise;
        if (o->u.k1.tilt > 1.0f) {
            o->u.k1.tilt = 1.0f;
            o->u.k1.tilt_state = 1;
        }
    }
}

static s32 camObjectiveCalcUp(CmMainData* o, Vec3* v, Vec3* outA, Vec3* outB, f32 t) {
    Vec3 n;
    Vec3 m;
    Vec3 q;
    Vec3 w;
    Vec3 axis;
    s32 r;
    Vec3 t2;
    Vec3 t1;
    CmCam* sub;
    f32 d;

    sub = o->node;
    t1.x = sub->up.y * v->z - sub->up.z * v->y; t1.y = sub->up.z * v->x - sub->up.x * v->z; t1.z = sub->up.x * v->y - sub->up.y * v->x; axis = t1;
    if (cmVec_Normalize(&axis, &axis) > 0.0001f) {
        lbvector_CrossNormalize(&sub->up, &axis, outB);
        r = 1;
    } else {
        r = 0;
        outB->x = outB->y = outB->z = 0.0f;
    }
    *outA = sub->up;
    n.x = -v->x;
    n.y = -v->y;
    n.z = -v->z;
    if (t > 0.0f) {
        if (vlInner(&n, outA) > 0.0f) {
            n.x *= t;
            n.y *= t;
            n.z *= t;
            n.x = outA->x * (1.0f - t) + n.x;
            n.y = outA->y * (1.0f - t) + n.y;
            n.z = outA->z * (1.0f - t) + n.z;
            if (cmVec_Normalize(&n, &n) > 0.0001f) {
                *outA = n;
            }
        } else {
            *outA = n;
        }
    } else if (r != 0) {
        d = -vlInner(&o->u.k1.dir, v);
        m.x = v->x * d + o->u.k1.dir.x;
        m.y = v->y * d + o->u.k1.dir.y;
        m.z = v->z * d + o->u.k1.dir.z;
        if (cmVec_Normalize(&m, &m) > 0.0001f) {
            d = -vlInner(outB, v);
            q.x = v->x * d + outB->x;
            q.y = v->y * d + outB->y;
            q.z = v->z * d + outB->z;
            if (cmVec_Normalize(&q, &q) > 0.0001f) {
                t2.x = n.y * sub->up.z - n.z * sub->up.y; t2.y = n.z * sub->up.x - n.x * sub->up.z; t2.z = n.x * sub->up.y - n.y * sub->up.x; w = t2;
                if (cmVec_Normalize(&w, &w) > 0.0001f) {
                    f32 a = lbvector_AngleBetween(&n, &sub->up);
                    d = vlInner(&m, &q);
                    (void*)lbvector_RotateAboutAxis(&n, &w, a * (d < 0.0f ? -d : d));
                    if (cmVec_Normalize(&n, &n) > 0.0001f) {
                        *outA = n;
                    }
                }
            }
        }
    }
    return r;
}

s32 camObjectiveThink(CmMainData* cam, u8 port) {
    s32 ret = 0;
    CmCam* t = cam->node;
    CtrlParams prm;

    if (camPushSituationKind(cam, port, 0) != 0) {
        ret = 1;
    } else if (!cam->cp->no_input && gmIsTitleMode() == 0) {
        if (t->adhered) {
            prm.scale = 0.017453292f * cmGlobal.param->ctrl_yaw_max_adhered;
        } else {
            prm.scale = 0.017453292f * cmGlobal.param->ctrl_yaw_max;
        }
        prm.min = cmGlobal.param->zoom_dist_min;
        prm.max = cmGlobal.param->zoom_dist_max;
        prm.out = cmGlobal.param->zoom_height_max;
        camUpdateStickOffset(cam, port, &prm);
    }
    return ret;
}

#define TUNE (cmGlobal.param)
#define K314 -1.0f
#define K3AC 1.2217305f
#define DEG 0.017453292f

/* pooled ahead of camObjectiveUpdateGoal's own literals: its jump blend and its target-follow step */
static void updateJumpBlend(CmMainData* cam)
{
    if (cam->node->jumping) {
        cam->u.k1.var_jump_blend = 0.0f;
    } else if (cam->node->airborne) {
        cam->u.k1.var_jump_blend += 0.008333334f;
        if (cam->u.k1.var_jump_blend > 1.0f) {
            cam->u.k1.var_jump_blend = 1.0f;
        }
    } else {
        cam->u.k1.var_jump_blend = 1.0f;
    }
}

static void follow_5AC(CmMainData* cam, CmCam* t, Vec3* dir, Vec3* v, f32* ps) {
    f32 d;
    v->x = t->pos.x - cam->u.k1.pos.x;
    v->y = t->pos.y - cam->u.k1.pos.y;
    v->z = t->pos.z - cam->u.k1.pos.z;
    d = v->x * dir->x + v->y * dir->y + v->z * dir->z;
    (*ps) = 0.1f * d;
    v->x = dir->x * -d + v->x;
    v->y = dir->y * -d + v->y;
    v->z = dir->z * -d + v->z;
    if (d - *ps > 0.5f) {
        (*ps) = d - 0.5f;
    } else if (d - *ps < -0.5f) {
        (*ps) = 0.5f + d;
    }
    cam->u.k1.pos.x += v->x;
    cam->u.k1.pos.y += v->y;
    cam->u.k1.pos.z += v->z;
    cam->u.k1.pos.x = dir->x * *ps + cam->u.k1.pos.x;
    cam->u.k1.pos.y = dir->y * *ps + cam->u.k1.pos.y;
    cam->u.k1.pos.z = dir->z * *ps + cam->u.k1.pos.z;
}

static inline s32 ray_5AC(Vec3* pos, Vec3* dir, Vec3* probe, Vec3* hp) {
    f32 l = TUNE->ground_probe;
    probe->x = dir->x * l + pos->x;
    probe->y = dir->y * l + pos->y;
    probe->z = dir->z * l + pos->z;
    return EnvColl_RaycastAny(pos, probe, hp);
}
static inline f32 lim_5AC(f32 v) {
    f32 m = -(DEG * TUNE->pitch_min);
    if (v < m) {
        return m;
    }
    m = DEG * TUNE->pitch_max;
    if (v > m) {
        return m;
    }
    return v;
}
static inline void fovo_5AC(CmMainData* cam, f32* p) {
    switch (cam->cp->viewport_kind) {
    case 1:
    default:
        *p = TUNE->fov_1p;
        return;
    case 2:
        *p = TUNE->fov_2p;
        return;
    case 3:
    case 4:
        *p = TUNE->fov_4p;
        return;
    }
}
static inline f32 getEyeDirMaxLag(void) { return DEG * TUNE->var_eye_dir_max_lag; }

void camObjectiveUpdateGoal(CmMainData* cam, s32 reset) {
    s32 r;
    CmCam* t2;
    CmCam* t;
    s32 c012;
    s32 near;
    Vec3* vp;
    Vec3* vp2;
    f32 w444;
    f32 fov;
    f32 fov0;
    f32 dist;
    f32 a;
    f32 lim;
    f32 len;
    f32 ang;
    f32 k;
    f32 s;
    f32 d;
    f32 ex, ey, ez;
    f32 roll;
    f32 z;
    f32 cby, cbz, caz, cbx, cay, cax;
    Vec3 tu;
    Vec3 outA;
    Vec3 fwd;
    Vec3 nrm;
    Vec3 dir;
    Vec3 v1DC;
    Vec3 v1D0;
    Vec3 v1C4;
    Vec3 v1B8;
    Vec3 v1AC;
    Vec3 v1A0;
    Vec3 v194;
    Vec3 up;
    Vec3 v17C;
    Vec3 v170;
    Vec3 v164;
    Vec3 outB;
    Vec3 v14C;
    Vec3 v140;
    Vec3 v134;
    Vec3 v128;
    Vec3 spl;
    Vec3 hn;
    Vec3 nd;
    Vec3 axF8;
    Vec3 dEC;
    Vec3 cE0;
    Vec3 cD4;
    Vec3 axC8;
    Vec3 dBC;
    Vec3 dB0;
    Vec3 axA4;
    Vec3 u98;
    Vec3 ax8C;
    Vec3 d80;
    Vec3 e74;
    Vec3 e68;
    Vec3 c5C;
    Vec3 hit50;
    Vec3 probe;
    f32 fovOff;

    t = cam->node;
    grGetGravity(&t->pos, &dir);
    fovo_5AC(cam, &fov0);
    fovOff = 0.0f;
    cam->u.k1.prev = cam->u.k1.pos;
    follow_5AC(cam, t, &dir, &v1B8, &dist);
    updateCoursePos(cam, &spl);
    updateJumpBlend(cam);
    nrm.x = -t->up.x;
    nrm.y = -t->up.y;
    nrm.z = -t->up.z;
    t2 = cam->node;
    near = ray_5AC(&cam->u.k1.pos, &nrm, &probe, &hit50);
    if (near != -1) {
        dist = PSVECDistance(&cam->u.k1.pos, &hit50);
        grGetFaceNormal(near, &hn);
    } else {
        dist = getNoHitDist();
        hn.x = -nrm.x;
        hn.y = -nrm.y;
        hn.z = -nrm.z;
    }
    if (dist > TUNE->ground_probe) {
        dist = TUNE->ground_probe;
    }
    roll = TUNE->ground_dist_step;
    if (dist - cam->u.k1.ground_dist > roll) {
        cam->u.k1.ground_dist = cam->u.k1.ground_dist + roll;
    } else if (dist - cam->u.k1.ground_dist < -roll) {
        cam->u.k1.ground_dist = cam->u.k1.ground_dist - roll;
    } else {
        cam->u.k1.ground_dist = dist;
    }
    if (cam->u.k1.ground_dist > TUNE->air_height || t2->airborne || t2->jumping || t2->adhered) {
        near = 1;
        cam->u.k1.air_blend += 0.01f;
        if (cam->u.k1.air_blend > 1.0f) {
            cam->u.k1.air_blend = 1.0f;
        }
        roll = cam->u.k1.air_blend;
    } else {
        near = 0;
        cam->u.k1.air_blend -= 0.01f;
        if (cam->u.k1.air_blend < 0.0f) {
            cam->u.k1.air_blend = 0.0f;
        }
        roll = cam->u.k1.air_blend;
    }
    cam->u.k1.airborne = near;
    c012 = camObjectiveCalcUp(cam, &dir, &outA, &outB, roll);
    vp = &outA;
    if (cam->node->jumping) {
        vp = &nd;
        nd.x = -dir.x;
        nd.y = -dir.y;
        nd.z = -dir.z;
    }
    a = lbvector_AngleBetween(&cam->u.k1.up, vp);
    if (near != 0) {
        ex = getUpStepMax();
        ey = 0.1f * a;
    } else {
        ex = getUpStepMax();
        ey = 0.1f * a;
    }
    if (a < ey) {
        cam->u.k1.up = *vp;
    } else {
        { Vec3 t;
        cay = cam->u.k1.up.y; cbx = vp->x; cbz = vp->z; cax = cam->u.k1.up.x; cby = vp->y; caz = cam->u.k1.up.z;
        t.x = cay * cbz - caz * cby;
        t.y = caz * cbx - cax * cbz;
        t.z = cax * cby - cay * cbx;
        axF8 = t; }
        if (cmVec_Normalize(&axF8, &axF8) < 0.0001f) {
            cam->u.k1.up = *vp;
        } else {
            lbvector_RotateAboutAxis(&cam->u.k1.up, &axF8, (a - ey > ex) ? a - ex : ey);
            cmVec_Normalize(&cam->u.k1.up, &cam->u.k1.up);
        }
    }
    fwd = cam->u.k1.up;
    a = dist * TUNE->down_ratio;
    if (a > TUNE->down_dist_max) {
        a = TUNE->down_dist_max;
        ez = TUNE->down_rate_capped;
    } else {
        ez = TUNE->down_rate;
    }
    z = TUNE->down_dist_step;
    ez = ez * (a - cam->u.k1.down_dist);
    if (ez > z) {
        ez = z;
    } else if (ez < -z) {
        ez = -z;
    }
    vp2 = &nrm;
    cam->u.k1.down_dist += ez;
    if (near != 0) {
        vp2 = &dir;
    }
    updateDown(cam, vp2, &dEC);
    {
        f32 h = cam->u.k1.down_dist;
        ex = cam->u.k1.down.x * h + cam->u.k1.pos.x;
        ey = cam->u.k1.down.y * h + cam->u.k1.pos.y;
        ez = cam->u.k1.down.z * h + cam->u.k1.pos.z;
    }
    lbvector_AngleBetween(&fwd, &cam->node->front);
    if (t->charging || t->copy_kind == COPYKIND_WHEEL) {
        cam->u.k1.charging_timer = TUNE->charging_hold_frames;
    }
    if (cam->u.k1.charging_timer > 0) {
        cam->u.k1.charging_timer--;
    }
    d = vlInner(&fwd, &t->up);
    s = -vlInner(&t->front, &cam->u.k1.dir);
    if (d < 0.17f && s < 0.17f) {
        r = 1;
        if (cam->u.k1.var_looping == 0) {
            cam->u.k1.x240 = 0.0f;
        }
    } else {
        r = 0;
    }
    cam->u.k1.var_looping = r;
    up = cam->u.k1.front;
    tu = t->front;
    d = -vlInner(&fwd, &tu);
    tu.x = fwd.x * d + tu.x;
    tu.y = fwd.y * d + tu.y;
    tu.z = fwd.z * d + tu.z;
    if (cmVec_Normalize(&tu, &tu) > 0.0001f) {
        a = lbvector_AngleBetween(&up, &tu);
        if (r != 0 && a > 1.5707963267948966) {
            a = 3.141592653589793 - a;
            tu.x = -tu.x;
            tu.y = -tu.y;
            tu.z = -tu.z;
        }
        k = getTurnStep(a);
        if (a < k) {
            up = tu;
        } else {
            cE0.x = up.y * tu.z - up.z * tu.y; cE0.y = up.z * tu.x - up.x * tu.z; cE0.z = up.x * tu.y - up.y * tu.x;
            v1AC = cE0;
            if (cmVec_Normalize(&v1AC, &v1AC) > 0.0001f) {
                lbvector_RotateAboutAxis(&up, &v1AC, k);
            } else {
                lbvector_RotateAboutAxis(&up, &fwd, k);
            }
            cmVec_Normalize(&up, &up);
        }
    } else {
        up.x = up.y = up.z = 0.0f;
    }
    d = -vlInner(&fwd, &up);
    up.x = fwd.x * d + up.x;
    up.y = fwd.y * d + up.y;
    up.z = fwd.z * d + up.z;
    if (cmVec_Normalize(&up, &up) > 0.0001f) {
        cam->u.k1.front = up;
    } else {
        up = cam->u.k1.front;
    }
    d = -vlInner(&t->pos_delta, &t->up);
    v1B8.x = t->up.x * d + t->pos_delta.x;
    v1B8.y = t->up.y * d + t->pos_delta.y;
    v1B8.z = t->up.z * d + t->pos_delta.z;
    len = cmVec_Normalize(&v1B8, &v1DC);
    if (len < TUNE->move_dir_speed_min) {
        v1DC = up;
    }
    camObjectiveUpdateMoveDir(cam, &fwd, reset);
    d = -vlInner(&t->pos_delta, &t->up);
    v1B8.x = t->up.x * d + t->pos_delta.x;
    v1B8.y = t->up.y * d + t->pos_delta.y;
    v1B8.z = t->up.z * d + t->pos_delta.z;
    if (PSVECMag(&v1B8) > TUNE->move_dir_speed_min) {
        w444 = lbvector_AngleBetween(&v1B8, &t->front);
    } else {
        w444 = 0.0f;
    }
    cam->u.k1.slip_angle = w444;
    camObjectiveUpdateTilt(cam, &fwd, len, len - cam->u.k1.prev_speed);
    v1D0 = up;
    v1C4.x = -v1D0.x;
    v1C4.y = -v1D0.y;
    v1C4.z = -v1D0.z;
    cam->u.k1.dir = v1C4;
    v194.x = cam->goal_param.interest.x - cam->goal_param.eye.x;
    v194.y = cam->goal_param.interest.y - cam->goal_param.eye.y;
    v194.z = cam->goal_param.interest.z - cam->goal_param.eye.z;
    if (reset != 0) {
        k = TUNE->interest_dist;
    } else if (PSVECMag(&v194) < 0.0001f) {
        k = TUNE->interest_dist;
    } else {
        f32 a1, a2, lo, hi;
        cmVec_Normalize(&v194, &v194);
        a1 = lbvector_AngleBetween(&v194, &up);
        a2 = 3.141592653589793 - lbvector_AngleBetween(&v194, &cam->u.k1.dir);
        a1 = a1 > a2 ? a1 : a2;
        lo = TUNE->var_interest_dist_back;
        hi = TUNE->interest_dist;
        k = blendCos(lo, hi, a1);
    }
    if (reset != 0) {
        cam->u.k1.interest_dist = k;
    } else {
        k = cam->u.k1.interest_dist;
    }
    cam->goal_param.interest.x = cam->u.k1.dir.x * -k + ex;
    cam->goal_param.interest.y = cam->u.k1.dir.y * -k + ey;
    cam->goal_param.interest.z = cam->u.k1.dir.z * -k + ez;
    {
        f32 o = TUNE->interest_height;
        cam->goal_param.interest.x = fwd.x * o + cam->goal_param.interest.x;
        cam->goal_param.interest.y = fwd.y * o + cam->goal_param.interest.y;
        cam->goal_param.interest.z = fwd.z * o + cam->goal_param.interest.z;
    }
    s = camObjectiveCalcEyeDist(cam, reset, &cam->u.k1.look_pitch, &fovOff, len, w444);
    fov = fov0 + fovOff;
    if (reset != 0) {
        v1A0.x = cam->u.k1.dir.x * s + ex;
        v1A0.y = cam->u.k1.dir.y * s + ey;
        v1A0.z = cam->u.k1.dir.z * s + ez;
        cam->u.k1.eye_dir = cam->u.k1.dir;
    } else {
        v1B8 = cam->u.k1.eye_dir;
        d = -vlInner(&v1B8, &fwd);
        v1B8.x = fwd.x * d + v1B8.x;
        v1B8.y = fwd.y * d + v1B8.y;
        v1B8.z = fwd.z * d + v1B8.z;
        if (cmVec_Normalize(&v1B8, &v1B8) > 0.0001f) {
            f32 b;
            f32 m;
            b = lbvector_AngleBetween(&v1B8, &cam->u.k1.dir);
            cD4.x = v1B8.y * cam->u.k1.dir.z - v1B8.z * cam->u.k1.dir.y; cD4.y = v1B8.z * cam->u.k1.dir.x - v1B8.x * cam->u.k1.dir.z; cD4.z = v1B8.x * cam->u.k1.dir.y - v1B8.y * cam->u.k1.dir.x;
            v1AC = cD4;
            if (cmVec_Normalize(&v1AC, &v1AC) < 0.0001f) {
                v1AC = fwd;
            }
            a = b * TUNE->eye_dir_rate;
            m = getEyeDirMaxLag();
            if (b - a > m) {
                a = b - m;
            } else if (b - a < -m) {
                a = b + m;
            }
            lbvector_RotateAboutAxis(&v1B8, &v1AC, a);
            cmVec_Normalize(&v1B8, &v1B8);
        } else {
            v1B8 = cam->u.k1.dir;
        }
        v1A0.x = v1B8.x * s + ex;
        v1A0.y = v1B8.y * s + ey;
        v1A0.z = v1B8.z * s + ez;
        cam->u.k1.eye_dir = v1B8;
    }
    cam->u.k1.eye_base = v1A0;
    {
        f32 q, qx, qy, qz;
        q = (k + s) / (k + TUNE->eye_dist); q = TUNE->eye_height * q;
        qx = fwd.x * q; qy = fwd.y * q; qz = fwd.z * q;
        cam->goal_param.eye.x = v1A0.x + qx;
        cam->goal_param.eye.y = v1A0.y + qy;
        cam->goal_param.eye.z = v1A0.z + qz;
    }
    camObjectiveUpdateUpOfs(cam, &dir, &fwd, reset, len);
    v14C.x = cam->goal_param.interest.x - cam->goal_param.eye.x;
    v14C.y = cam->goal_param.interest.y - cam->goal_param.eye.y;
    v14C.z = cam->goal_param.interest.z - cam->goal_param.eye.z;
    cmVec_Normalize(&v14C, &v14C);
    if (cam->u.k1.course.id != -1) {
        f32 lim2;
        camObjectiveProbeCourse(cam, &v14C, &fwd, &v164, &v17C, &cam->u.k1.ray[0], &cam->u.k1.ray[1], &cam->u.k1.ray[2], reset);
        lim2 = TUNE->course_turn_cos;
        if (v17C.x * cam->u.k1.ray[0].dir.x + v17C.y * cam->u.k1.ray[0].dir.y + v17C.z * cam->u.k1.ray[0].dir.z < lim2) {
            v170 = cam->u.k1.ray[0].dir;
            dist = TUNE->var_slope_scale_near;
        } else if (cam->u.k1.ray[0].dir.x * cam->u.k1.ray[1].dir.x + cam->u.k1.ray[0].dir.y * cam->u.k1.ray[1].dir.y + cam->u.k1.ray[0].dir.z * cam->u.k1.ray[1].dir.z < lim2) {
            v17C = cam->u.k1.ray[0].dir;
            v170 = cam->u.k1.ray[1].dir;
            dist = TUNE->var_slope_scale_mid;
        } else {
            v17C = cam->u.k1.ray[1].dir;
            v170 = cam->u.k1.ray[2].dir;
            dist = TUNE->var_slope_scale_far;
        }
    } else {
        dist = 1.0f;
    }
    if (cam->u.k1.course.id != -1) {
        a = camObjectiveGetSlopePitch(cam, &v164, &v17C, &v170);
        z = 0.0f;
    } else {
        z = 0.0f;
        a = z;
        v164 = fwd;
    }
    a = a + camObjectiveGetEventPitch(cam);
    {
        f32 v;
        f32 m;
        v = roll * (z - a) + a; v = v * dist;
        m = lim_5AC(v);
        camObjectiveApplyPitch(cam, m, &fwd, &v164, &cam->goal_param.eye, &cam->goal_param.interest, &fwd, reset);
    }
    if (near != 0) {
        a = camObjectiveGetAirSideShift(cam, &fwd);
    } else {
        a = camObjectiveGetCourseSideShift(cam, &fwd, len);
    }
    if (reset != 0) {
        cam->u.k1.side_shift = a;
    } else {
        f32 m = TUNE->side_shift_step;
        a = TUNE->side_shift_rate * (a - cam->u.k1.side_shift);
        if (a > m) {
            a = m;
        } else if (a < -m) {
            a = -m;
        }
        cam->u.k1.side_shift += a;
    }
    dBC.x = cam->goal_param.interest.x - cam->goal_param.eye.x;
    dBC.y = cam->goal_param.interest.y - cam->goal_param.eye.y;
    dBC.z = cam->goal_param.interest.z - cam->goal_param.eye.z;
    if (cmVec_Normalize(&dBC, &dBC) > 0.0001f) {
        cross_be6(&axC8, &fwd, &dBC);
        if (cmVec_Normalize(&axC8, &axC8) > 0.0001f) {
            f32 m;
            m = cam->u.k1.side_shift;
            axC8.x *= m;
            axC8.y *= m;
            axC8.z *= m;
            m = TUNE->side_shift_eye;
            cam->goal_param.eye.x = axC8.x * m + cam->goal_param.eye.x;
            cam->goal_param.eye.y = axC8.y * m + cam->goal_param.eye.y;
            cam->goal_param.eye.z = axC8.z * m + cam->goal_param.eye.z;
            m = TUNE->side_shift_interest;
            cam->goal_param.interest.x = axC8.x * m + cam->goal_param.interest.x;
            cam->goal_param.interest.y = axC8.y * m + cam->goal_param.interest.y;
            cam->goal_param.interest.z = axC8.z * m + cam->goal_param.interest.z;
        }
    }
    a = cam->u.k1.look_pitch;
    dB0.x = cam->goal_param.interest.x - cam->goal_param.eye.x;
    dB0.y = cam->goal_param.interest.y - cam->goal_param.eye.y;
    dB0.z = cam->goal_param.interest.z - cam->goal_param.eye.z;
    if (PSVECMag(&dB0) > 0.0001f) {
        cross_be6(&axA4, &fwd, &dB0);
        if (cmVec_Normalize(&axA4, &axA4) > 0.0001f) {
            lbvector_RotateAboutAxis(&dB0, &axA4, a);
            cam->goal_param.interest.x = cam->goal_param.eye.x + dB0.x;
            cam->goal_param.interest.y = cam->goal_param.eye.y + dB0.y;
            cam->goal_param.interest.z = cam->goal_param.eye.z + dB0.z;
        }
    }
    if (0.0f != cam->u.k1.tilt) {
        a = cam->u.k1.tilt * (DEG * TUNE->tilt_angle);
        d80.x = cam->goal_param.interest.x - cam->goal_param.eye.x;
        d80.y = cam->goal_param.interest.y - cam->goal_param.eye.y;
        d80.z = cam->goal_param.interest.z - cam->goal_param.eye.z;
        if (PSVECMag(&d80) > 0.0001f) {
            cross_be6(&ax8C, &fwd, &d80);
            if (cmVec_Normalize(&ax8C, &ax8C) > 0.0001f) {
                f32 px, py, pz, h;
                px = fwd.x * -TUNE->eye_height + cam->goal_param.eye.x;
                py = fwd.y * -TUNE->eye_height + cam->goal_param.eye.y;
                pz = fwd.z * -TUNE->eye_height + cam->goal_param.eye.z;
                e68.x = cam->goal_param.eye.x - px;
                e68.y = cam->goal_param.eye.y - py;
                e68.z = cam->goal_param.eye.z - pz;
                lbvector_RotateAboutAxis(&e68, &ax8C, a);
                h = 0.5f * a;
                e68.x = px + e68.x;
                e68.y = py + e68.y;
                e68.z = pz + e68.z;
                lbvector_RotateAboutAxis(&d80, &ax8C, h);
                e74.x = e68.x + d80.x;
                e74.y = e68.y + d80.y;
                e74.z = e68.z + d80.z;
                u98 = cam->goal_param.up;
                lbvector_RotateAboutAxis(&u98, &ax8C, h);
                cmVec_Normalize(&u98, &u98);
                cam->goal_param.eye = e68;
                cam->goal_param.interest = e74;
                cam->goal_param.up = u98;
            }
        }
    }
    s = camObjectiveUpdateRollGoal(cam, &cam->goal_param.eye, &cam->goal_param.interest, &fwd, reset);
    if (near != 0) {
        a = 0.0f;
    } else {
        a = s;
    }
    {
        f32 v = getFrontPitch(&fwd, &t->front);
        f32 m;
        if (v < 0.0f) {
            v = -v;
        }
        if (v > K3AC) {
            m = 0.0f;
        } else {
            m = 1.0f - v / K3AC;
        }
        a *= m;
        m = a - cam->u.k1.roll;
        if (near != 0) {
            m = m * TUNE->roll_rate_air;
        } else {
            m = m * TUNE->roll_rate;
        }
        v = TUNE->roll_step;
        if (m > v) {
            cam->u.k1.roll += v;
        } else if (m < -v) {
            cam->u.k1.roll -= v;
        } else {
            cam->u.k1.roll += m;
        }
    }
    v140.x = cam->goal_param.interest.x - cam->goal_param.eye.x;
    v140.y = cam->goal_param.interest.y - cam->goal_param.eye.y;
    v140.z = cam->goal_param.interest.z - cam->goal_param.eye.z;
    cmVec_Normalize(&v140, &v140);
    v134.x = -dir.x;
    v134.y = -dir.y;
    v134.z = -dir.z;
    if (near == 0) {
        if (cam->u.k1.course.id != -1) {
            c5C.x = fwd.y * v134.z - fwd.z * v134.y; c5C.y = fwd.z * v134.x - fwd.x * v134.z; c5C.z = fwd.x * v134.y - fwd.y * v134.x;
            v1AC = c5C;
            if (cmVec_Normalize(&v1AC, &v1AC) > 0.0001f && c012 != 0) {
                Vec3* o = &cam->u.k1.ray[0].dir;
                d = -vlInner(o, &fwd);
                v128.x = fwd.x * d + o->x;
                v128.y = fwd.y * d + o->y;
                v128.z = fwd.z * d + o->z;
                if (cmVec_Normalize(&v128, &v128) > 0.0001f) {
                    f32 w;
                    a = lbvector_AngleBetween(&v128, &outB);
                    if (a > 1.5707963267948966) {
                        a = 3.141592653589793 - a;
                    }
                    if (a >= 1.5707964f) {
                        w = 0.0f;
                    } else if (a <= 0.0f) {
                        w = 1.0f;
                    } else {
                        w = K314 * (a / 1.5707964f) + 1.0f;
                    }
                    lbvector_RotateAboutAxis(&v134, &v1AC, w * -lbvector_AngleBetween(&fwd, &v134));
                }
            }
        } else {
            v134 = dir;
            v134.x = -v134.x;
            v134.y = -v134.y;
            v134.z = -v134.z;
        }
    } else {
        v134 = dir;
        v134.x = -v134.x;
        v134.y = -v134.y;
        v134.z = -v134.z;
    }
    lbvector_RotateAboutAxis(&v134, &v140, cam->u.k1.roll);
    cmVec_Normalize(&v134, &v134);
    cam->goal_param.up = v134;
    cam->goal_param.fov = fov;
    cam->u.k1.prev_slip_angle = w444;
    cam->u.k1.prev_move_dir = cam->u.k1.move_dir;
    cam->u.k1.prev_speed = len;
}

f32 cmCos(f32 x) {
    if (x) {
        x += 1.5707963267948966;
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 1.0f;
}

typedef struct CmMainData CmMainData;

static inline void easeToward(Vec3* cur, Vec3* target, Vec3* d) {
    f32 m;
    f32 k;
    f32 t;

    d->x = target->x - cur->x;
    d->y = target->y - cur->y;
    d->z = target->z - cur->z;
    m = PSVECMag(d);
    if (m > 3.0) {
        k = 1.0f;
    } else {
        /* one expression: with an `s` local CW pools -44.4275 ahead of 7.663 / -0.00388 */
        t = -0.003882515093277429 * ((-44.42749999999996 + m) * (-44.42749999999996 + m)) + 7.663318992293202;
        if (t < 0.0f) {
            k = 0.0f;
        } else if (t > 1.0f) {
            k = 1.0f;
        } else {
            k = t;
        }
    }
    cur->x = d->x * k + cur->x;
    cur->y = d->y * k + cur->y;
    cur->z = d->z * k + cur->z;
}

void camObjectiveUpdateView(CmMainData* cam) {
    Vec3 v;
    Vec3 d;
    Vec3 d2;
    CmCameraParam s;
    f32 r;
    f32 sum;
    f32 k;

    s = cam->goal_param;
    camObjectiveApplyLift((CmMainData*)cam, (Vec3*)&s.eye, (Vec3*)&s.interest, (Vec3*)&s.up);
    easeToward(&cam->u.k1.eye, &s.eye, &d);
    easeToward(&cam->u.k1.interest, &s.interest, &d);
    cam->kind_param.eye = cam->u.k1.eye;
    cam->kind_param.interest = cam->u.k1.interest;
    if (cam->u.k1.airborne != 0) {
        r = 0.1f;
    } else {
        r = cmGlobal.param->up_rate;
    }
    cam->kind_param.up.x += r * (s.up.x - cam->kind_param.up.x);
    cam->kind_param.up.y += r * (s.up.y - cam->kind_param.up.y);
    cam->kind_param.up.z += r * (s.up.z - cam->kind_param.up.z);
    sum = cam->u.k1.x2A4 + (cam->u.k1.up_ofs + cam->u.k1.x2A0);
    cam->kind_param.interest.x = cam->kind_param.up.x * sum + cam->kind_param.interest.x;
    cam->kind_param.interest.y = cam->kind_param.up.y * sum + cam->kind_param.interest.y;
    cam->kind_param.interest.z = cam->kind_param.up.z * sum + cam->kind_param.interest.z;
    cam->kind_param.eye.x = cam->kind_param.up.x * sum + cam->kind_param.eye.x;
    cam->kind_param.eye.y = cam->kind_param.up.y * sum + cam->kind_param.eye.y;
    cam->kind_param.eye.z = cam->kind_param.up.z * sum + cam->kind_param.eye.z;
    d2.x = cam->kind_param.eye.x - cam->kind_param.interest.x;
    d2.y = cam->kind_param.eye.y - cam->kind_param.interest.y;
    d2.z = cam->kind_param.eye.z - cam->kind_param.interest.z;
    k = PSVECMag(&d2);
    k = (k + cam->u.k1.quake_dist) / k;
    cam->kind_param.eye.x = d2.x * k + cam->kind_param.interest.x;
    cam->kind_param.eye.y = d2.y * k + cam->kind_param.interest.y;
    cam->kind_param.eye.z = d2.z * k + cam->kind_param.interest.z;
    cam->kind_param.fov = s.fov;
    HSD_CObjSetAspect(cam->cp->cobj, lbcamera_CalcViewportAspect(cam->cp->cobj) * cmGetAspectMult(cam));
    camCalcListenerPos(&cam->kind_param.interest, &cam->node->pos, &v);
    camSetListenerPos(cam, &v);
}

/* camObjectiveInit reads one .rodata image ({0, 0, 1}) twice, the second copy into a local that is never used: the image
 * of one inline's aggregate initialiser (the compiler emits it once per file). */
static inline void initDir(Vec3* v) {
    Vec3 d = { 0.0f, 0.0f, 1.0f };
    *v = d;
}

void camObjectiveInit(CmMainData* cam, void* arg) {
    CmGlobal* g = &cmGlobal;
    CmCam* src = cam->node;
    f32 t;
    Vec3 a;
    Vec3 b;

    t = (g->param->eye_dist - g->param->eye_dist_min) / (g->param->eye_dist_max - g->param->eye_dist_min);
    cam->kind = 1;
    cam->u.k1.eye = cam->kind_param.eye;
    cam->u.k1.interest = cam->kind_param.interest;
    cam->u.k1.dist_ratio = t;
    cam->u.k1.x198 = 0.0f;
    cam->u.k1.x1A4 = 0.0f;
    cam->u.k1.x1A8 = 0.0f;
    cam->u.k1.prev_speed = 0.0f;
    cam->u.k1.move_dir = src->front;
    cam->u.k1.prev_move_dir = src->front;
    cam->u.k1.x1EC = 0.0f;
    cam->u.k1.charging_timer = 0;
    cam->u.k1.x200 = 0.0f;
    cam->u.k1.x204 = g->param->xE8;
    cam->u.k1.x208 = g->param->xEC;
    cam->u.k1.interest_dist = 3.4028235e+38f;
    cam->u.k1.pullback_vel = 0.0f;
    cam->u.k1.x218 = 0.0f;
    cam->u.k1.x21C = 0.0f;
    cam->u.k1.pitch = 0.0f;
    cam->u.k1.pitch_vel = 0.0f;
    cam->u.k1.ground_dist = 0.0f;
    cam->u.k1.airborne = 0;
    cam->u.k1.var_looping = 0;
    cam->u.k1.x240 = 0.0f;
    cam->u.k1.roll = 0.0f;
    cam->u.k1.front = src->front;
    cam->u.k1.x1F4.x = cam->u.k1.x1F4.y = cam->u.k1.x1F4.z = 0.0f;
    cam->u.k1.x2D0.x = cam->u.k1.x2D0.y = cam->u.k1.x2D0.z = 0.0f;
    cam->u.k1.dir.x = -src->front.x;
    cam->u.k1.dir.y = -src->front.y;
    cam->u.k1.dir.z = -src->front.z;
    cam->u.k1.eye_base.x = cam->u.k1.dir.x * t + src->pos.x;
    cam->u.k1.eye_base.y = cam->u.k1.dir.y * t + src->pos.y;
    cam->u.k1.eye_base.z = cam->u.k1.dir.z * t + src->pos.z;
    cam->u.k1.pos = src->pos;
    cam->u.k1.x25C.x = cam->u.k1.x25C.y = cam->u.k1.x25C.z = 0.0f;
    cam->u.k1.up = src->up;
    cam->u.k1.prev_slip_angle = 0.0f;
    cam->u.k1.down_dist = 0.0f;
    cam->u.k1.down.x = 0.0f;
    cam->u.k1.down.y = -1.0f;
    cam->u.k1.down.z = 0.0f;
    cam->u.k1.up_ofs = 0.0f;
    cam->u.k1.x2A0 = 0.0f;
    cam->u.k1.x2A4 = 0.0f;
    cam->u.k1.x2A8 = 0.0f;
    cam->u.k1.look_pitch = 0.0f;
    cam->u.k1.x2B0 = cam->u.k1.x2B4 = 0;
    cam->u.k1.quake = 0;
    cam->u.k1.quake_dist = 0.0f;
    cam->u.k1.quake_level = 0.0f;
    initDir(&a);
    cam->u.k1.course_dir = a;
    cam->u.k1.x2E8 = a;
    cam->u.k1.x33C = 0;
    cam->u.k1.x33E = 0;
    cam->u.k1.x340 = 0;
    cam->u.k1.x342 = 0;
    cam->u.k1.x3E4 = 0;
    cam->u.k1.x3E6 = 0;
    cam->u.k1.x344 = 0.0f;
    cam->u.k1.x3E8 = 0;
    cam->u.k1.tilt = 0.0f;
    cam->u.k1.x3F8 = 0.0f;
    cam->u.k1.x3FC = 0.0f;
    cam->u.k1.lag_dir = src->front;
    cam->u.k1.course.id = -1;
    cam->u.k1.course_far_timer = 0;
    cam->u.k1.x40C = 0;
    cam->u.k1.x3F0 = 0.0f;
    cam->u.k1.x3F4 = 0.0f;
    cam->u.k1.var_jump_blend = 0.0f;
    cam->u.k1.air_blend = 0.0f;
    cam->u.k1.tilt_state = 0;
    cam->u.k1.interest_lift = 0.0f;
    cam->u.k1.eye_drop = 0.0f;
    initDir(&b);
    cam->u.k1.interest_lift_max = g->param->interest_lift_max;
    cam->u.k1.eye_drop_max = g->param->eye_drop_max;
    cam->u.k1.side_shift = 0.0f;
    cam->u.k1.roll_goal = 0.0f;
    cam->offset.dist = camGetSavedOffsetDist(cam);
    cam->eye_coll = 1;
    camSetEyeHitsEnabled(&cam->cp->eye_hits, 1);
    cam->sphere_pullback = 1;
}

void camObjectiveDestroy(CmMainData* cam) {
}
