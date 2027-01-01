#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/spline.h"
#include "game/cmglobal.h"
#include "game/cmwork.h"
#include "game/gmglobal.h"
#include "game/cmlib.h"
#include "game/camera.h"
#include "game/vecinline.h"
#include "game/lbvector.h"
#include "game/grlib.h"
#include "game/grcoursespline.h"
#include "game/plclearchecker.h"

s32 camGetRailEnterFrames(CmMainData* cam) {
    return cmGlobal.param->rail_enter_frames;
}

s32 camRailThink(CmMainData* cam, u8 port) {
    CtrlParams prm;

    if (!cam->node->on_rail) {
        s32 n;
        camSwitchKind(cam, cam->u.k9.base_kind, NULL);
        n = cmGlobal.param->rail_exit_frames;
        if (n < 1) {
            camClearBlend(cam);
        } else {
            camStartFrameBlend(cam, n);
        }
        return 1;
    }
    if (!cam->cp->no_input && gmIsTitleMode() == 0) {
        CmMainParam* t = cmGlobal.param;
        prm.scale = 0.017453292f * t->rail_ctrl_yaw_max;
        prm.min = t->rail_zoom_dist_min;
        prm.max = t->rail_zoom_dist_max;
        prm.out = t->rail_zoom_height_max;
        camUpdateStickOffset(cam, port, &prm);
        return 0;
    }
    return 0;
}

#define P (cmGlobal.param)

