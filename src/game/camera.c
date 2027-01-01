#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/gxcolor.h"
#include "dolphin/mtx.h"
#include "dolphin/os/OSError.h"
#include "msl/string.h"
#include "msl/runtime.h"
#include "sysdolphin/baselib/objalloc.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/controller.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/wobj.h"
#include "sysdolphin/baselib/gobjgxlink.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/displayfunc.h"
#include "game/camera.h"
#include "game/cmglobal.h"
#include "game/cmlib.h"
#include "game/lbcamera.h"
#include "game/cmwork.h"
#include "game/lbvector.h"
#include "game/grlib.h"
#include "game/simpleshadow.h"
#include "game/gmglobal.h"
#include "game/dbcamera.h"
#include "game/lbquake.h"
#include "game/cmreplay.h"
#include "game/plwork.h"

s32 camHasLeaveSubjectiveInput(s32 buttons) {
    return (buttons & 0xC00) != 0;
}

CmGlobal cmGlobal;

/* the camera CObj's descriptor (camCreate loads it with lbcamera_LoadDescUpdateAspect): eye / interest WObjs, up vector */
HSD_WObjDesc camCObjEyeDesc = { NULL, { 0.0F, 40.241424560546875F, 300.2409973144531F }, NULL };
HSD_WObjDesc camCObjInterestDesc = { NULL, { 0.0F, 10.0F, 0.0F }, NULL };
struct {
    Vec3 up;
    HSD_CameraDescPerspective desc;
} camCObjDesc = {
    { 0.0F, 1.0F, 0.0F },
    {
        NULL, 1, PROJ_PERSPECTIVE, { 0, 640, 0, 480 }, { 0, 640, 0, 480 },
        &camCObjEyeDesc, &camCObjInterestDesc, 0.0F, &camCObjDesc.up,
        0.05000000074505806F, 32768.0F, 30.0F, 1.2553750276565552F,
    },
};
CmKindDesc cmKindDescTable[12] = {
    { (void*)1, (void (*)(CmMainData*, void*))fn_camFixedInit, fn_camFixedThink, fn_camFixedUpdateGoal, fn_camFixedUpdateView, fn_camFixedDestroy },
    { (void*)1, camObjectiveInit, camObjectiveThink, camObjectiveUpdateGoal, camObjectiveUpdateView, camObjectiveDestroy },
    { (void*)1, camSubjectiveInit, camSubjectiveThink, camSubjectiveUpdateGoal, camSubjectiveUpdateView, camSubjectiveDestroy },
    { (void*)0, (void (*)(CmMainData*, void*))camReplayInit, camReplayThink, camReplayUpdateGoal, camReplayUpdateView, camReplayDestroy },
    { (void*)1, (void (*)(CmMainData*, void*))camAnimInit, camAnimThink, camAnimUpdateGoal, camAnimUpdateView, camAnimDestroy },
    { (void*)1, (void (*)(CmMainData*, void*))camJumpInit, camJumpThink, camJumpUpdateGoal, camJumpUpdateView, camJumpDestroy },
    { (void*)1, (void (*)(CmMainData*, void*))camOnFootInit, camOnFootThink, camOnFootUpdateGoal, camOnFootUpdateView, camOnFootDestroy },
    { (void*)1, (void (*)(CmMainData*, void*))camGondolaInit, camGondolaThink, camGondolaUpdateGoal, camGondolaUpdateView, camGondolaDestroy },
    { (void*)1, (void (*)(CmMainData*, void*))camCannonInit, camCannonThink, camCannonUpdateGoal, camCannonUpdateView, camCannonDestroy },
    { (void*)1, (void (*)(CmMainData*, void*))camRailInit, camRailThink, camRailUpdateGoal, camRailUpdateView, camRailDestroy },
    { (void*)1, camFallDeathInit, camFallDeathThink, camFallDeathUpdateGoal, camFallDeathUpdateView, camFallDeathDestroy },
    { (void*)1, (void (*)(CmMainData*, void*))camFollowInit, camFollowThink, camFollowUpdateGoal, camFollowUpdateView, camFollowDestroy },
};

static inline void initAlloc(HSD_ObjAllocData* data, u32 size, u32 limit)
{
    HSD_ObjAllocInit(data, size, 4);
    HSD_ObjAllocSetNumLimit(data, limit);
    HSD_ObjAllocEnableNumLimit(data);
}

void camInit(void) {
    HSD_ObjAllocData* d0;
    HSD_ObjAllocData* d3;
    HSD_ObjAllocData* d2;
    HSD_ObjAllocData* d1;
    u32 i;
    u32 j;

    d0 = &cmGlobal.alloc0;
    initAlloc(d0, 0x118, 0x20);
    d1 = &cmGlobal.alloc1;
    initAlloc(d1, 0x118, 0x20);
    d2 = &cmGlobal.alloc2;
    initAlloc(d2, 0xE8, 0x20);
    d3 = &cmGlobal.alloc3;
    initAlloc(d3, 0x488, 0xE0);
    cmGlobal.color.r = 0;
    cmGlobal.color.g = 0;
    cmGlobal.color.b = 0;
    cmGlobal.color.a = 0xFF;
    fn_800BC3DC();
    cmLoadCommon();
    for (i = 0; i < 0x20; i++) {
        cmGlobal.gobj[i] = NULL;
    }
    for (j = 0; j < 4; j++) {
        for (i = 0; i < 8; i++) {
            (&cmGlobal.cobj[j * 8])[i] = NULL;
        }
    }
    for (j = 0; j < 4; j++) {
        for (i = 0; i < 8; i++) {
            (&cmGlobal.inactive_cobj[j * 8])[i] = NULL;
        }
    }
    cmGlobal.list = NULL;
    for (i = 0; i < 10; i++) {
        cmGlobal.saved_offset_dist[i] = 0.0f;
    }
    camCreateProcs();
}

typedef struct Save {
    u8 flag : 1;
    HSD_CObj* ptr;
    HSD_CObj copy;
} Save;

extern HSD_GObj* hsdGObj_current_gx;

/* displayfunc.h has the definition's u8 alpha; this caller passes the s32 without a clrlwi */

static inline f32 lerp(f32 a, f32 b, f32 t) {
    return t * (b - a) + a;
}

static inline f32 getFog(f32 d) {
    CmMainParam* p = cmGlobal.param;
    f32 d0, d1, d2, d3;
    d0 = 0.017453292f * p->angle[0];
    if (d < d0) {
        return p->value[0];
    }
    d1 = 0.017453292f * p->angle[1];
    if (d < d1) {
        return lerp(p->value[0], p->value[1], (d - d0) / (d1 - d0));
    }
    d2 = 0.017453292f * p->angle[2];
    if (d < d2) {
        return lerp(p->value[1], p->value[2], (d - d1) / (d2 - d1));
    }
    d3 = 0.017453292f * p->angle[3];
    if (d < d3) {
        return lerp(p->value[2], p->value[3], (d - d2) / (d3 - d2));
    }
    return p->value[3];
}

Save camCObjBackup;

static inline HSD_CObj* setupCObj(HSD_GObj* gobj) {
    CmCamera* ud = gobj->user_data;
    HSD_CObj* cobj = gobj->hsd_obj;
    HSD_GObj* e;
    HSD_CObj* dst;

    if (ud != NULL && ud->render_camera != -1) {
        e = cmGetGObj(ud->render_camera);
        dst = e->hsd_obj;
        camCObjBackup.copy = *dst;
        *dst = *cobj;
        cobj = dst;
        camCObjBackup.ptr = dst;
        camCObjBackup.flag = 1;
        hsdGObj_current_gx = e;
    } else {
        camCObjBackup.flag = 0;
    }
    return cobj;
}

static inline void restoreCObj(void) {
    if (camCObjBackup.flag) {
        *camCObjBackup.ptr = camCObjBackup.copy;
        camCObjBackup.flag = 0;
    }
}

void camRender(HSD_GObj* gobj, u32 pass) {
    Vec3 eye;
    Vec3 eye_vec;
    Vec3 eye_pos;
    Vec3 gravity;
    HSD_CObj* cobj;

    cobj = gobj->hsd_obj;
    if (camIsActive(((CmCamera*)gobj->user_data)->number) != 0 && (s32)HSD_CObjSetCurrent(setupCObj(gobj)) != 0) {
        HSD_CObjGetEyePosition(cobj, &eye);
        HSD_SetEraseColor(cmGlobal.color.r,
                             cmGlobal.color.g,
                             cmGlobal.color.b, SimpleShadow_GetEraseAlphaAt(&eye));
        HSD_CObjEraseScreen(cobj, 1, 1, 1);
        lbcamera_SetPVParam(cobj);
        gobj->gxlink_prios = 0xE60;
        GObj_RenderGXLinks(gobj, 8);
        gobj->gxlink_prios = 0x1F0400FFFFULL;
        HSD_CObjGetEyePosition(cobj, &eye_pos);
        grGetGravity(&eye_pos, &gravity);
        HSD_CObjGetEyeVector(cobj, &eye_vec);
        grSetFogEndScale(getFog(lbvector_AngleBetween(&gravity, &eye_vec)));
        GObj_RenderGXLinks(gobj, 7);
        grSetFogEndScale(1.0f);
        restoreCObj();
        HSD_CObjEndCurrent();
    }
}

