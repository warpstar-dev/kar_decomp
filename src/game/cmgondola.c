#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/cmglobal.h"
#include "game/cmwork.h"
#include "game/cmlib.h"
#include "game/camera.h"
#include "game/grlib.h"

s32 camGetGondolaEnterFrames(struct CmMainData* cam) {
    return cmGlobal.param->gondola_enter_frames;
}

s32 camGondolaThink(CmMainData* p, u8 port) {
    s32 v;
    s32 r = 0;
    if (p->node->gondola_exit) {
        p->u.k7.exited = 1;
        camSwitchKind(p, p->u.k7.base_kind, 0);
        v = cmGlobal.param->gondola_exit_frames;
        if (v < 1) {
            camClearBlend(p);
        } else {
            camStartFrameBlend(p, v);
        }
        r = 1;
    }
    return r;
}

static inline void addScaled(Vec3* v, Vec3* d, f32 k) {
    v->x += d->x * k;
    v->y += d->y * k;
    v->z += d->z * k;
}

void camGondolaUpdateGoal(CmMainData* cam, s32 reset) {
    Vec3 dir;
    Vec3 up;
    Vec3 tmp;
    CmCam* src = cam->node;

    grGetGravity(&src->pos, &dir);
    up.x = -dir.x;
    up.y = -dir.y;
    up.z = -dir.z;

    tmp = src->pos;
    addScaled(&tmp, &src->front, cmGlobal.param->gondola_interest_dist);
    addScaled(&tmp, &up, cmGlobal.param->gondola_interest_height);
    cam->goal_param.interest = tmp;

    tmp = src->pos;
    addScaled(&tmp, &src->front, -cmGlobal.param->gondola_eye_dist);
    addScaled(&tmp, &up, cmGlobal.param->gondola_eye_height);
    cam->goal_param.eye = tmp;

    cam->goal_param.up = up;
    cam->goal_param.fov = (f32)cmGlobal.param->gondola_fov;
}

void camGondolaUpdateView(CmMainData* cam) {
    Vec3 v;

    cam->kind_param.interest.x += 0.8f * (cam->goal_param.interest.x - cam->kind_param.interest.x);
    cam->kind_param.interest.y += 0.8f * (cam->goal_param.interest.y - cam->kind_param.interest.y);
    cam->kind_param.interest.z += 0.8f * (cam->goal_param.interest.z - cam->kind_param.interest.z);
    cam->kind_param.eye.x += 0.8f * (cam->goal_param.eye.x - cam->kind_param.eye.x);
    cam->kind_param.eye.y += 0.8f * (cam->goal_param.eye.y - cam->kind_param.eye.y);
    cam->kind_param.eye.z += 0.8f * (cam->goal_param.eye.z - cam->kind_param.eye.z);
    cam->kind_param.up.x += 0.9f * (cam->goal_param.up.x - cam->kind_param.up.x);
    cam->kind_param.up.y += 0.9f * (cam->goal_param.up.y - cam->kind_param.up.y);
    cam->kind_param.up.z += 0.9f * (cam->goal_param.up.z - cam->kind_param.up.z);
    cam->kind_param.fov = cam->goal_param.fov;
    camCalcListenerPos(&cam->kind_param.interest, &cam->node->pos, &v);
    camSetListenerPos(cam, &v);
}

void camGondolaInit(CmMainData* p, s32* a) {
    p->u.k7.base_kind = *a;
    p->u.k7.exited = 0;
    camSetEyeHitsEnabled(&p->cp->eye_hits, 1);
}

void camGondolaDestroy(CmMainData* cam) {
}