static void camRailUpdateGoalOnRail(CmMainData* obj, s32 reset) {
    CmCam* src = obj->node;
    CmGlobal* pd;
    f32 rate;
    f32 t;
    f32 scale;
    f32 ang;
    f32 w;
    Vec3 dir0;
    Vec3 d;
    Vec3 fwd;
    Vec3 sd;
    Vec3 p;
    Vec3 tan;
    Vec3 c;
    Vec3 q;
    Vec3 dir1;
    Vec3 nrm;
    Vec3 up;
    Vec3 p0;
    Vec3 p1;
    Vec3 ax;

    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    dir0 = src->up;
    if (src->on_rail) {
        if (obj->cp->maindata == obj) {
            obj->u.k9.id = src->rail_id;
            obj->u.k9.rail_t = src->rail_t;
        }
        rate = grGetRailLength(obj->u.k9.id);
        t = obj->u.k9.rail_t + P->rail_lookahead / rate;
        if (t > 1.0f) {
            grGetRailPoint(obj->u.k9.id, obj->u.k9.rail_t, &p0, &tan, &nrm);
            grGetRailPoint(obj->u.k9.id, 1.0f, &p1, &tan, &nrm);
            t = rate * (t - 1.0f);
            p1.x += tan.x * t;
            p1.y += tan.y * t;
            p1.z += tan.z * t;
        } else if (t < 0.0f) {
            grGetRailPoint(obj->u.k9.id, obj->u.k9.rail_t, &p0, &tan, &nrm);
            grGetRailPoint(obj->u.k9.id, 0.0f, &p1, &tan, &nrm);
            t = rate * t;
            p1.x += tan.x * t;
            p1.y += tan.y * t;
            p1.z += tan.z * t;
        } else {
            grGetRailPoint(obj->u.k9.id, obj->u.k9.rail_t, &p0, &tan, &nrm);
            grGetRailPoint(obj->u.k9.id, t, &p1, &tan, &nrm);
        }
        vecSubTo(&p1, &p0, &fwd);
        obj->u.k9.rail_up = dir0;
        scale = 1.0f;
    } else if (src->rail_id != -1) {
        grGetRailPoint(obj->u.k9.id, 1.0f, &p, &tan, &nrm);
        fwd = tan;
        scale = P->rail_lookahead;
        dir0 = obj->u.k9.rail_up;
    } else {
        fwd = src->front;
        nrm = src->up;
        scale = P->rail_lookahead;
        dir0 = obj->u.k9.rail_up;
    }
    p = src->pos;
    p.x += fwd.x * scale;
    p.y += fwd.y * scale;
    p.z += fwd.z * scale;
    obj->goal_param.interest = p;
    p = src->pos;
    dir1 = dir0;
    if (cmVec_Normalize(&fwd, &fwd) < 0.0001f) {
        fwd = src->front;
    }
    tan = src->front;
    vecCrossTo(&fwd, &tan, &c);
    if (cmVec_Normalize(&c, &c) > 0.0001f) {
        f32 a2 = lbvector_AngleBetween(&fwd, &tan);
        lbvector_RotateAboutAxis(&fwd, &c, a2 * P->rail_front_rate);
        cmVec_Normalize(&fwd, &fwd);
    }
    pd = &cmGlobal;
    scale = -pd->param->rail_eye_dist;
    p.x += fwd.x * scale;
    p.y += fwd.y * scale;
    p.z += fwd.z * scale;
    obj->goal_param.eye = p;
    vecSubTo(&obj->goal_param.eye, &src->pos, &d);
    ang = lbvector_AngleBetween(&d, &up);
    if (reset != 0) {
        obj->u.k9.angle = ang;
    } else {
        obj->u.k9.angle += pd->param->rail_angle_rate * (ang - obj->u.k9.angle);
        vecCrossTo(&up, &d, &ax);
        if (cmVec_Normalize(&ax, &ax) > 1e-05f) {
            ang = obj->u.k9.angle - ang;
            vecSubTo(&obj->goal_param.interest, &src->pos, &fwd);
            lbvector_RotateAboutAxis(&fwd, &ax, ang);
            obj->goal_param.interest.x = src->pos.x + fwd.x;
            obj->goal_param.interest.y = src->pos.y + fwd.y;
            obj->goal_param.interest.z = src->pos.z + fwd.z;
            vecSubTo(&obj->goal_param.eye, &src->pos, &fwd);
            lbvector_RotateAboutAxis(&fwd, &ax, ang);
            obj->goal_param.eye.x = src->pos.x + fwd.x;
            obj->goal_param.eye.y = src->pos.y + fwd.y;
            obj->goal_param.eye.z = src->pos.z + fwd.z;
        }
    }
    vecSubTo(&obj->goal_param.interest, &obj->goal_param.eye, &d);
    cmVec_Normalize(&d, &d);
    t = -vlInner(&nrm, &d);
    nrm.x += d.x * t;
    nrm.y += d.y * t;
    nrm.z += d.z * t;
    cmVec_Normalize(&nrm, &nrm);
    scale = pd->param->rail_interest_ofs;
    obj->goal_param.interest.x += nrm.x * scale;
    obj->goal_param.interest.y += nrm.y * scale;
    obj->goal_param.interest.z += nrm.z * scale;
    t = -vlInner(&dir1, &d);
    dir1.x += d.x * t;
    dir1.y += d.y * t;
    dir1.z += d.z * t;
    cmVec_Normalize(&dir1, &dir1);
    scale = pd->param->rail_eye_ofs;
    obj->goal_param.eye.x += dir1.x * scale;
    obj->goal_param.eye.y += dir1.y * scale;
    obj->goal_param.eye.z += dir1.z * scale;
    grGetGravity(&src->pos, &sd);
    sd.x = -sd.x;
    sd.y = -sd.y;
    sd.z = -sd.z;
    t = -vlInner(&sd, &d);
    sd.x += d.x * t;
    sd.y += d.y * t;
    sd.z += d.z * t;
    if (cmVec_Normalize(&sd, &sd) > 0.0001f) {
        t = -vlInner(&dir0, &d);
        q.x = dir0.x + d.x * t;
        q.y = dir0.y + d.y * t;
        q.z = dir0.z + d.z * t;
        if (cmVec_Normalize(&q, &q) > 0.0001f) {
            f32 a = lbvector_AngleBetween(&sd, &q);
            f32 lim = 0.017453292f * pd->param->rail_up_tilt_peak_angle;
            if (a > lim) {
                f32 mx = 0.017453292f * pd->param->rail_up_tilt_max;
                w = mx * (1.0 - (a - lim) / (3.141592653589793 - lim));
                w = w < 0.0f ? 0.0f : w > mx ? mx : w;
            } else {
                f32 k = 0.017453292f * pd->param->rail_up_tilt_max;
                w = k * a / lim;
            }
            vecCrossTo(&sd, &q, &c);
            if (cmVec_Normalize(&c, &c) > 0.0001f) {
                q = sd;
                lbvector_RotateAboutAxis(&q, &c, w);
                if (cmVec_Normalize(&q, &q) < 0.0001f) {
                    q = dir0;
                }
            } else if (w > 1.5707963267948966) {
                q.x = -q.x;
                q.y = -q.y;
                q.z = -q.z;
            }
        } else {
            q = src->front;
        }
    } else {
        q = dir0;
    }
    ang = lbvector_AngleBetween(&obj->u.k9.up, &q);
    vecCrossTo(&obj->u.k9.up, &q, &c);
    if (cmVec_Normalize(&c, &c) > 0.0001f) {
        lbvector_RotateAboutAxis(&obj->u.k9.up, &c, ang * pd->param->rail_up_rate);
        if (cmVec_Normalize(&obj->u.k9.up, &obj->u.k9.up) < 0.0001f) {
            obj->u.k9.up = q;
        }
    }
    obj->goal_param.up = obj->u.k9.up;
    obj->goal_param.fov = pd->param->rail_fov;
}