void camAnimRender(HSD_GObj* gobj, u32 pass) {
    Vec3 eye;
    Vec3 eye_vec;
    Vec3 eye_pos;
    Vec3 gravity;
    HSD_CObj* cobj;

    HSD_CObj* c2 = gobj->hsd_obj;
    if (camIsActive(((CmCamera*)gobj->user_data)->number) != 0 && (s32)HSD_CObjSetCurrent(cobj = c2) != 0) {
        HSD_CObjGetEyePosition(cobj, &eye);
        HSD_SetEraseColor(cmGlobal.color.r,
                             cmGlobal.color.g,
                             cmGlobal.color.b, SimpleShadow_GetEraseAlphaAt(&eye));
        HSD_CObjEraseScreen(cobj, 1, 1, 1);
        lbcamera_SetPVParam(cobj);
        HSD_CObjGetEyePosition(cobj, &eye_pos);
        grGetGravity(&eye_pos, &gravity);
        HSD_CObjGetEyeVector(cobj, &eye_vec);
        grSetFogEndScale(getFog(lbvector_AngleBetween(&gravity, &eye_vec)));
        gobj->gxlink_prios = 0x04000E60;
        GObj_RenderGXLinks(gobj, 8);
        gobj->gxlink_prios = 0x1F0000FFFFULL;
        GObj_RenderGXLinks(gobj, 7);
        HSD_CObjEraseScreen(cobj, 0, 1, 1);
        gobj->gxlink_prios = 0x04000000;
        GObj_RenderGXLinks(gobj, 7);
        grSetFogEndScale(1.0f);
        HSD_CObjEndCurrent();
    }
}

void camSetCObjParam(HSD_CObj* cobj, CmCameraParam* d) {
    if (d != NULL) {
        HSD_CObjSetInterest(cobj, &d->interest);
        HSD_CObjSetEyePosition(cobj, &d->eye);
        HSD_CObjSetUpVector(cobj, &d->up);
        HSD_CObjSetFov(cobj, d->fov);
    }
}

void camLeaveSubjective(struct CmMainData* cam) {
    camSwitchKind(cam, 1, 0);
    camStartFrameBlend(cam, 0x1E);
}

