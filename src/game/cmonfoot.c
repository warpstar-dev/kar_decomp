#include "types.h"
#include "game/cmglobal.h"
#include "sysdolphin/baselib/controller.h"
#include "game/cmwork.h"
#include "game/gmglobal.h"
#include "game/cmlib.h"
#include "dolphin/mtxtypes.h"
#include "game/lbvector.h"
#include "dolphin/mtx.h"
#include "game/grlib.h"
#include "game/camera.h"
#include "game/vecinline.h"

s32 camGetWalkEnterFrames(CmMainData* cam) {
    return cmGlobal.param->walk_enter_frames;
}

s32 camOnFootThink(CmMainData* cam, u8 port) {
    CmCam* t = cam->node;
    f32 x;
    f32 a;
    f32 v;

    if (camPushSituationKind(cam, port, 0x10) != 0) {
        return 1;
    }
    if (!t->on_foot) {
        s32 n;
        camSwitchKind(cam, cam->u.k6.base_kind, NULL);
        n = cmGlobal.param->walk_exit_frames;
        if (n < 1) {
            camClearBlend(cam);
        } else {
            camStartFrameBlend(cam, n);
        }
        return 1;
    }
    if (!cam->cp->no_input && gmIsTitleMode() == 0) {
        x = HSD_PadCopyStatus[port].nml_subStickX;
        a = x < 0.0f ? -x : x;
        if (a > 0.4f) {
            if (x > 0.0f) {
                v = (x - 0.4f) / 0.6f;
            } else {
                v = (0.4f + x) / 0.6f;
            }
        } else {
            v = 0.0f;
        }
        cam->u.k6.orbit = (-0.08726646f) * v + cam->u.k6.orbit;
        return 0;
    }
    return 0;
}

static inline void project(Vec3* v, Vec3* n, Vec3* out)
{
    f32 d = -vlInner(v, n);
    out->x = n->x * d + v->x;
    out->y = n->y * d + v->y;
    out->z = n->z * d + v->z;
}

static inline void along(Vec3* v, Vec3* n, Vec3* out)
{
    f32 d = vlInner(v, n);
    out->x = n->x * d;
    out->y = n->y * d;
    out->z = n->z * d;
}

static inline f32 absf(f32 x)
{
    return x < 0.0f ? -x : x;
}

static inline void add(Vec3* a, Vec3* b, Vec3* out)
{
    out->x = a->x + b->x;
    out->y = a->y + b->y;
    out->z = a->z + b->z;
}

#define clampf(v, lo, hi) ((v) < (lo) ? (lo) : ((v) > (hi) ? (hi) : (v)))

