#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/aobj.h"
#include "game/cmwork.h"
#include "game/efrequest.h"
#include "game/lbairride.h"
#include "game/cmglobal.h"
#include "game/cmlib.h"
#include "game/camera.h"
#include "game/grlib.h"
#include "game/lbvector.h"
#include "game/lbfade.h"
#include "game/vecinline.h"

s32 camGetCannonEnterFrames(struct CmMainData* cam) {
    return 0xF;
}

s32 camCannonThink(CmMainData* cam, u8 port) {
    s32 r = 0;
    CmCam* p = cam->node;
    f32 f;
    switch (cam->u.k8.phase) {
    case 0:
        if (!p->in_cannon && !p->cannon_cam_zone) {
            cam->u.k8.phase = 4;
            camSwitchKind(cam, cam->u.k8.base_kind, 0);
            camStartFrameBlend(cam, 0xF);
            r = 1;
        }
        break;
    case 3:
        if (cam->u.k8.exited == 0) {
            if (2.0f + (f32)cam->u.k8.frame > (f32)(s32)(0.4f * cam->u.k8.anim_end)) {
                cam->u.k8.exited = 1;
                f = cam->u.k8.anim_end - (2.0f + (f32)cam->u.k8.frame);
                camSwitchKind(cam, cam->u.k8.base_kind, 0);
                if (f < 1.0f) {
                    camClearBlend(cam);
                } else {
                    camStartFrameBlend(cam, (s32)f);
                }
                r = 1;
            }
        }
        break;
    case 4:
        if (cam->u.k8.exited == 0) {
            cam->u.k8.exited = 1;
            camSwitchKind(cam, cam->u.k8.base_kind, 0);
            camClearBlend(cam);
        }
        break;
    }
    return r;
}

static inline void addScaled(Vec3* v, Vec3* d, f32 k) {
    v->x += d->x * k;
    v->y += d->y * k;
    v->z += d->z * k;
}

static void camCannonUpdateGoalEnter(CmMainData *cam)
{
  Vec3 dir;
  Vec3 up;
  Vec3 fwd;
  Vec3 tmp;
  f32 k;
  f32 dist;
  f32 height;
  CmCam *src = cam->node;
  grGetGravity(&src->pos, &dir);
  up.x = -dir.x;
  up.y = -dir.y;
  up.z = -dir.z;
  k = -vlInner(&src->front, &up);
  fwd.x = src->front.x + (up.x * k);
  fwd.y = src->front.y + (up.y * k);
  fwd.z = src->front.z + (up.z * k);
  if (cmVec_Normalize(&fwd, &fwd) < 1e-05f)
  {
    fwd = src->front;
  }
  tmp = src->pos;
  dist = cmGlobal.param->interest_dist;
  tmp.x += fwd.x * dist;
  tmp.y += fwd.y * dist;
  tmp.z += fwd.z * dist;
  height = cmGlobal.param->interest_height;
  tmp.x += up.x * height;
  tmp.y += up.y * height;
  tmp.z += up.z * height;
  cam->goal_param.interest = tmp;
  tmp = src->pos;
  dist = -20.0f;
  tmp.x += fwd.x * dist;
  tmp.y += fwd.y * dist;
  tmp.z += fwd.z * dist;
  height = 10.0f;
  tmp.x += up.x * height;
  tmp.y += up.y * height;
  tmp.z += up.z * height;
  cam->goal_param.eye = tmp;
  cam->goal_param.up = up;
  cam->goal_param.fov = 78.0f;
  cam->u.k8.start_pos = src->pos;
  cam->u.k8.start_front = src->front;
}