inline f32 cmVec_Dot(Vec3* a, Vec3* b) {
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

static inline void cross(Vec3* a, Vec3* b, Vec3* out) {
    Vec3 t;
    t.x = a->y * b->z - a->z * b->y;
    t.y = a->z * b->x - a->x * b->z;
    t.z = a->x * b->y - a->y * b->x;
    *out = t;
}

void camGetNodeBasis(CmCam* cam, Vec3* outB, Vec3* up, Vec3* outA) {
    Vec3 tmp;
    f32 d;

    up->x = 0.0f;
    up->y = 1.0f;
    up->z = 0.0f;
    d = -cmVec_Dot(&cam->front, up);
    tmp.x = up->x * d + cam->front.x;
    tmp.y = up->y * d + cam->front.y;
    tmp.z = up->z * d + cam->front.z;
    if (cmVec_Normalize(&tmp, &tmp) < 0.0001f) {
        d = -cmVec_Dot(&cam->front, up);
        tmp.x = up->x * d + cam->up.x;
        tmp.y = up->y * d + cam->up.y;
        tmp.z = up->z * d + cam->up.z;
        if (cmVec_Normalize(&tmp, &tmp) > 0.0001f) {
            tmp.x = -tmp.x;
            tmp.y = -tmp.y;
            tmp.z = -tmp.z;
        } else {
            tmp.x = 0.0f;
            tmp.y = 0.0f;
            tmp.z = -1.0f;
        }
    }
    cross(up, &tmp, outA);
    if (cmVec_Normalize(outA, outA) < 0.0001f) {
        outA->x = -1.0f;
        outA->y = 0.0f;
        outA->z = 0.0f;
    }
    cross(outA, up, &tmp);
    if (cmVec_Normalize(&tmp, &tmp) < 0.0001f) {
        tmp.x = 0.0f;
        tmp.y = 0.0f;
        tmp.z = -1.0f;
    }
    *outB = tmp;
}

static inline void addScaled(Vec3* dst, Vec3* v, f32 k) {
    dst->x = v->x * k + dst->x;
    dst->y = v->y * k + dst->y;
    dst->z = v->z * k + dst->z;
}

static inline void vecCross(Vec3* a, Vec3* b, Vec3* out) {
    Vec3 t;
    t.x = a->y * b->z - a->z * b->y;
    t.y = a->z * b->x - a->x * b->z;
    t.z = a->x * b->y - a->y * b->x;
    *out = t;
}

#define vlAbs(v) PSVECMag(v)

#define Epsilon 1e-05f

static inline Vec3 vecCrossRet(Vec3* a, Vec3* b)
{
    Vec3 r;
    r.x = a->y * b->z - a->z * b->y;
    r.y = a->z * b->x - a->x * b->z;
    r.z = a->x * b->y - a->y * b->x;
    return r;
}

static inline s32 blendEye(CmMainData* o, CmCameraParam* tg, CmCameraParam* src, f32 t) {
    s32 r = 1;
    Vec3 d;
    d.x = tg->eye.x - src->eye.x;
    d.y = tg->eye.y - src->eye.y;
    d.z = tg->eye.z - src->eye.z;
    if (PSVECMag(&d) > 0.0001f) {
        r = 0;
        d.x *= t;
        d.y *= t;
        d.z *= t;
        o->blend.param.eye.x = src->eye.x + d.x;
        o->blend.param.eye.y = src->eye.y + d.y;
        o->blend.param.eye.z = src->eye.z + d.z;
    } else {
        o->blend.param.eye = tg->eye;
    }
    return r;
}

static inline s32 blendInterest(CmMainData* o, CmCameraParam* tg, CmCameraParam* src, f32 t) {
    s32 r = 1;
    Vec3 d;
    d.x = tg->interest.x - src->interest.x;
    d.y = tg->interest.y - src->interest.y;
    d.z = tg->interest.z - src->interest.z;
    if (PSVECMag(&d) > 0.0001f) {
        r = 0;
        d.x *= t;
        d.y *= t;
        d.z *= t;
        o->blend.param.interest.x = src->interest.x + d.x;
        o->blend.param.interest.y = src->interest.y + d.y;
        o->blend.param.interest.z = src->interest.z + d.z;
    } else {
        o->blend.param.interest = tg->interest;
    }
    return r;
}

static inline f32 __ir1_p0(f32 v) { return v; }
static inline s32 blendUp(CmMainData* o, CmCameraParam* tg, CmCameraParam* src, f32 t) {
    s32 r = 1;
    Vec3 ax;
    vecCross(&src->up, &tg->up, &ax);
    if (PSVECMag(&ax) > 0.0001f) {
        f32 ang;
        lbvector_NormalizeWithAxisFallback(&ax, &ax);
        ang = lbvector_AngleBetween(&src->up, &tg->up) * __ir1_p0(t);
        o->blend.param.up = src->up;
        lbvector_RotateAboutAxis(&o->blend.param.up, &ax, ang);
        lbvector_NormalizeWithAxisFallback(&o->blend.param.up, &o->blend.param.up);
        r = 0;
    } else {
        o->blend.param.up = tg->up;
    }
    return r;
}

static inline s32 blendFov(CmMainData* o, CmCameraParam* tg, CmCameraParam* src, f32 t) {
    s32 r = 1;
    f32 d = t * (tg->fov - src->fov);
    f32 ad;
    if (d < 0.0f) {
        ad = -d;
    } else {
        ad = d;
    }
    if (ad > 0.0001f) {
        r = 0;
        o->blend.param.fov = d + src->fov;
    } else {
        o->blend.param.fov = tg->fov;
    }
    return r;
}

s32 camUpdateBlend(CmMainData* o) {
    s32 ret;
    CmCameraParam* src;
    CmCameraParam* tg;
    f32 dt;
    f32 ds;
    f32 t;

    ret = 1;
    tg = &o->coll_param;
    if (o->blend.next != NULL) {
        src = &o->blend.next->blend.param;
    } else {
        if (o->blend.state != 0 && o->blend.state != 7) {
            o->blend.param = *tg;
            return 1;
        }
        src = NULL;
    }
    if (o->blend.timer == 1) {
        dt = PSVECDistance(&tg->eye, &tg->interest);
        ds = PSVECDistance(&src->eye, &src->interest);
    }
    switch (o->blend.state) {
    case 0:
        o->blend.param = *tg;
        break;
    case 1:
        o->blend.step++;
        if (o->blend.step < o->blend.steps) {
            t = (f32)o->blend.step / (f32)o->blend.steps;
            if (o->blend.steps > 25) {
                t *= t;
            }
            blendEye(o, tg, src, t);
            blendInterest(o, tg, src, t);
            blendUp(o, tg, src, t);
            blendFov(o, tg, src, t);
            ret = 0;
        } else {
            o->blend.param = *tg;
        }
        break;
    case 2:
        { f32 d = 1.0f - o->blend.ease.t; o->blend.ease.t += d * o->blend.ease.rate; }
        t = o->blend.ease.t;
        ret &= blendEye(o, tg, src, t);
        ret &= blendInterest(o, tg, src, t);
        ret &= blendUp(o, tg, src, t);
        ret &= blendFov(o, tg, src, t);
        if (t < 0.999f) {
            ret = 0;
        }
        break;
    case 3:
        { f32 d = 1.0f - o->blend.ease.t; o->blend.ease.t += d * o->blend.ease.rate; }
        t = o->blend.ease.t * o->blend.ease.t;
        ret &= blendEye(o, tg, src, t);
        ret &= blendInterest(o, tg, src, t);
        ret &= blendUp(o, tg, src, t);
        ret &= blendFov(o, tg, src, t);
        if (t < 0.999f) {
            ret = 0;
        }
        break;
    case 6:
        blendEye(o, tg, src, o->blend.split.eye);
        blendInterest(o, tg, src, o->blend.split.interest);
        blendUp(o, tg, src, o->blend.split.up);
        blendFov(o, tg, src, o->blend.split.fov);
        ret = 0;
        break;
    case 7:
        if (o->node != NULL) {
            Vec3 v1, v2, v3;
            camGetNodeBasis(o->node, &v1, &v2, &v3);
            o->blend.param.eye = o->node->pos;
            addScaled(&o->blend.param.eye, &v1, o->blend.hold_eye.x);
            addScaled(&o->blend.param.eye, &v2, o->blend.hold_eye.y);
            addScaled(&o->blend.param.eye, &v3, o->blend.hold_eye.z);
            o->blend.param.interest = o->node->pos;
            addScaled(&o->blend.param.interest, &v1, o->blend.hold_interest.x);
            addScaled(&o->blend.param.interest, &v2, o->blend.hold_interest.y);
            addScaled(&o->blend.param.interest, &v3, o->blend.hold_interest.z);
            o->blend.param.up = o->blend.hold.up;
            o->blend.param.fov = o->blend.hold.fov;
        } else {
            o->blend.param = o->blend.hold;
        }
        ret = 0;
        break;
    }
    if (o->blend.timer == 1) {
        Vec3 d;
        f32 len;
        d.x = o->blend.param.eye.x - o->blend.param.interest.x;
        d.y = o->blend.param.eye.y - o->blend.param.interest.y;
        d.z = o->blend.param.eye.z - o->blend.param.interest.z;
        len = PSVECMag(&d);
        if (dt > len && len < ds && len > 0.0001f) {
            lbvector_NormalizeWithAxisFallback(&d, &d);
            ret = 0;
            d.x *= ds;
            d.y *= ds;
            d.z *= ds;
            o->blend.param.eye.x = d.x + o->blend.param.interest.x;
            o->blend.param.eye.y = d.y + o->blend.param.interest.y;
            o->blend.param.eye.z = d.z + o->blend.param.interest.z;
        }
    }
    {
        Vec3 e;
        f32 len;
        e.x = o->blend.param.interest.x - o->blend.param.eye.x;
        e.y = o->blend.param.interest.y - o->blend.param.eye.y;
        e.z = o->blend.param.interest.z - o->blend.param.eye.z;
        len = PSVECMag(&e);
        if (len < 1e-05f) {
            o->blend.param.interest.x += 0.5f;
            o->blend.param.eye.x -= 0.5f;
        } else if (len < 0.5f) {
            Vec3 n;
            f32 k;
            f32 km;
            n.x = -e.z;
            n.y = e.x;
            n.z = e.y;
            cmVec_Normalize(&n, &n);
            k = 0.5f;
            km = -0.5f;
            o->blend.param.interest.x = n.x * k + o->blend.param.interest.x;
            o->blend.param.interest.y = n.y * k + o->blend.param.interest.y;
            o->blend.param.interest.z = n.z * k + o->blend.param.interest.z;
            o->blend.param.eye.x = n.x * km + o->blend.param.eye.x;
            o->blend.param.eye.y = n.y * km + o->blend.param.eye.y;
            o->blend.param.eye.z = n.z * km + o->blend.param.eye.z;
        }
    }
    if (ret != 0) {
        o->blend.state = 0;
        if (o->blend.next != NULL) {
            camFreeData(o->blend.next);
            o->blend.next = NULL;
        }
    }
    return ret;
}

char String__Warning_cam_eyevec_is_0[0x24] = "%s:%d: Warning! cam eyevec is 0\n";
char String__camera_c[] = "camera.c";
char String__Warning_cam_param_up_eq_eyeatvec[0x4C] = "%s:%d: Warning! cam param up == eyeatvec .\n up=(%f,%f,%f) vec=(%f,%f,%f)\n";
char String__vlAbs_param_up_Epsilon[] = "vlAbs(&param->up)>Epsilon";
char String__cp_maindata[] = "cp->maindata";

static void camUpdateBlendDone(CmMainData* cam) {
    cam->blend.done = camUpdateBlend(cam);
}

static inline f32 absf(f32 x) {
    if (x < 0.0f) {
        x = -x;
    }
    return x;
}
#define MISS()                                                          \
    {                                                                   \
        f32 k = -0.4f;                                                  \
        out->x = dir.x * k + p20.x;                                     \
        out->y = dir.y * k + p20.y;                                     \
        out->z = dir.z * k + p20.z;                                     \
    }
#define SLIDE()                                                         \
    {                                                                   \
        f32 k = 0.15f;                                                  \
        out->x = v38.x * k + n44.x;                                     \
        out->y = v38.y * k + n44.y;                                     \
        out->z = v38.z * k + n44.z;                                     \
    }
#define BACK()                                                          \
    t = -(0.4f - rem);                          \
    out->x = dir.x * t + p14.x;                                         \
    out->y = dir.y * t + p14.y;                                         \
    out->z = dir.z * t + p14.z

static s32 camCollideEyeWall(CmMainData* o, Vec3* a, Vec3* b, Vec3* out) {
    Vec3 n44;
    Vec3 v38;
    Vec3 dir;
    Vec3 p20;
    Vec3 p14;
    Vec3 v8;
    s32 ret = 0;
    s32 idx;
    s32 ok;
    f32 rem;
    f32 hit;
    f32 nd;
    f32 t;
    f32 vy;
    f32 vz;
    f32 vy2;
    f32 vz2;
    f32 vy3;
    f32 vz3;

    dir.x = b->x - a->x;
    dir.y = b->y - a->y;
    dir.z = b->z - a->z;
    rem = 0.4f + cmVec_Normalize(&dir, &dir);
    p20.x = dir.x * rem + a->x;
    p20.y = dir.y * rem + a->y;
    p20.z = dir.z * rem + a->z;
    p14 = *a;
    idx = fn_EnvColl_RaycastAnyTagged(&p14, &p20, &n44);
    if (idx != -1) {
        if (o->wall_valid) {
            grGetFaceNormal(idx, &v8);
            if (absf(o->wall_normal.x - v8.x) >= 0.0001f || absf(o->wall_normal.y - v8.y) >= 0.0001f || absf(o->wall_normal.z - v8.z) >= 0.0001f) {
                ok = 0;
            } else if (absf(o->wall_d - (v8.x * n44.x + v8.y * n44.y + v8.z * n44.z)) >= 0.0001f) {
                ok = 0;
            } else {
                ok = 1;
            }
        } else {
            ok = 0;
        }
        if (ok) {
            f32 k = 0.15f;
            ret = 1;
            n44.x = dir.x * k + n44.x;
            n44.y = dir.y * k + n44.y;
            n44.z = dir.z * k + n44.z;
            idx = fn_EnvColl_RaycastAnyTagged(&n44, &p20, &n44);
            if (idx == -1) {
                goto miss0;
            }
        }
        hit = PSVECDistance(&p14, &n44);
        if (hit < 0.4f) {
            *out = *b;
        } else {
            grGetFaceNormal(idx, &v38);
            nd = dir.x * v38.x + dir.y * (vy = v38.y) + dir.z * (vz = v38.z);
            nd = -nd;
            if (nd < 1e-05f) {
                SLIDE();
            } else {
                t = hit - 0.15f / nd;
                rem -= t;
                p14.x = dir.x * t + p14.x;
                p14.y = dir.y * t + p14.y;
                p14.z = dir.z * t + p14.z;
                if (rem < 0.4f) {
                    BACK();
                } else {
                    dir.x = v38.x * nd + dir.x;
                    dir.y = vy * nd + dir.y;
                    dir.z = vz * nd + dir.z;
                    if (cmVec_Normalize(&dir, &dir) < 1e-05f) {
                        *out = p14;
                    } else {
                        p20.x = dir.x * rem + p14.x;
                        p20.y = dir.y * rem + p14.y;
                        p20.z = dir.z * rem + p14.z;
                        idx = fn_EnvColl_RaycastAnyTagged(&p14, &p20, &n44);
                        if (idx != -1) {
                            hit = PSVECDistance(&p14, &n44);
                            grGetFaceNormal(idx, &v38);
                            nd = dir.x * v38.x + dir.y * (vy2 = v38.y) + dir.z * (vz2 = v38.z);
            nd = -nd;
                            if (nd < 1e-05f) {
                                SLIDE();
                            } else {
                                t = hit - 0.15f / nd;
                                rem -= t;
                                p14.x = dir.x * t + p14.x;
                                p14.y = dir.y * t + p14.y;
                                p14.z = dir.z * t + p14.z;
                                if (rem < 0.4f) {
                                    BACK();
                                } else {
                                    dir.x = v38.x * nd + dir.x;
                                    dir.y = vy2 * nd + dir.y;
                                    dir.z = vz2 * nd + dir.z;
                                    if (cmVec_Normalize(&dir, &dir) < 1e-05f) {
                                        *out = p14;
                                    } else {
                                        p20.x = dir.x * rem + p14.x;
                                        p20.y = dir.y * rem + p14.y;
                                        p20.z = dir.z * rem + p14.z;
                                        idx = fn_EnvColl_RaycastAnyTagged(&p14, &p20, &n44);
                                        if (idx != -1) {
                                            hit = PSVECDistance(&p14, &n44);
                                            grGetFaceNormal(idx, &v38);
                                            nd = dir.x * v38.x + dir.y * (vy3 = v38.y) + dir.z * (vz3 = v38.z);
            nd = -nd;
                                            if (nd < 1e-05f) {
                                                SLIDE();
                                            } else {
                                                t = hit - 0.15f / nd;
                                                rem -= t;
                                                if (rem < 0.4f) {
                                                    BACK();
                                                } else {
                                                    out->x = dir.x * t + p14.x;
                                                    out->y = dir.y * t + p14.y;
                                                    out->z = dir.z * t + p14.z;
                                                }
                                            }
                                        } else {
                                            MISS();
                                        }
                                    }
                                }
                            }
                        } else {
                            MISS();
                        }
                    }
                }
            }
        }
    } else {
miss0:
        MISS();
    }
    return ret;
}

static void camCollideEye(CmMainData* o) {
    CmCam* p;
    Vec3 target;
    Vec3 diff;
    Vec3 n;
    Vec3 a;
    Vec3 b;
    Vec3 c;
    Vec3 dir;
    s32 r;
    s32 r2;
    s32 idx;
    f32 f;

    p = o->node;
    target = p->base_pos;
    if (o->eye_coll && PSVECSquareDistance(&target, &o->adj_param.eye) < 1600.0f) {
        if ((s32)target.x == 0 && (s32)target.y == 0 && (s32)target.z == 0) {
            target = p->pos;
        }
        if (o->eye_coll_init) {
            o->eye_coll_init = 0;
            o->eye_dist = PSVECDistance(&p->pos, &o->adj_param.eye);
        } else {
            diff.x = target.x - o->prev_target.x;
            diff.y = target.y - o->prev_target.y;
            diff.z = target.z - o->prev_target.z;
            if (PSVECMag(&diff) > 1e-05f) {
                idx = fn_EnvColl_RaycastAnyTagged(&target, &o->prev_target, &n);
                if (idx != -1) {
                    grGetFaceNormal(idx, &o->wall_normal);
                    o->wall_d = o->wall_normal.x * n.x + o->wall_normal.y * n.y + o->wall_normal.z * n.z;
                    o->wall_valid = 1;
                }
            }
        }
        grGetGravity(&p->pos, &dir);
        dir.x = -dir.x;
        dir.y = -dir.y;
        dir.z = -dir.z;
        c = o->adj_param.eye;
        a = p->pos;
        b = c;
        r = camCollideEyeWall(o, &a, &b, &c);
        a = target;
        b = c;
        r2 = camCollideEyeWall(o, &a, &b, &c);
        if (r == 0 && r2 == 0) {
            o->wall_valid = 0;
        }
        f = PSVECDistance(&p->pos, &c);
        if (o->eye_dist > f) {
            o->eye_dist = f;
        } else {
            o->eye_dist = 0.1f * (f - o->eye_dist) + o->eye_dist;
            diff.x = c.x - p->pos.x;
            diff.y = c.y - p->pos.y;
            diff.z = c.z - p->pos.z;
            if (cmVec_Normalize(&diff, &diff) > 1e-05f) {
                f = o->eye_dist;
                c.x = diff.x * f + p->pos.x;
                c.y = diff.y * f + p->pos.y;
                c.z = diff.z * f + p->pos.z;
            }
        }
        o->coll_param.eye = c;
        o->coll_param.interest = o->adj_param.interest;
        o->coll_param.up = o->adj_param.up;
        o->coll_param.fov = o->adj_param.fov;
        if (PSVECSquareDistance(&o->adj_param.eye, &c) > 1e-05f) {
            o->eye_coll_ran = 1;
        } else {
            o->eye_coll_ran = 1;
        }
    } else {
        o->coll_param = o->adj_param;
        o->eye_coll_ran = 0;
    }
    o->prev_target = target;
}

void camUpdateData(CmMainData* o) {
    cmKindDescTable[o->kind].update_goal(o, o->reset);
    cmKindDescTable[o->kind].update_view(o);
    camApplyOffset(o);
    camCollideEye(o);
    camUpdateBlendDone(o);
    o->reset = 0;
}

inline void cmVec_Sub(Vec3* a, Vec3* b, Vec3* out) {
    out->x = a->x - b->x;
    out->y = a->y - b->y;
    out->z = a->z - b->z;
}

void camUpdateMerge(CmMainData* o) {
    Vec3 mx;
    Vec3 my;
    Vec3 mz;
    Vec3 d;
    CmMainData* next;

    camUpdateData(o);
    if (o->node != NULL) {
        camGetNodeBasis(o->node, &mx, &my, &mz);
        cmVec_Sub(&o->blend.param.eye, &o->node->pos, &d);
        o->blend.hold_eye.x = cmVec_Dot(&d, &mx);
        o->blend.hold_eye.y = cmVec_Dot(&d, &my);
        o->blend.hold_eye.z = cmVec_Dot(&d, &mz);
        cmVec_Sub(&o->blend.param.interest, &o->node->pos, &d);
        o->blend.hold_interest.x = cmVec_Dot(&d, &mx);
        o->blend.hold_interest.y = cmVec_Dot(&d, &my);
        o->blend.hold_interest.z = cmVec_Dot(&d, &mz);
        o->blend.hold.up = o->blend.param.up;
        o->blend.hold.fov = o->blend.param.fov;
    } else {
        o->blend.hold = o->blend.param;
    }
    o->blend.state = 7;
    o->blend.timer = 0;
    next = o->blend.next;
    if (next != NULL) {
        camFreeData(next);
        o->blend.next = NULL;
    }
}

static s32 camUpdateQueueDepth(CmMainData* o, s32 force, s32 depth) {
    s32 r = 0;

    if (o != NULL) {
        if (o->blend.state != 0 && o->blend.state != 7) {
            r = camUpdateQueueDepth(o->blend.next, force, depth + 1);
        }
        if (force || r || o->reset) {
            camUpdateData(o);
            r = 1;
        }
        if (depth >= 5) {
            if (o->blend.state != 7) {
                camUpdateMerge(o);
            }
            r = 1;
        }
    }
    return r;
}

void camUpdateQueue(CmMainData* o, s32 force) {
    camUpdateQueueDepth(o, force, 1);
}

#define ABS(x) ((x) < 0.0f ? -(x) : (x))

static s32 camValidateParam(CmMainData* cam, CmCameraParam* param) {
    Vec3 dir;
    Vec3 eye;
    f32 len;
    f32 dot;
    f32 ux, uy, uz;

    if (!(vlAbs(&param->up) > Epsilon)) {
        __assert(String__camera_c, 0x6E1, String__vlAbs_param_up_Epsilon);
    }
    cmVec_Sub(&param->interest, &param->eye, &dir);
    len = cmVec_Normalize(&dir, &dir);
    if (len < 1e-05f) {
        param->eye.x = param->interest.x;
        param->eye.y = param->interest.y;
        param->eye.z = 1.0f + param->interest.z;
        cmVec_Sub(&param->interest, &param->eye, &dir);
        len = cmVec_Normalize(&dir, &dir);
    }
    dot = cmVec_Dot(&dir, &param->up);
    if (ABS(dot) >= 0.99999f) {
        eye = param->eye;
        ux = ABS(param->up.x);
        uy = ABS(param->up.y);
        uz = ABS(param->up.z);
        if (uy > ux && uy > uz) {
            eye.z += 0.1f * len;
        } else {
            eye.y += 0.1f * len;
        }
        param->eye = eye;
        return camValidateParam(cam, param);
    }
    return 1;
}

static void camThink(HSD_GObj* gobj)
{

    CmCamera* d;
    CmMainData* o;
    s32 r;
    CmMainData* o2;
    LbQuakeListener* x;
    HSD_CObj* hsd;
    s32 flag;
    f32 a;
    f32 b;
    f32 c9;
    f32 d12;
    CmCameraParam c;
    Vec3 v;
    Vec3 up;
    Vec3 side;

    d = gobj->user_data;
    o = d->maindata;
    r = dbCameraIsActive(gobj);
    camUpdateQueue(o->blend.next, 1);
    o2 = d->maindata;
    cmKindDescTable[o2->kind].update_goal(o2, o2->reset);
    cmKindDescTable[o2->kind].update_view(o2);
    camApplyOffset(o2);
    camCollideEye(o2);
    o2->blend.done = camUpdateBlend(o2);
    o2->reset = 0;
    if (cmKindDescTable[o->kind].control(o, d->controller_idx) != 0) {
        camUpdateBlend(d->maindata);
    }
    d->quake_listener->pos = o->blend.param.eye;
    camUpdateViewportLerp(d->number);
    if (r != 0) {
        return;
    }
    c = o->blend.param;
    up = c.up;
    v.x = c.interest.x - c.eye.x;
    v.y = c.interest.y - c.eye.y;
    v.z = c.interest.z - c.eye.z;
    if (cmVec_Normalize(&v, &v) < 1e-05f) {
        OSReport(String__Warning_cam_eyevec_is_0, String__camera_c, 0x6C9);
    }
    side = vecCrossRet(&up, &v);
    if (cmVec_Normalize(&side, &side) < 0.0001f) {
        OSReport(String__Warning_cam_param_up_eq_eyeatvec, String__camera_c, 0x6D1, up.x, up.y, up.z, v.x, v.y, v.z);
    }
    x = d->quake_listener;
    if (x->magnitude > 0.0f) {
        flag = 1;
    } else {
        flag = 0;
    }
    if (flag != 0) {
        f32 k = cmGlobal.param->quake_interest_scale;
        b = x->vol2.y * x->scale_y;
        c9 = __ir1_p0(b * k);
        b = x->vol.x * x->scale_x;
        d12 = x->vol.y * x->scale_y;
        a = __ir1_p0(x->vol2.x * x->scale_x * __ir1_p0(k));
        c.interest.x += side.x * a;
        c.interest.y += side.y * a;
        c.interest.z += side.z * a;
        c.interest.x += up.x * c9;
        c.interest.y += up.y * c9;
        c.interest.z += up.z * c9;
        c.eye.x += side.x * b;
        c.eye.y += side.y * b;
        c.eye.z += side.z * b;
        c.eye.x += up.x * d12;
        c.eye.y += up.y * d12;
        c.eye.z += up.z * d12;
    }
    camValidateParam(o, &c);
    {
        f32 f = c.fov * d->fov_scale;
        c.fov = f;
        if (f < 1.0f) {
            c.fov = 1.0f;
        } else if (f > 170.0f) {
            c.fov = 170.0f;
        }
    }
    hsd = d->cobj;
    HSD_CObjSetInterest(hsd, &c.interest);
    HSD_CObjSetEyePosition(hsd, &c.eye);
    HSD_CObjSetUpVector(hsd, &c.up);
    HSD_CObjSetFov(hsd, c.fov);
}

struct HSD_GObj* camCreate(s32 idx) {
    char* const base = (char*)&camCObjEyeDesc;
    HSD_GObj* gobj;
    HSD_CObj* cobj;
    CmCamera* cp;
    CmMainData* cam;
    HSD_CObj* cobj2;

    cp = camAllocCamera();
    gobj = GObj_Create(3, 0x11, 0);
    cobj = lbcamera_LoadDescUpdateAspect(base + 0x34);
    GObj_AddObject(gobj, HSD_GObj_CameraKind, cobj);
    cobj->gobj = gobj;
    GObj_SetupGXLinkMax(gobj, camRender, 1);
    GObj_InitUserData(gobj, 3, (void (*)(void*))camFreeCamera, cp);
    HSD_GObj_SetupProc(gobj, camThink, 0xd);
    memset(cp, 0, 0x118);
    cp->cobj = cobj;
    cp->number = idx;
    cp->render_camera = -1;
    cp->mode = 0;
    cp->disabled = 0;
    cp->has_render_camera = 0;
    cp->no_input = 0;
    cp->viewport_kind = 0;
    cp->viewport_index = 0xff;
    cp->controller_idx = 0;
    cp->quake_listener = lbQuakeCreateListener();
    cp->fov_scale = 1.0f;
    camClearEyeHits(&cp->eye_hits);
    cp->fog = 0;
    cp->lerp.count = 0;
    cp->maindata = camAllocData();
    if (cp->maindata == NULL) {
        __assert(base + 0x1dc, 0x7ff, base + 0x250);
    }
    cam = cp->maindata;
    cobj2 = cp->cobj;
    cam->kind = 0;
    cam->prev_kind = 0;
    cam->base_kind = 0;
    cam->node = 0;
    HSD_CObjGetInterest(cobj2, &cam->kind_param.interest);
    HSD_CObjGetEyePosition(cobj2, &cam->kind_param.eye);
    cam->cp = cp;
    cam->adj_param = cam->kind_param;
    cam->blend.state = 0;
    cam->blend.param = cam->adj_param;
    cam->blend.done = 1;
    cam->blend.next = 0;
    cam->first = 1;
    cam->eye_coll = 0;
    cam->eye_coll_init = 1;
    cam->eye_coll_ran = 0;
    cam->reset = 1;
    cam->sphere_pullback = 0;
    cam->offset.var_apply = 0;
    cam->offset.yaw = 0.0f;
    cam->offset.dist = 0.0f;
    cmGlobal.gobj[idx] = gobj;
    cmGlobal.cobj[idx] = cobj;
    cmGlobal.inactive_cobj[idx] = 0;
    return gobj;
}

void camDestroy(s32 i) {
    HSD_GObj* p;
    if (i < 0 || i >= 32) {
        p = NULL;
    } else {
        p = cmGlobal.gobj[i];
    }
    if (p != NULL) {
        HSD_GObjFree(p);
        cmGlobal.gobj[i] = NULL;
        cmGlobal.cobj[i] = NULL;
        cmGlobal.inactive_cobj[i] = NULL;
    }
}

void camPauseStart(CmCamera* cam) {
    f32 k;

    CmGlobal* pd;
    CmMainData* obj = cam->maindata;
    Vec3 v14 = { 0.0f, 1.0f, 0.0f };
    f32 len;
    Vec3 v15 = { 1.0f, 0.0f, 0.0f };
    f32 dot;
    Vec3 d;
    pd = &cmGlobal;
    cam->goal = obj->blend.param;
    k = pd->param->pause_interest_height;
    {
        Vec3* pp = &obj->node->pos;
        cam->goal.interest.x = v14.x * k + pp->x;
        cam->goal.interest.y = v14.y * k + pp->y;
        cam->goal.interest.z = v14.z * k + pp->z;
    }
    cam->goal.up = v14;
    d.x = cam->goal.eye.x - cam->goal.interest.x;
    d.y = cam->goal.eye.y - cam->goal.interest.y;
    d.z = cam->goal.eye.z - cam->goal.interest.z;
    len = cmVec_Normalize(&d, &d);
    dot = cmVec_Dot(&d, &v14);
    if (len < 1e-05f || absf(dot) < 1e-05f) {
        lbvector_RotateAboutAxis(&d, &v15, 0.08726646f);
        cam->goal.eye.x = cam->goal.interest.x + d.x;
        cam->goal.eye.y = cam->goal.interest.y + d.y;
        cam->goal.eye.z = cam->goal.interest.z + d.z;
    }
    cam->goal.fov = pd->param->pause_fov;
    cam->cur = cam->goal;
    d.x = cam->goal.eye.x - cam->goal.interest.x;
    d.y = cam->goal.eye.y - cam->goal.interest.y;
    d.z = cam->goal.eye.z - cam->goal.interest.z;
    len = cmVec_Normalize(&d, &d);
    if (len > 999.0f) {
        len = 999.0f;
    }
    cam->goal.eye.x = d.x * len + cam->goal.interest.x;
    cam->goal.eye.y = d.y * len + cam->goal.interest.y;
    cam->goal.eye.z = d.z * len + cam->goal.interest.z;
    cam->dist = len;
}

/* the right stick dead zone (camPauseThink, camUpdateStickOffset) */
static f32 deadzone(f32 v)
{
    f32 a = v < 0.0f ? -v : v;
    f32 k = 0.4f;
    f32 r;
    if (a > k) {
        if (v > 0.0f) {
            r = (v - k) / 0.6f;
        } else {
            r = (k + v) / 0.6f;
        }
    } else {
        r = 0.0f;
    }
    return r;
}

void camPauseTurn(CmCamera* cam, CmCameraParam* c, f32 a, f32 b) {
    Vec3 up = { 0.0f, 1.0f, 0.0f };
    Vec3 d;
    Vec3 side;
    CmGlobal* pd;
    f32 as;
    f32 bs;
    f32 lo;
    f32 hi;
    f32 ang;
    f32 sum;

    pd = &cmGlobal;
    as = a * (0.017453292f * pd->param->pause_yaw_speed);
    bs = b * (0.017453292f * pd->param->pause_pitch_speed);
    cmVec_Sub(&c->eye, &c->interest, &d);
    vecCross(&d, &up, &side);
    if (cmVec_Normalize(&side, &side) < 1e-05f) {
        d.x = 0.0f;
        d.y = 0.0f;
        d.z = 1.0f;
        vecCross(&d, &up, &side);
        if (cmVec_Normalize(&side, &side) < 1e-05f) {
            __assert(String__camera_c, 0x879, "0");
        }
    }
    if (0.0f != b) {
        lo = 0.017453292f * pd->param->pause_pitch_min;
        if (gmIsInCity() && c->interest.y < 75.0f) {
            lo = 0.17453292f;
        }
        ang = 1.5707963267948966 - lbvector_AngleBetween(&up, &d);
        hi = 0.017453292f * pd->param->pause_pitch_max;
        sum = ang + bs;
        if (sum > hi) {
            bs = hi - ang;
        } else if (sum < lo) {
            bs = lo - ang;
        }
    }
    if (0.0f != a) {
        lbvector_RotateAboutAxis(&d, &up, as);
    }
    if (0.0f != b) {
        lbvector_RotateAboutAxis(&d, &side, bs);
    }
    c->eye.x = c->interest.x + d.x;
    c->eye.y = c->interest.y + d.y;
    c->eye.z = c->interest.z + d.z;
    c->up = up;
}

void camPauseRoll(CmCamera* cam, CmCameraParam* c, f32 a, f32 b) {
    Vec3 up = { 0.0f, 1.0f, 0.0f };
    Vec3 dir;
    Vec3 side;
    Vec3 cu;
    Vec3 t;
    CmGlobal* pd;
    f32 as;
    f32 ang;
    f32 sum;
    f32 lim;

    pd = &cmGlobal;
    as = a * (0.017453292f * pd->param->pause_roll_speed);
    cmVec_Sub(&c->interest, &c->eye, &dir);
    cmVec_Normalize(&dir, &dir);
    vecCross(&up, &dir, &side);
    if (PSVECMag(&side) < 1e-05f) {
        if (cam->maindata != NULL && cam->maindata->node != NULL) {
            up = cam->maindata->node->up;
            vecCross(&up, &dir, &side);
            if (PSVECMag(&side) < 1e-05f) {
                up = cam->maindata->node->front;
                vecCross(&up, &dir, &side);
                if (PSVECMag(&side) < 1e-05f) {
                    __assert(String__camera_c, 0x8C1, "0");
                }
            }
        }
    }
    vecCross(&dir, &side, &up);
    cmVec_Normalize(&up, &up);
    cu = c->up;
    vecCross(&cu, &dir, &side);
    if (PSVECMag(&side) < 1e-05f) {
        cu = up;
    } else {
        vecCross(&dir, &side, &cu);
        cmVec_Normalize(&cu, &cu);
    }
    if (0.0f != a) {
        vecCross(&up, &cu, &t);
        ang = lbvector_AngleBetween(&up, &cu);
        if (cmVec_Dot(&t, &dir) < 0.0f) {
            ang = -ang;
        }
        sum = ang + as;
        lim = 0.017453292f * pd->param->pause_roll_max;
        if (sum > lim) {
            as = lim - ang;
        } else if (sum < -lim) {
            as = -lim - ang;
        }
        lbvector_RotateAboutAxis(&cu, &dir, as);
        cmVec_Normalize(&cu, &cu);
        c->up = cu;
    }
}

static s32 camIsEyeClear(CmCameraParam* a, Vec3* b)
{
    Vec3 d;
    Vec3 hit;
    Vec3 q;
    Vec3 up;
    Vec3 n;

    d.x = a->eye.x - b->x;
    d.y = a->eye.y - b->y;
    d.z = a->eye.z - b->z;
    if (PSVECMag(&d) < 1e-05f) {
        return 0;
    }
    q.x = b->x + d.x;
    q.y = b->y + d.y;
    q.z = b->z + d.z;
    if (EnvColl_RaycastAny(b, &q, &hit) != -1) {
        return 0;
    }
    up = a->up;
    q.x = b->x + d.x;
    q.y = b->y + d.y;
    q.z = b->z + d.z;
    {
        f32 k = 0.5f;
        q.x = up.x * k + q.x;
        q.y = up.y * k + q.y;
        q.z = up.z * k + q.z;
    }
    if (EnvColl_RaycastAny(b, &q, &hit) != -1) {
        return 0;
    }
    q.x = b->x + d.x;
    q.y = b->y + d.y;
    q.z = b->z + d.z;
    {
        f32 k = -0.5f;
        q.x = up.x * k + q.x;
        q.y = up.y * k + q.y;
        q.z = up.z * k + q.z;
    }
    if (EnvColl_RaycastAny(b, &q, &hit) != -1) {
        return 0;
    }
    n = vecCrossRet(&up, &d);
    if (cmVec_Normalize(&n, &n) < 1e-05f) {
        return 0;
    }
    q.x = b->x + d.x;
    q.y = b->y + d.y;
    q.z = b->z + d.z;
    {
        f32 k = 0.5f;
        q.x = n.x * k + q.x;
        q.y = n.y * k + q.y;
        q.z = n.z * k + q.z;
    }
    if (EnvColl_RaycastAny(b, &q, &hit) != -1) {
        return 0;
    }
    q.x = b->x + d.x;
    q.y = b->y + d.y;
    q.z = b->z + d.z;
    {
        f32 k = -0.5f;
        q.x = n.x * k + q.x;
        q.y = n.y * k + q.y;
        q.z = n.z * k + q.z;
    }
    return EnvColl_RaycastAny(b, &q, &hit) == -1;
}

#define INPUTS HSD_PadCopyStatus

#define DZ(r, v) \
    if ((v < 0.0f ? -v : v) > 0.4f) { \
        if (v > 0.0f) { \
            r = (v - 0.4f) / 0.6f; \
        } else { \
            r = (0.4f + v) / 0.6f; \
        } \
    } else { \
        r = 0.0f; \
    }

#define CL(r, v) \
    if (v < -1.0f) { \
        r = -1.0f; \
    } else if (v > 1.0f) { \
        r = 1.0f; \
    } else { \
        r = v; \
    }

static inline void blendParam(CmCameraParam* out, CmCameraParam* cur, CmCameraParam* tgt, f32 t)
{
    Vec3 ax;
    Vec3 e;
    Vec3 d;
    f32 g;
    f32 h;

    d.x = tgt->eye.x - cur->eye.x;
    d.y = tgt->eye.y - cur->eye.y;
    d.z = tgt->eye.z - cur->eye.z;
    if (PSVECMag(&d) > 0.0001f) {
        d.x *= t;
        d.y *= t;
        d.z *= t;
        out->eye.x = cur->eye.x + d.x;
        out->eye.y = cur->eye.y + d.y;
        out->eye.z = cur->eye.z + d.z;
    } else {
        out->eye = tgt->eye;
    }
    e.x = tgt->interest.x - cur->interest.x;
    e.y = tgt->interest.y - cur->interest.y;
    e.z = tgt->interest.z - cur->interest.z;
    if (PSVECMag(&e) > 0.0001f) {
        e.x *= t;
        e.y *= t;
        e.z *= t;
        out->interest.x = cur->interest.x + e.x;
        out->interest.y = cur->interest.y + e.y;
        out->interest.z = cur->interest.z + e.z;
    } else {
        out->interest = tgt->interest;
    }
    vecCross(&cur->up, &tgt->up, &ax);
    if (PSVECMag(&ax) > 0.0001f) {
        lbvector_NormalizeWithAxisFallback(&ax, &ax);
        g = lbvector_AngleBetween(&cur->up, &tgt->up);
        out->up = cur->up;
        lbvector_RotateAboutAxis(&out->up, &ax, g * t);
        lbvector_NormalizeWithAxisFallback(&out->up, &out->up);
    } else {
        out->up = tgt->up;
    }
    h = t * (tgt->fov - cur->fov);
    if ((h < 0.0f ? -h : h) > 0.0001f) {
        out->fov = h + cur->fov;
    } else {
        out->fov = tgt->fov;
    }
}

void camPauseThink(HSD_GObj* gobj)
{
    CmCameraParam* out;
    CmCamera* c = gobj->user_data;

    if (c != NULL && c->mode != 0) {
        CmCameraParam cs;
        CmCameraParam tmp;
        Vec3 dir;
        f32 a;
        f32 b;
        f32 a2;
        f32 b2;
        f32 k;
        f32 t;
        CmCameraParam* cur;
        CmCameraParam* tgt;
        s32 doit;
        HSD_CObj* cobj;
        s32 i;

        i = c->controller_idx;
        {
            f32 v = INPUTS[i].nml_subStickX;
            DZ(a, v)
        }
        {
            f32 v = ((HSD_PadStatus*)((u32)INPUTS + i * 0x44))->nml_subStickY;
            DZ(b, v)
        }
        a2 = a / 0.6f;
        b2 = b / 0.6f;
        {
            f32 x = a2;
            CL(a, x)
        }
        {
            f32 x = b2;
            CL(b, x)
        }
        cs = c->goal;
        if (!c->pause_roll) {
            camPauseTurn(c, &cs, a, b);
        } else {
            camPauseRoll(c, &cs, a, b);
        }
        dir.x = cs.eye.x - cs.interest.x;
        dir.y = cs.eye.y - cs.interest.y;
        dir.z = cs.eye.z - cs.interest.z;
        if (cmVec_Normalize(&dir, &dir) < 1e-05f) {
            dir.x = 0.0f;
            dir.y = 0.0f;
            dir.z = 1.0f;
        }
        {
            f32 r = c->dist;
            cs.eye.x = dir.x * r + cs.interest.x;
            cs.eye.y = dir.y * r + cs.interest.y;
            cs.eye.z = dir.z * r + cs.interest.z;
        }
        if (c->maindata->node != NULL) {
            if (camIsEyeClear(&cs, &c->maindata->node->pos)) {
                c->goal = cs;
            }
        } else if (camIsEyeClear(&cs, &cs.interest)) {
            c->goal = cs;
        }
        cur = &c->cur;
        tgt = &c->goal;
        k = cmGlobal.param->pause_ease;
        blendParam(cur, cur, tgt, k);

        doit = 0;
        if (c->mode == 1) {
            c->blend_frame++;
            if (c->blend_frame < c->blend_len) {
                tgt = &c->cur;
                out = &tmp;
                doit = 1;
                t = (f32)c->blend_frame / (f32)c->blend_len;
                cur = &c->maindata->blend.param;
            } else {
                c->mode = 2;
                out = &c->cur;
            }
        } else if (c->mode == 3) {
            c->blend_frame++;
            if (c->blend_frame < c->blend_len) {
                cur = &c->cur;
                out = &tmp;
                doit = 1;
                t = (f32)c->blend_frame / (f32)c->blend_len;
                tgt = &c->maindata->blend.param;
            } else {
                c->mode = 0;
                out = &c->maindata->blend.param;
            }
        } else {
            out = &c->cur;
        }
        if (doit) {
            blendParam(out, cur, tgt, t);
        }
        cobj = c->cobj;
        if (out != NULL) {
            HSD_CObjSetInterest(cobj, &out->interest);
            HSD_CObjSetEyePosition(cobj, &out->eye);
            HSD_CObjSetUpVector(cobj, &out->up);
            HSD_CObjSetFov(cobj, out->fov);
        }
    }
}

void camPauseProc(HSD_GObj* gobj) {
    CmGlobal* p = &cmGlobal;
    s32 i;
    for (i = 0; i < 32; i++) {
        if (p->gobj[i] != NULL) {
            camPauseThink(p->gobj[i]);
        }
    }
}

void camUpdateAllEyeHits(HSD_GObj* gobj) {
    CmGlobal* p = &cmGlobal;
    s32 i;
    for (i = 0; i < 32; i++) {
        HSD_GObj* x = p->gobj[i];
        if (x != NULL) {
            camUpdateEyeHits(x);
            camUpdateEyeHitEffects(x);
        }
    }
}

void camCreateProcs(void) {
    HSD_GObj* g = GObj_Create(4, 0x12, 0);
    HSD_GObj_SetupProc(g, camPauseProc, 0xD);
    HSD_GObj_SetupProc(g, camUpdateAllEyeHits, 9);
}

void fn_800B5554(s32 i) {
    HSD_GObj* o;
    CmCamera* q;
    CmMainData* v;
    if (i < 0 || i >= 32) {
        o = NULL;
    } else {
        o = cmGlobal.gobj[i];
    }
    if (o != NULL) {
        q = o->user_data;
    } else {
        q = NULL;
    }
    if (q != NULL) {
        v = q->maindata;
    } else {
        v = NULL;
    }
    if (v) return;
}

struct CmCamera* camAllocCamera(void) {
    return HSD_ObjAlloc(&cmGlobal.alloc0);
}

void camFreeCamera(CmCamera* cp) {
    LbQuakeListener* l;
    if (cp->fog != NULL) {
        HSD_GObjFree(cp->fog);
    }
    l = cp->quake_listener;
    if (l != NULL) {
        lbQuakeFreeListener(l->id);
    }
    if (cp->maindata != NULL) {
        camClearBlend(cp->maindata);
    }
    HSD_ObjFree(&cmGlobal.alloc0, cp);
}

struct CmMainData* camAllocData(void) {
    void* p = HSD_ObjAlloc(&cmGlobal.alloc3);
    if (p != NULL) {
        memset(p, 0, 0x488);
    }
    return p;
}

void camFreeData(CmMainData *e)
{
  CmMainData *new_var3;
  CmMainData *new_var2;
  CmMainData **new_var;
  HSD_ObjAllocData *new_var4;
  new_var = &e->blend.next;
  new_var3 = e;
  new_var2 = *new_var;
  if (new_var2 != ((void *) 0))
  {
    if (1)
    {
      new_var3 = e;
      camFreeData(new_var2);
    }
  }
  cmKindDescTable[new_var3->kind].destroy(e);
  new_var4 = &cmGlobal.alloc3;
  HSD_ObjFree(new_var4, new_var3);
}

extern char String__camera_c[];

void camStopBlend(CmMainData* cam) {
    CmMainData* data0;
    CmCameraParam* p2;
    CmCameraParam* np;
    CmCameraParam* p1;
    s32 count;
    f32 d;
    f32 d2;

    if (cam != NULL && cam->blend.state != 0) {
        data0 = cam->blend.next;
        if (data0 == NULL) {
            __assert(String__camera_c, 0xA8B, "data0");
        }
        cam->blend.state = 6;
        cam->blend.timer = 0;
        cam->blend.done = 0;
        camUpdateQueue(data0, 0);
        p2 = &cam->coll_param;
        np = &data0->blend.param;
        p1 = &cam->blend.param;
        count = 0;

        d = PSVECDistance(&p2->eye, &np->eye);
        if (d > 0.0001f) {
            cam->blend.split.eye = PSVECDistance(&p1->eye, &np->eye) / d;
        } else {
            count = 1;
            cam->blend.split.eye = 1.0f;
        }

        d = PSVECDistance(&p2->interest, &np->interest);
        if (d > 0.0001f) {
            cam->blend.split.interest = PSVECDistance(&p1->interest, &np->interest) / d;
        } else {
            count++;
            cam->blend.split.interest = 1.0f;
        }

        d = lbvector_AngleBetween(&p2->up, &np->up);
        if (d > 0.0001f) {
            cam->blend.split.up = lbvector_AngleBetween(&p1->up, &np->up) / d;
        } else {
            count++;
            cam->blend.split.up = 1.0f;
        }

        d2 = absf(p2->fov - np->fov);
        if (d2 > 0.0001f) {
            cam->blend.split.fov = absf(p1->fov - np->fov) / d2;
        } else {
            count++;
            cam->blend.split.fov = 1.0f;
        }

        if (count == 4) {
            camClearBlend(cam);
        }
    }
}

void camClearBlend(CmMainData* cam) {
    if (cam != NULL) {
        cam->blend.state = 0;
        cam->blend.timer = 0;
        cam->blend.done = 0;
        if (cam->blend.next != NULL) {
            camFreeData(cam->blend.next);
            cam->blend.next = NULL;
        }
    }
}

void camStartFrameBlend(CmMainData* cam, s32 steps) {
    if (cam != NULL) {
        cam->blend.state = 1;
        cam->blend.timer = 0;
        cam->blend.step = 0;
        cam->blend.steps = steps;
        cam->blend.done = 0;
        if (cam->blend.next != NULL) {
            camStopBlend(cam->blend.next);
        }
    }
}

static inline void camReset(CmMainData* cam) {
    CmCamera* cp;
    HSD_CObj* cobj;
    cp = cam->cp;
    cobj = cp->cobj;
    cam->kind = 0;
    cam->prev_kind = 0;
    cam->base_kind = 0;
    HSD_CObjGetInterest(cobj, &cam->kind_param.interest);
    HSD_CObjGetEyePosition(cobj, &cam->kind_param.eye);
    cam->cp = cp;
    cam->adj_param = cam->kind_param;
    cam->blend.state = 0;
    cam->blend.param = cam->adj_param;
    cam->blend.done = 1;
    cam->blend.next = NULL;
    cam->first = 1;
    cam->eye_coll = 0;
    cam->eye_coll_init = 1;
    cam->eye_coll_ran = 0;
    cam->reset = 1;
    cam->sphere_pullback = 0;
    cam->offset.var_apply = 0;
    cam->offset.yaw = 0.0f;
    cam->offset.dist = 0.0f;
}

s32 camSwitchKind(CmMainData* cam, s32 kind, void* arg) {
    CmMainData* old;

    old = camAllocData();

    if (old != NULL) {
    *old = *cam;
    camReset(cam);
    cam->kind = kind;
    cam->prev_kind = old->kind;
    if (kind == 1 || kind == 2 || kind == 3) {
        cam->base_kind = kind;
    } else {
        cam->base_kind = old->base_kind;
    }
    cmKindDescTable[kind].init(cam, arg);
    cmKindDescTable[kind].update_goal(cam, 1);
    cam->kind_param = cam->goal_param;
    cam->adj_param = cam->kind_param;
    cam->coll_param = cam->adj_param;
    cam->blend.next = old;
    camStartFrameBlend(cam, 10);
    return 1;
    }
    return 0;
}

s32 camGetPlayer(CmMainData* p) {
    CmCam* q = p->node;
    if (q != NULL) {
        return q->player;
    }
    return 5;
}

CmMainData* camGetByPlayer(s32 id) {
    CmMainData* cam;
    CmCam* p;
    CmCamera* q;
    s32 i;
    for (i = 0; i < 32; i++) {
        q = cmGetCamera(i);
        if (q != NULL) {
            cam = q->maindata;
            if (cam != NULL) {
                p = cam->node;
                if (p != NULL && p->player == id) {
                    return cam;
                }
            }
        }
    }
    return NULL;
}

void camGetViewport(CmMainData* cam, HSD_RectF32* vp) {
    HSD_CObjGetViewportf(cam->cp->cobj, vp);
}

void camSetListenerPos(CmMainData* cam, Vec3* v) {
    if (cam->first != 0) {
        cam->cur = *v;
        cam->prev = cam->cur;
        cam->first = 0;
        return;
    }
    cam->prev = cam->cur;
    cam->cur = *v;
}

void camCalcListenerPos(Vec3* a, void* unused, Vec3* out) {
    Vec3 d;
    d.x = a[0].x - a[1].x;
    d.y = a[0].y - a[1].y;
    d.z = a[0].z - a[1].z;
    if (cmVec_Normalize(&d, &d) > 0.0001f) {
        f32 one = 1.0f;
        out->x = d.x * one + a[1].x;
        out->y = d.y * one + a[1].y;
        out->z = d.z * one + a[1].z;
    } else {
        *out = a[1];
    }
}

f32 camGetSavedOffsetDist(CmMainData* p) {
    CmCam* q = p->node;
    s16 idx;
    if (q != NULL && (idx = q->player) != 5) {
        switch (p->kind) {
        case 1:
            return cmGlobal.saved_offset_dist[idx * 2];
        case 9:
            return cmGlobal.saved_offset_dist[idx * 2 + 1];
        }
    }
    return 0.0f;
}

#define P cmGlobal

static inline void project(Vec3* v, Vec3* n, Vec3* out)
{
    f32 d = -cmVec_Dot(v, n);
    out->x = n->x * d + v->x;
    out->y = n->y * d + v->y;
    out->z = n->z * d + v->z;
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

static inline void record(CmMainData* o, CmCam* s, f32 v)
{
    if (s != NULL && s->player != 5) {
        switch (o->kind) {
        case 1:
            P.saved_offset_dist[s->player * 2] = v;
            break;
        case 9:
            P.saved_offset_dist[s->player * 2 + 1] = v;
            break;
        }
    }
}

static f32 getBoost2(CmMainData* o, f32 z)
{
    CmCam* s = o->node;
    if (s == NULL) {
        return z;
    }
    {
        f32 v;
        f32 d = s->cam_sphere_radius - 1.7f;
        v = d * P.param->sphere_pullback_gain;
        if (v < z) {
            return z;
        }
        if (v > P.param->sphere_pullback_max) {
            return P.param->sphere_pullback_max;
        }
        return v;
    }
}

void camApplyOffset(CmMainData* o)
{
    CmCam* s = o->node;
    f32 len;
    f32 r;
    f32 sc;
    f32 k;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 ang;
    f32 w;
    f32 ox;
    f32 oy;
    f32 oz;
    f32 b;
    Vec3 a;
    Vec3 d;
    Vec3 e;
    Vec3 f;
    Vec3 c;

    if (s == NULL) {
        return;
    }
    if (o->offset.var_apply && s != NULL) {
        record(o, s, o->offset.dist);
        a.x = o->kind_param.eye.x - s->pos.x;
        a.y = o->kind_param.eye.y - s->pos.y;
        a.z = o->kind_param.eye.z - s->pos.z;
        len = PSVECMag(&a);
        if (len < 0.0001f) {
            o->adj_param = o->kind_param;
            return;
        }
        r = o->offset.dist;
        r = len + r;
        if (r < 0.3f) {
            r = 0.3f;
        }
        sc = r / len;
        a.x *= sc;
        a.y *= sc;
        a.z *= sc;
        k = o->offset.height;
        dx = o->kind_param.interest.x - s->pos.x;
        dy = o->kind_param.interest.y - s->pos.y;
        dz = o->kind_param.interest.z - s->pos.z;
        d.x = o->kind_param.up.x * k + dx;
        d.y = o->kind_param.up.y * k + dy;
        d.z = o->kind_param.up.z * k + dz;
        project(&a, &o->kind_param.up, &e);
        cmVec_Normalize(&e, &e);
        lbvector_RotateAboutAxis(&a, &o->kind_param.up, o->offset.yaw);
        lbvector_RotateAboutAxis(&d, &o->kind_param.up, o->offset.yaw);
        project(&a, &o->kind_param.up, &f);
        cmVec_Normalize(&f, &f);
        ang = lbvector_AngleBetween(&e, &f);
        if (ang > 0.0001f) {
            if (ang > 1.5707963267948966) {
                ang = 3.141592653589793 - ang;
            }
            w = clampf(ang / 1.5707963267948966, 0.0f, 1.0f);
            cross(&a, &f, &c);
            if (cmVec_Normalize(&c, &c) > 0.0001f) {
                lbvector_RotateAboutAxis(&a, &c, P.param->var_yaw_level * (w * lbvector_AngleBetween(&a, &f)));
            }
            w = w * P.param->yaw_lift;
            ox = o->kind_param.up.x * w;
            oy = o->kind_param.up.y * w;
            oz = o->kind_param.up.z * w;
        } else {
            ox = oy = oz = 0.0f;
        }
        o->adj_param.eye.x = s->pos.x + a.x;
        o->adj_param.eye.y = s->pos.y + a.y;
        o->adj_param.eye.z = s->pos.z + a.z;
        o->adj_param.eye.x += ox;
        o->adj_param.eye.y += oy;
        o->adj_param.eye.z += oz;
        o->adj_param.interest.x = s->pos.x + d.x;
        o->adj_param.interest.y = s->pos.y + d.y;
        o->adj_param.interest.z = s->pos.z + d.z;
        o->adj_param.interest.x += ox;
        o->adj_param.interest.y += oy;
        o->adj_param.interest.z += oz;
        o->adj_param.up = o->kind_param.up;
        o->adj_param.fov = o->kind_param.fov;
    } else {
        o->adj_param = o->kind_param;
    }
    if (o->sphere_pullback) {
        b = 0.0f;
        b += getBoost2(o, b);
        if (plGetCopyKind(s->player) == 4) {
            b += plGetBombChargeRatio(s->player);
        }
        if (b > 1e-05f) {
            a.x = o->adj_param.eye.x - s->pos.x;
            a.y = o->adj_param.eye.y - s->pos.y;
            a.z = o->adj_param.eye.z - s->pos.z;
            r = cmVec_Normalize(&a, &a);
            r += b;
            o->adj_param.eye.x = a.x * r + s->pos.x;
            o->adj_param.eye.y = a.y * r + s->pos.y;
            o->adj_param.eye.z = a.z * r + s->pos.z;
        }
    }
}

void camUpdateStickOffset(CmMainData* cam, u8 port, CtrlParams* prm) {
    void* tgt = cam->node;
    f32 x = deadzone(HSD_PadCopyStatus[port].nml_subStickX);
    f32 y;
    f32 d;
    {
        f32 k;
        f32 v = HSD_PadCopyStatus[port].nml_subStickY;
        f32 a = v < 0.0f ? -v : v;
        k = 0.4f;
        if (a > k) {
            if (v > 0.0f) {
                y = (v - k) / 0.6f;
            } else {
                y = (k + v) / 0.6f;
            }
        } else {
            y = 0.0f;
        }
    }

    if (tgt == NULL) {
        cam->offset.var_apply = 0;
        return;
    }
    cam->offset.var_apply = 1;
    {
    f32 e;
    d = -x * prm->scale;
    e = d - cam->offset.yaw;
    d = e * cmGlobal.param->panAccel;
    }
    if (d > (0.017453292f * cmGlobal.param->panMax)) {
        cam->offset.yaw = cam->offset.yaw + (0.017453292f * cmGlobal.param->panMax);
    } else if (d < -(0.017453292f * cmGlobal.param->panMax)) {
        cam->offset.yaw = cam->offset.yaw - (0.017453292f * cmGlobal.param->panMax);
    } else {
        cam->offset.yaw = cam->offset.yaw + d;
    }
    if (0.0f != y) {
        cam->offset.dist = -y * cmGlobal.param->tiltSpeed + cam->offset.dist;
    }
    cam->offset.dist = ((cam->offset.dist) < prm->min) ? prm->min : (((cam->offset.dist) > prm->max) ? prm->max : (cam->offset.dist));
    {
        f32 z = 0.0f;
        if (cam->offset.dist < z) {
            cam->offset.height = z;
            return;
        }
    }
    cam->offset.height = prm->out * (cam->offset.dist / prm->max);
}

static inline s32 camPush(CmMainData* cam, s32 kind, s32* arg)
{
    CmMainData* old = camAllocData();
    CmCamera* cp;
    HSD_CObj* cobj;

    if (old != NULL) {
        *old = *cam;
        cp = cam->cp;
        cobj = cp->cobj;
        cam->kind = 0;
        cam->prev_kind = 0;
        cam->base_kind = 0;
        HSD_CObjGetInterest(cobj, &cam->kind_param.interest);
        HSD_CObjGetEyePosition(cobj, &cam->kind_param.eye);
        cam->cp = cp;
        cam->adj_param = cam->kind_param;
        cam->blend.state = 0;
        cam->blend.param = cam->adj_param;
        cam->blend.done = 1;
        cam->blend.next = NULL;
        cam->first = 1;
        cam->eye_coll = 0;
        cam->eye_coll_init = 1;
        cam->eye_coll_ran = 0;
        cam->reset = 1;
        cam->sphere_pullback = 0;
        cam->offset.var_apply = 0;
        cam->offset.yaw = 0.0f;
        cam->offset.dist = 0.0f;
        cam->kind = kind;
        cam->prev_kind = old->kind;
        if (kind == 1 || kind == 2 || kind == 3) {
            cam->base_kind = kind;
        } else {
            cam->base_kind = old->base_kind;
        }
        cmKindDescTable[kind].init(cam, arg);
        cmKindDescTable[kind].update_goal(cam, 1);
        cam->kind_param = cam->goal_param;
        cam->adj_param = cam->kind_param;
        cam->coll_param = cam->adj_param;
        cam->blend.next = old;
        camStartFrameBlend(cam, 10);
        return 1;
    }
    return 0;
}

s32 camPushSituationKind(CmMainData* cam, u8 port, s32 mask)
{
    CmCam* cm = cam->node;
    s32 ret = 0;

    if (!(mask & 1) && (cm->second_jump_cam_zone || cm->jump_cam_zone)) {
        s32 arg = cam->base_kind;
        camPush(cam, 5, &arg);
        camStartFrameBlend(cam, camGetJumpEnterFrames(cam));
        ret = 1;
    } else if (!(mask & 2) && cm->on_rail) {
        s32 arg = cam->base_kind;
        camPush(cam, 9, &arg);
        camStartFrameBlend(cam, camGetRailEnterFrames(cam));
        ret = 1;
    } else if (!(mask & 4) && (cm->cannon_cam_zone || cm->in_cannon)) {
        s32 arg = cam->base_kind;
        camPush(cam, 8, &arg);
        camStartFrameBlend(cam, camGetCannonEnterFrames(cam));
        ret = 1;
    } else if (!(mask & 8) && cm->in_gondola && !cm->gondola_exit) {
        s32 arg = cam->base_kind;
        camPush(cam, 7, &arg);
        camStartFrameBlend(cam, camGetGondolaEnterFrames(cam));
        ret = 1;
    } else if (!(mask & 0x10) && cm->on_foot) {
        s32 arg = cam->base_kind;
        camPush(cam, 6, &arg);
        camStartFrameBlend(cam, camGetWalkEnterFrames(cam));
        ret = 1;
    } else if (!(mask & 0x20) && cm->fall_death) {
        camPush(cam, 10, NULL);
        camStartFrameBlend(cam, camGetFallDeathEnterFrames(cam));
        ret = 1;
    }
    return ret;
}