void camOnFootUpdateGoal(CmMainData* o, s32 reset)
{
    s32 far;
    CmCam* s;
    s32 stuck;
    s32 flag;
    f32 lim;
    f32 a;
    f32 c;
    f32 z;
    f32 m;
    f32 len;
    f32 v;
    f32 t;
    CmMainParam* p;
    Vec3 r;
    Vec3 q;
    Vec3 e;
    Vec3 up;
    Vec3 ang;
    Vec3 w;
    Vec3 pos;
    Vec3 d;

    s = o->node;
    grGetGravity(&s->pos, &ang);
    up.x = -ang.x;
    up.y = -ang.y;
    up.z = -ang.z;
    flag = o->eye_coll_ran;
    if (PSVECMag(&s->pos_delta) > 0.1f) {
        far = 0;
    } else {
        far = 1;
    }
    if (PSVECMag(&s->hist[s->cur]) < 0.001f &&
        PSVECMag(&s->pos_delta) > 0.001f)
    {
        stuck = 1;
    } else {
        stuck = 0;
    }

    switch (o->u.k6.var_anchor_v_state) {
    case 0:
        if (s->jumping) {
            o->u.k6.var_anchor_v_state = 1;
        } else {
            o->u.k6.anchor_v_ofs = 0.0f;
            along(&s->pos, &up, &o->u.k6.anchor_v);
            break;
        }
    case 1:
        vecSubTo(&o->u.k6.anchor_v, &s->pos, &d);
        o->u.k6.anchor_v_ofs = vlInner(&d, &up);
        if (stuck || flag || !s->jumping ||
            o->u.k6.anchor_v_ofs > cmGlobal.param->walk_anchor_ofs_max ||
            o->u.k6.anchor_v_ofs < cmGlobal.param->walk_anchor_ofs_min)
        {
            o->u.k6.var_anchor_v_state = 2;
        }
        break;
    case 2:
        vecSubTo(&o->u.k6.anchor_v, &s->pos, &d);
        t = vlInner(&d, &up);
        v = o->u.k6.anchor_v_ofs;
        if (v > 0.0f) {
            if (v > t) {
                o->u.k6.anchor_v_ofs = t;
            }
        } else if (v < 0.0f) {
            if (v < t) {
                o->u.k6.anchor_v_ofs = t;
            }
        }
        a = absf(o->u.k6.anchor_v_ofs);
        v = o->u.k6.anchor_v_ofs;
        p = cmGlobal.param;
        m = a * p->walk_anchor_return_rate;
        lim = clampf(m, p->walk_anchor_return_min, p->walk_anchor_return_max);
        if (v > lim) {
            o->u.k6.anchor_v_ofs -= lim;
        } else if (v < -lim) {
            o->u.k6.anchor_v_ofs += lim;
        } else {
            o->u.k6.anchor_v_ofs = 0.0f;
            along(&s->pos, &up, &o->u.k6.anchor_v);
            if (!stuck && !s->jumping) {
                o->u.k6.var_anchor_v_state = 0;
            }
        }
        break;
    }

    switch (o->u.k6.var_anchor_state) {
    case 1:
        vecSubTo(&o->goal_param.interest, &o->goal_param.eye, &w);
        project(&w, &up, &w);
        cmVec_Normalize(&w, &w);
        vecSubTo(&o->u.k6.anchor, &s->pos, &d);
        project(&d, &up, &d);
        o->u.k6.anchor_ofs = d;
        len = cmVec_Normalize(&d, &d);
        t = vlInner(&w, &d);
        if (t > 0.0f) {
            p = cmGlobal.param;
            lim = t * (p->walk_anchor_dist_front - p->walk_anchor_dist_side) + p->walk_anchor_dist_side;
        } else {
            p = cmGlobal.param;
            lim = -t * (p->walk_anchor_dist_back - p->walk_anchor_dist_side) + p->walk_anchor_dist_side;
        }
        if (stuck || len > lim) {
            o->u.k6.var_anchor_state = 2;
        }
        break;
    case 0:
    case 2:
        len = PSVECMag(&o->u.k6.anchor_ofs);
        p = cmGlobal.param;
        t = len * p->walk_anchor_return_rate;
        lim = clampf(t, p->walk_anchor_return_min, p->walk_anchor_return_max);
        if (len > lim) {
            vecScaleBy(&o->u.k6.anchor_ofs, (len - lim) / len);
        } else {
            o->u.k6.anchor_ofs.x = o->u.k6.anchor_ofs.y = o->u.k6.anchor_ofs.z = 0.0f;
            if (!stuck && far) {
                project(&s->pos, &up, &o->u.k6.anchor);
                o->u.k6.var_anchor_state = 1;
            }
        }
        break;
    }

    pos = s->pos;
    add(&pos, &o->u.k6.anchor_ofs, &pos);
    vecAddScaled(&pos, &up, o->u.k6.anchor_v_ofs);
    vecSubTo(&o->u.k6.eye_target, &pos, &e);
    project(&e, &up, &e);
    len = cmVec_Normalize(&e, &e);
    p = cmGlobal.param;
    if (len > p->walk_eye_dist_max) {
        lim = 1.0f + p->walk_eye_dist;
        t = (len - p->walk_eye_dist_max) / (len - lim);
        if (o->u.k6.eye_target_rate < t) {
            o->u.k6.eye_target_rate = t;
        }
    } else if (len < p->walk_eye_dist_min) {
        lim = p->walk_eye_dist - 1.0f;
        t = (p->walk_eye_dist_min - len) / (lim - len);
        if (o->u.k6.eye_target_rate < t) {
            o->u.k6.eye_target_rate = t;
        }
    } else {
        v = 1.0f;
        c = v + (z = p->walk_eye_dist);
        if (len > c) {
            lim = c;
        } else {
            a = z - v;
            if (len < a) {
                lim = a;
            } else {
                lim = len;
            }
        }
        t = 0.4f - o->u.k6.eye_target_rate;
        if (t > 0.1f) {
            o->u.k6.eye_target_rate += 0.1f;
        } else if (t < -0.1f) {
            o->u.k6.eye_target_rate -= 0.1f;
        } else {
            o->u.k6.eye_target_rate = 0.4f;
        }
    }
    t = 0.25f * o->u.k6.orbit;
    o->u.k6.orbit -= t;
    lbvector_RotateAboutAxis(&e, &up, t);
    cmVec_Normalize(&e, &e);

    q = pos;
    vecAddScaled(&q, &up, cmGlobal.param->walk_eye_height);
    vecAddScaled(&q, &e, lim);
    o->u.k6.eye_target = q;
    vecSubTo(&q, &o->goal_param.eye, &w);
    r = pos;
    vecScaleAdd(&q, &w, o->u.k6.eye_target_rate, &o->goal_param.eye);
    vecAddScaled(&r, &up, cmGlobal.param->walk_interest_height);
    vecAddScaled(&r, &s->front, cmGlobal.param->walk_interest_dist);
    o->goal_param.interest = r;
    o->goal_param.eye = q;
    o->goal_param.up = up;
    o->goal_param.fov = cmGlobal.param->walk_fov;
}

