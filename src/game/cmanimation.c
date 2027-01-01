#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/wobj.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/mtx.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/class.h"
#include "game/cmwork.h"
#include "game/cmglobal.h"
#include "game/lbcamera.h"
#include "game/cmlib.h"
#include "game/camera.h"
#include "game/lbvector.h"

s32 camGetAnimBlendFrames(void) {
    return 0x14;
}

/* aobj.h's GetCurrFrame / GetEndFrame, kept as copies: with the header's this file's strings and code come out in another
 * order. */
#define HSD_AObjGetCurrFrame HSD_AObjGetCurrFrame_800C92A0
static inline f32 HSD_AObjGetCurrFrame(HSD_AObj* aobj)
{
    if (aobj == NULL) {
        __assert("aobj.h", 0x95, "aobj");
    }
    return aobj->curr_frame;
}

static inline HSD_AObj* getAObj(HSD_CObj* cobj)
{
    HSD_AObj* aobj;
    HSD_WObj* wobj;

    if ((aobj = cobj->aobj) != NULL) {
        return aobj;
    }
    if ((wobj = HSD_CObjGetInterestWObj(cobj)) != NULL && (aobj = wobj->aobj) != NULL) {
        return aobj;
    }
    if ((wobj = HSD_CObjGetEyePositionWObj(cobj)) != NULL && (aobj = wobj->aobj) != NULL) {
        return aobj;
    }
    return NULL;
}

static inline void finish(CmMainData* cam)
{
    if (cam->u.anim.restore) {
        CmMainData* src = cmGetMainData(cam->u.anim.restore_camera);
        CmCameraParam params;
        CmViewOffset v;
        u8 flag;

        params = src->kind_param;
        v = src->offset;
        flag = src->sphere_pullback;
        camSwitchToFixed(cam->cp->number, &params);
        cam->offset = v;
        cam->sphere_pullback = flag;
        camStartViewportRestore(cam->cp->number, cam->u.anim.restore_len);
    } else {
        camSwitchKind(cam, cam->u.anim.base_kind, 0);
    }
}

s32 camAnimThink(CmMainData* cam, u8 port)
{
    HSD_CObj* cobj = cam->u.anim.cobj;
    HSD_AObj* aobj;
    f32 frame;
    s32 n;

    aobj = getAObj(cobj);

    if (aobj == NULL || (HSD_AObjGetFlags(aobj) & 0x40000000)) {
        finish(cam);
        camClearBlend(cam);
        return 1;
    }
    frame = (f32)cam->u.anim.blend_len;
    if (HSD_AObjGetEndFrame(aobj) - HSD_AObjGetCurrFrame(aobj) <= frame) {
        finish(cam);
        n = frame;
        if (n > 0) {
            camStartFrameBlend(cam, n);
        } else {
            camClearBlend(cam);
        }
        return 1;
    }
    return 0;
}

void camAnimUpdateGoal(CmMainData* cam, s32 reset) {
    Vec3 eye;
    Vec3 interest;
    Vec3 up;
    f32 fov;
    HSD_CObj* cobj;
    f32 (*m)[4];

    m = cam->u.anim.mtx;
    cobj = cam->u.anim.cobj;

    cam->u.anim.frame++;
    HSD_CObjAnim(cobj);
    HSD_CObjGetEyePosition(cobj, &eye);
    HSD_CObjGetInterest(cobj, &interest);
    HSD_CObjGetUpVector(cobj, &up);
    fov = HSD_CObjGetFov(cobj);
    PSMTXMultVec(m, &eye, &eye);
    PSMTXMultVec(m, &interest, &interest);
    lbVector_ApplyEulerRotation(&up, &cam->u.anim.rotation);
    cam->goal_param.eye = eye;
    cam->goal_param.interest = interest;
    cam->goal_param.up = up;
    cam->goal_param.fov = fov;
}

void camAnimUpdateView(CmMainData* c) {
    f32 f;
    f32 g;
    c->kind_param = c->goal_param;
    f = cmGetAspectMult(c);
    g = lbcamera_CalcViewportAspect(c->cp->cobj);
    HSD_CObjSetAspect(c->cp->cobj, g * f);
    camSetListenerPos(c, &c->kind_param.eye);
}

void HSD_MtxGetRotation(f32 (*m)[4], Quaternion* vec);

void camAnimInit(CmMainData* cam, CmAnimArg* arg) {
    Quaternion rot;
    Vec3 up = { 0.0f, 1.0f, 0.0f };
    HSD_CObj* cobj;

    cam->u.anim.base_kind = arg->base_kind;
    cam->u.anim.desc = arg->desc;
    cam->u.anim.frame = 0;
    PSMTXCopy(arg->mtx, cam->u.anim.mtx);
    HSD_MtxGetRotation(cam->u.anim.mtx, &rot);
    cam->u.anim.rotation.x = rot.x;
    cam->u.anim.rotation.y = rot.y;
    cam->u.anim.rotation.z = rot.z;
    cobj = HSD_CObjLoadDesc(cam->u.anim.desc->cobjdesc);
    if (cobj == NULL) {
        __assert("cmanimation.c", 0xCE, "cobj");
    }
    HSD_CObjSetFlags(cobj, 1);
    HSD_CObjSetUpVector(cobj, &up);
    HSD_CObjAddAnim(cobj, cam->u.anim.desc->anims[arg->anim]);
    HSD_CObjReqAnim(cobj, (f32)arg->frame);
    cam->u.anim.cobj = cobj;
    cam->u.anim.blend_len = arg->blend_len;
    cam->u.anim.restore = 0;
    camSetEyeHitsEnabled(&cam->cp->eye_hits, 1);
}

void camAnimDestroy(CmMainData* p) {
    HSD_Obj* o = (HSD_Obj*)p->u.anim.cobj;
    if (o != NULL) {
        if (ref_DEC(o) != 0) {
            if (o != NULL) {
                o->parent.class_info->release((HSD_Class*) o);
                o->parent.class_info->destroy((HSD_Class*) o);
            }
        }
    }
}