static inline f32 __ir1(f32 v) { return v; }
static void camCannonUpdateGoalAim(CmMainData* cam)
{
    Vec3 dir;
    Vec3 up;
    Vec3 d;
    Vec3 tmp;
    Vec3 pos;
    Vec3 v;
    f32 t;
    f32 len;
    f32 k;
    HSD_JObj* jobj;
    f32 dur = 30.0f;
    CmCam* src = cam->node;

    grGetGravity(&src->pos, &dir);
    up.x = -dir.x;
    up.y = -dir.y;
    up.z = -dir.z;
    if (cam->u.k8.frame <= (s32)dur) {
        jobj = cam->u.k8.anim_jobj;
        t = (f32)cam->u.k8.frame / dur;
        HSD_JObjReqAnimAll(jobj, 0.5f * cam->u.k8.anim_end);
        HSD_JObjAnimAll(jobj);
        grGetScaledJObjTranslation(jobj, &pos);
        d.x = pos.x - src->pos.x;
        d.y = pos.y - src->pos.y;
        d.z = pos.z - src->pos.z;
        len = lbvector_NormalizeWithAxisFallback(&d, &d);
        lbvector_Slerp(&cam->u.k8.start_front, &d, t, &v);
        lbvector_Lerp(&cam->u.k8.start_pos, &src->pos, &tmp, t);
        k = cmGlobal.param->interest_dist;
        addScaled(&tmp, &v, t * (len - k) + k);
        k = cmGlobal.param->interest_height;
        addScaled(&tmp, &up, -k * __ir1(t) + k);
        cam->goal_param.interest = tmp;
        d = src->front;
        lbVector_Rotate(&d, 2, -1.0471976f);
        lbvector_Slerp(&cam->u.k8.start_front, &d, t, &v);
        k = -(20.0f * t + 20.0f);
        v.x *= k;
        v.y *= k;
        v.z *= k;
        lbvector_Lerp(&cam->u.k8.start_pos, &src->pos, &tmp, t);
        tmp.x += v.x;
        tmp.y += v.y;
        tmp.z += v.z;
        addScaled(&tmp, &up, 6.0f * t + 10.0f);
        cam->goal_param.eye = tmp;
        cam->goal_param.up = up;
        cam->goal_param.fov = 78.0f;
    } else {
        jobj = cam->u.k8.anim_jobj;
        HSD_JObjReqAnimAll(jobj, 0.5f * cam->u.k8.anim_end);
        HSD_JObjAnimAll(jobj);
        grGetScaledJObjTranslation(jobj, &tmp);
        addScaled(&tmp, &up, 0.0f);
        cam->goal_param.interest = tmp;
        tmp = src->pos;
        vecScale(&d, &src->front, -40.0f);
        lbVector_Rotate(&d, 2, -1.0471976f);
        tmp.x = d.x + tmp.x;
        tmp.y = d.y + tmp.y;
        tmp.z = d.z + tmp.z;
        addScaled(&tmp, &up, 16.0f);
        cam->goal_param.eye = tmp;
        cam->goal_param.up = up;
        cam->goal_param.fov = 78.0f;
    }
}

static inline void lerpTo(Vec3* v, Vec3* p, f32 t) {
    v->x = t * (p->x - v->x) + v->x;
    v->y = t * (p->y - v->y) + v->y;
    v->z = t * (p->z - v->z) + v->z;
}

static inline f32 getFov(CmMainData* cam) {
    switch (cam->cp->viewport_kind) {
    case 1:
    default:
        return cmGlobal.param->fov_1p;
    case 2:
        return cmGlobal.param->fov_2p;
    case 3:
    case 4:
        return cmGlobal.param->fov_4p;
    }}

static void camCannonUpdateGoalFlight(CmMainData* cam)
{
    Vec3 dir;
    Vec3 up;
    Vec3 d;
    Vec3 tmp;
    f32 t;
    f32 k;
    HSD_JObj* jobj;
    CmCam* src = cam->node;
    f32 nv1;

    grGetGravity(&src->pos, &dir);
    up.x = -dir.x;
    up.y = -dir.y;
    up.z = -dir.z;
    if (cam->u.k8.frame > cam->u.k8.flight_frames) {
        tmp = src->pos;
        addScaled(&tmp, &src->front, cmGlobal.param->interest_dist);
        addScaled(&tmp, &up, cmGlobal.param->interest_height);
        cam->goal_param.interest = tmp;
        tmp = src->pos;
        addScaled(&tmp, &src->front, -cmGlobal.param->eye_dist);
        addScaled(&tmp, &up, cmGlobal.param->eye_height);
        cam->goal_param.eye = tmp;
        cam->goal_param.up = up;
        cam->goal_param.fov = getFov(cam);
    } else {
        t = (f32)cam->u.k8.frame / (f32)cam->u.k8.flight_frames;
        t = lbEaseOut(t);
        jobj = cam->u.k8.anim_jobj;
        nv1 = 0.39999998f * t + 0.5f;
    HSD_JObjReqAnimAll(jobj, (nv1) * cam->u.k8.anim_end);
        HSD_JObjAnimAll(jobj);
        grGetScaledJObjTranslation(jobj, &tmp);
        lerpTo(&tmp, &src->pos, t);
        addScaled(&tmp, &src->front, cmGlobal.param->interest_dist * t);
        addScaled(&tmp, &up, cmGlobal.param->interest_height * t);
        cam->goal_param.interest = tmp;
        HSD_JObjReqAnimAll(jobj, (f32)cam->u.k8.frame);
        HSD_JObjAnimAll(jobj);
        grGetScaledJObjTranslation(jobj, &tmp);
        lerpTo(&tmp, &src->pos, t);
        k = -((cmGlobal.param->eye_dist - 40.0f) * t + 40.0f);
        d.x = src->front.x * k;
        d.y = src->front.y * k;
        d.z = src->front.z * k;
        lbVector_Rotate(&d, 2, 0.017453292f * (-60.0f * (1.0f - t)));
        tmp.x = d.x + tmp.x;
        tmp.y = d.y + tmp.y;
        tmp.z = d.z + tmp.z;
        addScaled(&tmp, &up, (cmGlobal.param->eye_height - 16.0f) * __ir1(t) + 16.0f);
        cam->goal_param.eye = tmp;
        cam->goal_param.up = up;
        cam->goal_param.fov = t * (getFov(cam) - 78.0f) + 78.0f;
    }
}