static void camRailUpdateGoalOnCourse(CmMainData* obj, s32 reset) {
    CmCam* src = obj->node;
    CmGlobal* pd;
    HSD_Spline* spl;
    f32 k;
    f32 len;
    Vec3 c;
    Vec3 p;
    Vec3 t;
    Vec3 dir;
    Vec3 a;
    Vec3 b;
    CoursePos info;

    grGetGravity(&src->pos, &dir);
    pd = &cmGlobal;
    dir.x = -dir.x;
    dir.y = -dir.y;
    dir.z = -dir.z;
    p = src->pos;
    k = pd->param->rail_course_interest_height;
    p.x += dir.x * k;
    p.y += dir.y * k;
    p.z += dir.z * k;
    a = p;
    plGetCoursePos(src->player, &info);
    spl = grGetConnectSpline(info.id);
    splArcLengthTangent(&t, spl, info.t);
    if (cmVec_Normalize(&t, &t) < 0.0001f) {
        t = src->front;
    }
    vecCrossTo(&obj->u.k9.course_dir, &t, &c);
    if (cmVec_Normalize(&c, &c) > 0.0001f) {
        f32 ang = lbvector_AngleBetween(&obj->u.k9.course_dir, &t);
        lbvector_RotateAboutAxis(&obj->u.k9.course_dir, &c, ang * pd->param->rail_course_turn_rate);
        if (cmVec_Normalize(&obj->u.k9.course_dir, &obj->u.k9.course_dir) < 0.0001f) {
            obj->u.k9.course_dir = t;
        }
        t = obj->u.k9.course_dir;
    }
    {
        CmMainParam* prm = pd->param;
    p = src->pos;
    k = -prm->rail_course_eye_dist;
    p.x += t.x * k;
    p.y += t.y * k;
    p.z += t.z * k;
    k = prm->rail_course_eye_height;
    p.x += dir.x * k;
    p.y += dir.y * k;
    p.z += dir.z * k;
    }
    b = p;
    splArcLengthPoint(&p, spl, info.t);
    vecSubTo(&p, &src->pos, &c);
    len = cmVec_Normalize(&c, &c);
    if (len > pd->param->rail_course_spline_dist_max) {
        len = pd->param->rail_course_spline_dist_max;
    }
    a.x += c.x * len;
    a.y += c.y * len;
    a.z += c.z * len;
    b.x += c.x * len;
    b.y += c.y * len;
    b.z += c.z * len;
    obj->goal_param.interest = a;
    obj->goal_param.eye = b;
    obj->goal_param.up = dir;
    obj->goal_param.fov = pd->param->rail_course_fov;
}

