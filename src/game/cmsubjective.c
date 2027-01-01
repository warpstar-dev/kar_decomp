#include "types.h"
#include "sysdolphin/baselib/controller.h"
#include "game/cmwork.h"
#include "dolphin/mtx.h"
#include "msl/math.h"
#include "game/gmglobal.h"
#include "game/lbvector.h"
#include "dolphin/mtxtypes.h"
#include "game/camera.h"
#include "game/vecinline.h"
#include "game/cmlib.h"

static inline f32 cmAbs(f32 v)
{
    return v < 0.0f ? -v : v;
}
static inline f32 cmDeadzone(f32 v)
{
    if (cmAbs(v) > 0.4f) {
        if (v > 0.0f) {
            return (v - 0.4f) / 0.6f;
        } else {
            return (v + 0.4f) / 0.6f;
        }
    }
    return 0.0f;
}
#define INPUT(p) (&HSD_PadCopyStatus[(u8)(p) * 1])
static inline s32 getPadTrigger(u8 port) { return INPUT(port)->trigger; }
s32 camSubjectiveThink(CmMainData* cam, u8 port) {
    s32 x8 = getPadTrigger(port);
    s32 ret = 0;
    f32 x;
    f32 y;

    if (camPushSituationKind(cam, port, 0)) {
        ret = 1;
    } else if (camHasLeaveSubjectiveInput(x8)) {
        camLeaveSubjective(cam);
        ret = 1;
    } else if (!cam->cp->no_input && !gmIsTitleMode()) {
        x = cmDeadzone(INPUT(port)->nml_subStickX);
        y = cmDeadzone(INPUT(port)->nml_subStickY);
        if (cmAbs(x) || y < 0.0f) {
            cam->u.k2.pan_target = 0.5 - 0.3183098861837907 * (f32)atan2(y, x);
        } else if (y > 0.0f) {
            cam->u.k2.zoom = y;
            cam->u.k2.pan_target = 0.0f;
        } else {
            cam->u.k2.zoom = 0.0f;
            cam->u.k2.pan_target = 0.0f;
        }
    }
    return ret;
}

static inline void scaleAdd(Vec3* base, Vec3* v, f32 k, Vec3* out)
{
    out->x = v->x * k + base->x;
    out->y = v->y * k + base->y;
    out->z = v->z * k + base->z;
}
void camSubjectiveUpdateGoal(CmMainData* o, s32 reset)
{
    CmGlobal* pd;
    CmCam* s = o->node;
    f32 ang;
    f32 diff;
    f32 step;
    f32 tgt;
    f32 f;
    Vec3 axis;
    Vec3 dir;
    Vec3 ax2;

    ang = lbvector_AngleBetween((Vec3*)&o->u.k2.front, (Vec3*)&s->front);
    vecCrossTo(&o->u.k2.front, &s->front, &axis);
    if (PSVECMag((Vec3*)&axis) < 0.0001f) {
        o->u.k2.front = s->front;
    } else {
        lbvector_NormalizeWithAxisFallback((Vec3*)&axis, (Vec3*)&axis);
        lbvector_RotateAboutAxis((Vec3*)&o->u.k2.front, (Vec3*)&axis, 0.9f * ang);
        lbvector_NormalizeWithAxisFallback((Vec3*)&o->u.k2.front, (Vec3*)&o->u.k2.front);
    }
    dir = o->u.k2.front;

    ang = lbvector_AngleBetween((Vec3*)&o->u.k2.up, (Vec3*)&s->up);
    vecCrossTo(&o->u.k2.up, &s->up, &axis);
    if (PSVECMag((Vec3*)&axis) < 0.0001f) {
        o->u.k2.up = s->up;
    } else {
        lbvector_NormalizeWithAxisFallback((Vec3*)&axis, (Vec3*)&axis);
        lbvector_RotateAboutAxis((Vec3*)&o->u.k2.up, (Vec3*)&axis, 0.9f * ang);
        lbvector_NormalizeWithAxisFallback((Vec3*)&o->u.k2.up, (Vec3*)&o->u.k2.up);
    }

    vecCrossTo(&o->u.k2.up, &dir, &ax2);
    if (PSVECMag((Vec3*)&ax2) > 0.0001f) {
        lbvector_NormalizeWithAxisFallback((Vec3*)&ax2, (Vec3*)&ax2);
        lbvector_RotateAboutAxis((Vec3*)&dir, (Vec3*)&ax2, 0.017453292f * cmGlobal.param->subjective_pitch);
    }

    tgt = o->u.k2.pan_target;
    diff = tgt - o->u.k2.pan;
    if (diff > 1.0f) {
        diff -= 2.0f;
    } else if (diff < (-1.0f)) {
        diff += 2.0f;
    }
    pd = &cmGlobal;
    step = pd->param->subjective_pan_step;
    if (diff > step) {
        o->u.k2.pan += step;
        if (o->u.k2.pan > 1.0f) {
            o->u.k2.pan -= 2.0f;
        }
    } else if (diff < -step) {
        o->u.k2.pan -= step;
        if (o->u.k2.pan < (-1.0f)) {
            o->u.k2.pan += 2.0f;
        }
    } else {
        o->u.k2.pan = tgt;
    }
    lbvector_RotateAboutAxis((Vec3*)&dir, (Vec3*)&s->up, 3.141592653589793 * -o->u.k2.pan);

    o->goal_param.eye = s->pos;
    scaleAdd(&o->goal_param.eye, &o->u.k2.up, pd->param->subjective_eye_height, &o->goal_param.eye);
    scaleAdd(&o->goal_param.eye, &o->u.k2.front, pd->param->subjective_eye_front, &o->goal_param.eye);
    scaleAdd(&o->goal_param.eye, &dir, 10.0f, &o->goal_param.interest);
    o->goal_param.up = o->u.k2.up;

    switch (o->cp->viewport_kind) {
    case 0:
    case 1:
    default:
        f = pd->param->subjective_fov_1p;
        break;
    case 2:
        f = pd->param->subjective_fov_2p;
        break;
    case 3:
    case 4:
        f = pd->param->subjective_fov_4p;
        break;
    }
    o->goal_param.fov = floatLerp(f, f * pd->param->subjective_zoom_fov_scale, o->u.k2.zoom);
}

void camSubjectiveUpdateView(CmMainData* o)
{
    CmGlobal* g = &cmGlobal;
    CmMainParam* p;
    o->kind_param.eye = o->goal_param.eye;
    o->kind_param.interest = o->goal_param.interest;
    o->kind_param.up = o->goal_param.up;
    p = g->param;
    o->kind_param.fov += p->subjective_fov_rate * (o->goal_param.fov - o->kind_param.fov);
    camSetListenerPos(o, &o->kind_param.eye);
}

void camSubjectiveInit(CmMainData* o, void* arg)
{
    CmCam* s = o->node;
    o->kind = 2;
    o->u.k2.zoom = 0.0f;
    o->u.k2.pan = 0.0f;
    o->u.k2.pan_target = 0.0f;
    o->u.k2.front = s->front;
    o->u.k2.up = s->up;
    camSetEyeHitsEnabled(&o->cp->eye_hits, 1);
}

void camSubjectiveDestroy(CmMainData* cam)
{
}