void camCannonUpdateGoal(CmMainData* cam, s32 reset)
{
    CmCam* src = cam->node;
    HSD_JObj* jobj;
    f32 sp8;

    switch (cam->u.k8.phase) {
    case 0:
        if (src->in_cannon) {
            cam->u.k8.phase = 1;
            cam->u.k8.frame = 0;
            jobj = HSD_JObjLoadJoint(lbGetDummyJoint());
            HSD_JObjSetTranslate(jobj, &src->pos);
            HSD_JObjAddAnimAll(jobj, src->cannon_anim, NULL, NULL);
            cam->u.k8.anim_jobj = jobj;
            cam->u.k8.anim_end = HSD_AObjGetEndFrame(jobj->aobj);
            cam->u.k8.flight_frames = 0.9f * cam->u.k8.anim_end - 2.0f;
        }
        break;
    case 1:
        if (!src->in_cannon) {
            sp8 = 20.0f;
            efRequest(0, 0x5A595, 0, 0x1FC, src->player, 0, 0, &sp8);
            cam->u.k8.frame = 0;
            cam->u.k8.phase = 2;
        }
        break;
    case 2:
        if ((f32)cam->u.k8.frame > 2.0f) {
            cam->u.k8.phase = 3;
            cam->u.k8.frame = 0;
        }
        break;
    case 3:
        if (cam->u.k8.frame > cam->u.k8.flight_frames) {
            cam->u.k8.phase = 4;
            cam->u.k8.frame = 0;
        }
        break;
    case 4:
        break;
    }
    cam->u.k8.frame++;
    switch (cam->u.k8.phase) {
    case 0:
        camCannonUpdateGoalEnter(cam);
        break;
    case 1:
        camCannonUpdateGoalAim(cam);
        break;
    case 3:
        camCannonUpdateGoalFlight(cam);
        break;
    case 2:
    case 4:
        break;
    }
}

void camCannonUpdateView(CmMainData* cam) {
    Vec3 v;

    if (cam->u.k8.phase == 2) {
        cam->kind_param.interest = cam->goal_param.interest;
        cam->kind_param.eye = cam->goal_param.eye;
        cam->kind_param.up = cam->goal_param.up;
    } else {
        cam->kind_param.interest.x += 0.1f * (cam->goal_param.interest.x - cam->kind_param.interest.x);
        cam->kind_param.interest.y += 0.1f * (cam->goal_param.interest.y - cam->kind_param.interest.y);
        cam->kind_param.interest.z += 0.1f * (cam->goal_param.interest.z - cam->kind_param.interest.z);
        cam->kind_param.eye.x += 0.1f * (cam->goal_param.eye.x - cam->kind_param.eye.x);
        cam->kind_param.eye.y += 0.1f * (cam->goal_param.eye.y - cam->kind_param.eye.y);
        cam->kind_param.eye.z += 0.1f * (cam->goal_param.eye.z - cam->kind_param.eye.z);
        cam->kind_param.up.x += 0.1f * (cam->goal_param.up.x - cam->kind_param.up.x);
        cam->kind_param.up.y += 0.1f * (cam->goal_param.up.y - cam->kind_param.up.y);
        cam->kind_param.up.z += 0.1f * (cam->goal_param.up.z - cam->kind_param.up.z);
        cam->kind_param.fov = cam->goal_param.fov;
    }
    camCalcListenerPos(&cam->kind_param.interest, &cam->node->pos, &v);
    camSetListenerPos(cam, &v);
}

void camCannonInit(CmMainData* cam, s32* arg) {
    CmCam* t = cam->node;
    cam->u.k8.base_kind = *arg;
    cam->u.k8.phase = 0;
    cam->u.k8.exited = 0;
    cam->u.k8.start_pos = t->pos;
    cam->u.k8.anim_jobj = 0;
    cam->u.k8.anim_end = 0.0f;
    cam->u.k8.frame = 0;
    cam->u.k8.flight_frames = 0;
    cam->eye_coll = 1;
    camSetEyeHitsEnabled(&cam->cp->eye_hits, 1);
}

void camCannonDestroy(CmMainData* cam) {
    if (cam->u.k8.anim_jobj != NULL) {
        HSD_JObjUnref(cam->u.k8.anim_jobj);
        cam->u.k8.anim_jobj = NULL;
    }
}
