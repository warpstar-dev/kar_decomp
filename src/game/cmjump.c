#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/cmglobal.h"
#include "game/cmwork.h"
#include "game/cmlib.h"
#include "game/camera.h"
#include "game/grlib.h"

s32 camGetJumpEnterFrames(struct CmMainData* cam) {
    return cmGlobal.param->jump_enter_frames;
}

s32 camJumpThink(CmMainData* p, u8 port) {
    s32 v;
    if (!p->node->second_jump_cam_zone && !p->node->jump_cam_zone) {
        camSwitchKind(p, p->u.k5.base_kind, 0);
        v = cmGlobal.param->jump_exit_frames;
        if (v < 1) {
            camClearBlend(p);
        } else {
            camStartFrameBlend(p, v);
        }
        return 1;
    }
    return 0;
}

static inline void addScaled(Vec3* v, Vec3* d, f32 k) {
    v->x += d->x * k;
    v->y += d->y * k;
    v->z += d->z * k;
}

void camJumpUpdateGoal(CmMainData* cam, s32 reset) {
    Vec3 dir;
    Vec3 up;
    Vec3 tmp;
    CmCam* src = cam->node;

    grGetGravity(&src->pos, &dir);
    up.x = -dir.x;
    up.y = -dir.y;
    up.z = -dir.z;

    tmp = src->pos;
    addScaled(&tmp, &src->front, cmGlobal.param->jump_interest_dist);
    addScaled(&tmp, &up, cmGlobal.param->jump_interest_height);
    cam->goal_param.interest = tmp;

    tmp = src->pos;
    addScaled(&tmp, &src->front, -cmGlobal.param->jump_eye_dist);
    addScaled(&tmp, &up, cmGlobal.param->jump_eye_height);
    cam->goal_param.eye = tmp;

    cam->goal_param.up = up;
    cam->goal_param.fov = cmGlobal.param->jump_fov;
}

void camJumpUpdateView(CmMainData* cam) {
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

void camJumpInit(CmMainData* p, s32* a) {
    p->u.k5.base_kind = *a;
    camSetEyeHitsEnabled(&p->cp->eye_hits, 1);
}

void camJumpDestroy(CmMainData* cam) {
}