void camRailUpdateGoal(CmMainData* obj, s32 reset) {
    if (grIsRailCamOnCourse(obj->u.k9.id) != 0) {
        camRailUpdateGoalOnCourse(obj, reset);
        return;
    }
    camRailUpdateGoalOnRail(obj, reset);
}

#define LERP(a, b, k) ((a) += (k) * ((b) - (a)))

void camRailUpdateView(CmMainData* obj) {
    Vec3 buf;
    f32 k1;
    f32 k0;

    if (grIsRailCamOnCourse(obj->u.k9.id) != 0) {
        LERP(obj->kind_param.interest.x, obj->goal_param.interest.x, cmGlobal.param->rail_course_interest_rate);
        LERP(obj->kind_param.interest.y, obj->goal_param.interest.y, cmGlobal.param->rail_course_interest_rate);
        LERP(obj->kind_param.interest.z, obj->goal_param.interest.z, cmGlobal.param->rail_course_interest_rate);
        LERP(obj->kind_param.eye.x, obj->goal_param.eye.x, cmGlobal.param->rail_course_eye_rate);
        LERP(obj->kind_param.eye.y, obj->goal_param.eye.y, cmGlobal.param->rail_course_eye_rate);
        LERP(obj->kind_param.eye.z, obj->goal_param.eye.z, cmGlobal.param->rail_course_eye_rate);
        LERP(obj->kind_param.up.x, obj->goal_param.up.x, cmGlobal.param->rail_course_up_rate);
        LERP(obj->kind_param.up.y, obj->goal_param.up.y, cmGlobal.param->rail_course_up_rate);
        LERP(obj->kind_param.up.z, obj->goal_param.up.z, cmGlobal.param->rail_course_up_rate);
        obj->kind_param.fov = obj->goal_param.fov;
    } else {
        if (obj->u.k9.id != -1 && grIsRapidRiverRail(obj->u.k9.id) != 0) {
            k0 = cmGlobal.param->rail_interest_rate;
            k1 = cmGlobal.param->rail_eye_rate;
        } else {
            k0 = 0.7f;
            k1 = cmGlobal.param->rail_eye_rate;
        }
        LERP(obj->kind_param.interest.x, obj->goal_param.interest.x, k0);
        LERP(obj->kind_param.interest.y, obj->goal_param.interest.y, k0);
        LERP(obj->kind_param.interest.z, obj->goal_param.interest.z, k0);
        LERP(obj->kind_param.eye.x, obj->goal_param.eye.x, k1);
        LERP(obj->kind_param.eye.y, obj->goal_param.eye.y, k1);
        LERP(obj->kind_param.eye.z, obj->goal_param.eye.z, k1);
        LERP(obj->kind_param.up.x, obj->goal_param.up.x, 0.9f);
        LERP(obj->kind_param.up.y, obj->goal_param.up.y, 0.9f);
        LERP(obj->kind_param.up.z, obj->goal_param.up.z, 0.9f);
        obj->kind_param.fov = obj->goal_param.fov;
    }
    camCalcListenerPos(&obj->kind_param.interest, &obj->node->pos, &buf);
    camSetListenerPos(obj, &buf);
}

void camRailInit(CmMainData* obj, s32* arg) {
    CmCam* src = obj->node;
    Vec3 v;
    grGetGravity(&src->pos, &v);
    v.x = -v.x;
    v.y = -v.y;
    v.z = -v.z;
    obj->u.k9.base_kind = *arg;
    obj->u.k9.id = src->rail_id;
    obj->u.k9.rail_t = src->rail_t;
    obj->u.k9.up = v;
    obj->u.k9.course_dir = src->front;
    obj->u.k9.rail_up = src->up;
    obj->offset.dist = camGetSavedOffsetDist(obj);
    obj->eye_coll = 1;
    camSetEyeHitsEnabled(&obj->cp->eye_hits, 1);
    obj->sphere_pullback = 1;
}

void camRailDestroy(CmMainData* cam) {
}
