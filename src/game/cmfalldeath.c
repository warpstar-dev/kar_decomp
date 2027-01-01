#include "types.h"
#include "game/cmwork.h"
#include "game/cmlib.h"
#include "dolphin/mtxtypes.h"
#include "game/lbvector.h"
#include "game/camera.h"
#include "game/vecinline.h"

s32 camGetFallDeathEnterFrames(CmMainData* cam) {
    return 0x3C;
}

s32 camFallDeathThink(CmMainData* cam, u8 port) {
    CmCam* node = cam->node;
    if (!node->fall_death) {
        camStartFallDeathAnim(cam->cp->number, &node->pos, &node->up, &node->front);
        return 1;
    }
    return 0;
}

void camFallDeathUpdateGoal(CmMainData *obj, s32 reset)
{
  Vec3 axis;
  Vec3 v;
  Vec3 d;
  CmCam *src = obj->node;
  axis.x = 0.0f;
  axis.y = 1.0f;
  axis.z = 0.0f;
  vecSubTo(&obj->kind_param.eye, &src->pos, &d);
  obj->u.k10.height = vlInner(&d, &axis);
  obj->u.k10.height -= 0.5f;
  if (obj->u.k10.height < 2.0f)
  {
    obj->u.k10.height = 2.0f;
  }
  obj->u.k10.angle_vel += 0.00011635528346628862;
  if (obj->u.k10.angle_vel > 0.05235987755982988)
  {
    obj->u.k10.angle_vel = 0.05235988f;
  }
  obj->u.k10.angle += obj->u.k10.angle_vel;
  if (obj->u.k10.angle > 3.141592653589793)
  {
    obj->u.k10.angle -= 6.283185307179586;
  }
  obj->goal_param.interest = src->pos;
  obj->goal_param.eye = src->pos;
  {
    f32 t = obj->u.k10.height;
    obj->goal_param.eye.x += axis.x * t;
    obj->goal_param.eye.y += axis.y * t;
    obj->goal_param.eye.z += axis.z * t;
  }
  v = obj->u.k10.up;
  lbvector_RotateAboutAxis(&v, &axis, obj->u.k10.angle);
  obj->goal_param.up = v;
  obj->goal_param.fov = 80.0f;
}

void camFallDeathUpdateView(CmMainData* obj) {
    Vec3 d;
    Vec3 buf;
    f32 rate = 0.9f;

    vecSubTo(&obj->goal_param.interest, &obj->kind_param.interest, &d);
    obj->kind_param.interest.x += d.x * rate;
    obj->kind_param.interest.y += d.y * rate;
    obj->kind_param.interest.z += d.z * rate;
    vecSubTo(&obj->goal_param.eye, &obj->kind_param.eye, &d);
    obj->kind_param.eye.x += d.x * rate;
    obj->kind_param.eye.y += d.y * rate;
    obj->kind_param.eye.z += d.z * rate;
    vecCrossTo(&obj->kind_param.up, &obj->goal_param.up, &d);
    if (cmVec_Normalize(&d, &d) < 1e-05f) {
        d.x = obj->goal_param.up.z;
        d.y = obj->goal_param.up.x;
        d.z = obj->goal_param.up.y;
    }
    lbvector_RotateAboutAxis(&obj->kind_param.up, &d, 0.9f * lbvector_AngleBetween(&obj->kind_param.up, &obj->goal_param.up));
    if (cmVec_Normalize(&obj->kind_param.up, &obj->kind_param.up) < 1e-05f) {
        obj->kind_param.up.x = 0.0f;
        obj->kind_param.up.y = 1.0f;
        obj->kind_param.up.z = 0.0f;
    }
    obj->kind_param.fov = obj->goal_param.fov;
    camCalcListenerPos(&obj->kind_param.interest, &obj->node->pos, &buf);
    camSetListenerPos(obj, &buf);
}

static inline f32 dot3(Vec3* v, f32 a, f32 b, f32 c) {
    return v->x * a + v->y * b + v->z * c;
}
static inline f32 __ir1(f32 v) { return v; }
void camFallDeathInit(CmMainData* obj, void* arg) {
    Vec3 v;
    f32 d;

    vecSubTo(&obj->kind_param.eye, &obj->node->pos, &v);
    obj->u.k10.height = dot3(&v, 0.0f, 1.0f, 0.0f);
    if (obj->u.k10.height < 2.0f) {
        obj->u.k10.height = 2.0f;
    }
    vecSubTo(&obj->kind_param.interest, &obj->kind_param.eye, &v);
    d = __ir1(-dot3(&v, 0.0f, 1.0f, 0.0f));
    {
        f32 zero = 0.0f;
        f32 one = 1.0f;
        v.x = v.x + zero * d;
        v.y = one * d + v.y;
        v.z = v.z + zero * d;
    }
    if (cmVec_Normalize(&v, &v) < 1e-05f) {
        v.y = 0.0f;
        v.x = 0.0f;
        v.z = -1.0f;
    }
    obj->u.k10.up = v;
    obj->u.k10.angle = 0.0f;
    obj->u.k10.angle_vel = 0.017453292f;
    obj->eye_coll = 1;
    camSetEyeHitsEnabled(&obj->cp->eye_hits, 0);
}

void camFallDeathDestroy(CmMainData* cam) {
}