static inline void subVec(Vec3* a, Vec3* b, Vec3* out)
{
    f32 x = a->x - b->x;
    f32 y = a->y - b->y;
    f32 z = a->z - b->z;

    out->x = x;
    out->y = y;
    out->z = z;
}

static inline void lerpVec(Vec3* a, Vec3* b, f32 k) {
    Vec3 d;

    subVec(b, a, &d);
    vecAddScaled(a, &d, k);
}

#define ABS(x) ((x) < 0.0f ? -(x) : (x))

void camOnFootUpdateView(CmMainData* cam) {
    CmGlobal* pds = &cmGlobal;
    CmCam* src = cam->node;
    f32 target;
    f32 step;
    f32 d;
    Vec3 tmp;

    lerpVec(&cam->kind_param.interest, &cam->goal_param.interest, pds->param->walk_interest_rate);
    if (src->falling) {
        target = pds->param->walk_eye_rate_fall;
    } else {
        target = pds->param->walk_eye_rate;
    }
    {
        f32 diff = pds->param->walk_eye_rate_fall - pds->param->walk_eye_rate;
        step = ABS(diff) / pds->param->walk_eye_rate_frames;
    }
    d = target - cam->u.k6.eye_rate;
    if (d > step) {
        cam->u.k6.eye_rate += step;
    } else if (d < step) {
        cam->u.k6.eye_rate -= step;
    } else {
        cam->u.k6.eye_rate = target;
    }
    lerpVec(&cam->kind_param.eye, &cam->goal_param.eye, cam->u.k6.eye_rate);
    cam->kind_param.up = cam->goal_param.up;
    cam->kind_param.fov = cam->goal_param.fov;
    camCalcListenerPos(&cam->kind_param.interest, &cam->node->pos, &tmp);
    camSetListenerPos(cam, &tmp);
}

void camOnFootInit(CmMainData* cam, s32* arg) {
    CmCam* t;
    Vec3 dir;
    f32 d;
    f32 n;

    t = cam->node;
    grGetGravity(&t->pos, &dir);
    dir.x = -dir.x;
    dir.y = -dir.y;
    dir.z = -dir.z;
    cam->u.k6.base_kind = *arg;
    cam->goal_param.eye = cam->kind_param.eye;
    cam->goal_param.interest = cam->kind_param.interest;
    cam->u.k6.eye_target = cam->goal_param.eye;
    d = t->pos.x * dir.x + t->pos.y * dir.y + t->pos.z * dir.z;
    n = -d;
    cam->u.k6.anchor.x = dir.x * n + t->pos.x;
    cam->u.k6.anchor.y = dir.y * n + t->pos.y;
    cam->u.k6.anchor.z = dir.z * n + t->pos.z;
    cam->u.k6.anchor_ofs.x = cam->u.k6.anchor_ofs.y = cam->u.k6.anchor_ofs.z = 0.0f;
    cam->u.k6.anchor_v.x = dir.x * d;
    cam->u.k6.anchor_v.y = dir.y * d;
    cam->u.k6.anchor_v.z = dir.z * d;
    cam->u.k6.anchor_v_ofs = 0.0f;
    cam->u.k6.eye_target_rate = 0.4f;
    cam->u.k6.x1BC = 0.0f;
    cam->u.k6.eye_rate = cmGlobal.param->walk_eye_rate;
    cam->u.k6.var_anchor_state = 0;
    cam->u.k6.var_anchor_v_state = 0;
    cam->eye_coll = 1;
    camSetEyeHitsEnabled(&cam->cp->eye_hits, 1);
}

void camOnFootDestroy(CmMainData* cam) {
}
