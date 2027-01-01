#include "types.h"
#include "msl/math_ppc.h"

#include "sysdolphin/baselib/cobj.h"

#include "dolphin/gx.h"
#include "dolphin/gx/GXEnum.h"
#include "dolphin/gxcolor.h"
#include "dolphin/mtx.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/os/OSError.h"
#include "dolphin/vi.h"
#include "msl/float.h"
#include "msl/math_inline.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/class.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/displayfunc.h"
#include "sysdolphin/baselib/forward.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/initialize.h"
#include "sysdolphin/baselib/mtx.h"
#include "sysdolphin/baselib/util.h"
#include "sysdolphin/baselib/video.h"
#include "sysdolphin/baselib/wobj.h"

static HSD_CObj* current;
static HSD_ClassInfo* default_class;

static inline float fabsf(float x)
{
    return fabs(x);
}

static inline f32 tanf(f32 x)
{
    return tan(x);
}

static inline f32 atan2f(f32 y, f32 x)
{
    return atan2(y, x);
}

void HSD_CObjEraseScreen(HSD_CObj* cobj, s32 enable_color, s32 enable_alpha,
                         s32 enable_depth)
{
    f32 m_val, z_val, left_res, right_res, top_res, bottom_res;

    if (cobj == NULL ||
        (enable_color == 0 && enable_alpha == 0 && enable_depth == 0))
    {
        return;
    }

    z_val = (0.5 * (HSD_CObjGetNear(cobj) + HSD_CObjGetFar(cobj)));

    switch (HSD_CObjGetProjectionType(cobj)) {
    case PROJ_PERSPECTIVE:
        top_res =
            (z_val *
             tanf(0.5f * (0.017453292f * cobj->projection_param.perspective.fov)));
        bottom_res = -top_res;
        right_res = top_res * cobj->projection_param.perspective.aspect;
        left_res = -right_res;
        break;
    case PROJ_FRUSTUM:
        m_val = z_val / HSD_CObjGetNear(cobj);
        right_res = m_val * cobj->projection_param.frustum.right;
        left_res = m_val * cobj->projection_param.frustum.left;
        top_res = m_val * cobj->projection_param.frustum.top;
        bottom_res = m_val * cobj->projection_param.frustum.bottom;
        break;
    case PROJ_ORTHO:
        right_res = cobj->projection_param.ortho.right;
        left_res = cobj->projection_param.ortho.left;
        top_res = cobj->projection_param.ortho.top;
        bottom_res = cobj->projection_param.ortho.bottom;
        break;
    }

    HSD_EraseRect(top_res, bottom_res, left_res, right_res, -z_val,
                  enable_color, enable_alpha, enable_depth);
}

void HSD_CObjAddAnim(HSD_CObj* cobj, HSD_CameraAnim* canim)
{
    if (cobj == NULL) {
        return;
    }

    if (canim == NULL) {
        return;
    }

    if (cobj->aobj != NULL) {
        HSD_AObjRemove(cobj->aobj);
    }
    cobj->aobj = HSD_AObjLoadDesc(canim->aobjdesc);
    HSD_WObjAddAnim(HSD_CObjGetEyePositionWObj(cobj), canim->eye_anim);
    HSD_WObjAddAnim(HSD_CObjGetInterestWObj(cobj), canim->interest_anim);
}

HSD_CObjInfo hsdCObj = { { { CObjInfoInit } } };

/* the asserts of a function that is not linked: only their text is left, between the class info and
 * CObjUpdateFunc's jump table */
static char ref_width_assert[] = "ref_width > 0";
static char ref_height_assert[] = "ref_height > 0";

static void CObjUpdateFunc(void* obj, int type, HSD_ObjData* val)
{
    HSD_CObj* cobj = obj;
    Vec3 vec;

    if (cobj == NULL) {
        return;
    }

    switch (type) {
    case 1:
        HSD_CObjGetEyePosition(cobj, &vec);
        vec.x = val->fv;
        HSD_CObjSetEyePosition(cobj, &vec);
        break;
    case 2:
        HSD_CObjGetEyePosition(cobj, &vec);
        vec.y = val->fv;
        HSD_CObjSetEyePosition(cobj, &vec);
        break;
    case 3:
        HSD_CObjGetEyePosition(cobj, &vec);
        vec.z = val->fv;
        HSD_CObjSetEyePosition(cobj, &vec);
        break;
    case 5:
        HSD_CObjGetInterest(cobj, &vec);
        vec.x = val->fv;
        HSD_CObjSetInterest(cobj, &vec);
        break;
    case 6:
        HSD_CObjGetInterest(cobj, &vec);
        vec.x = val->fv;
        HSD_CObjSetInterest(cobj, &vec);
        break;
    case 7:
        HSD_CObjGetInterest(cobj, &vec);
        vec.x = val->fv;
        HSD_CObjSetInterest(cobj, &vec);
        break;
    case 9:
        HSD_CObjSetRoll(cobj, val->fv);
        break;
    case 10:
        HSD_CObjSetFov(cobj, val->fv);
        break;
    case 11:
        HSD_CObjSetNear(cobj, val->fv);
        break;
    case 12:
        HSD_CObjSetFar(cobj, val->fv);
        break;
    }
}

void HSD_CObjAnim(HSD_CObj* cobj)
{
    if (cobj == NULL) {
        return;
    }

    HSD_AObjInterpretAnim(cobj->aobj, cobj, ((HSD_CObjInfo*) cobj->parent.parent.class_info)->update);
    HSD_WObjInterpretAnim(cobj->eyepos);
    HSD_WObjInterpretAnim(cobj->interest);
}

void HSD_CObjReqAnim(HSD_CObj* cobj, f32 startframe)
{
    if (cobj == NULL) {
        return;
    }

    if (cobj == NULL) {
        return;
    }

    HSD_AObjReqAnim(cobj->aobj, startframe);
    HSD_WObjReqAnim(cobj->eyepos, startframe);
    HSD_WObjReqAnim(cobj->interest, startframe);
}

#define DEG_TO_RAD 0.01745329238474369

#define CObjRenderMode (HSD_VIData.current.vi.rmode)

s32 CObjRefWidth = 640;

s32 CObjRefHeight = 480;

static GXProjectionType makeProjectionMtx(HSD_CObj* cobj, Mtx44 mtx)
{
    GXProjectionType projection_type;

    switch (cobj->projection_type) {
    case PROJ_PERSPECTIVE:
        projection_type = GX_PERSPECTIVE;
        C_MTXPerspective(mtx, cobj->projection_param.perspective.fov, cobj->projection_param.perspective.aspect,
                         cobj->near, cobj->far);
        break;
    case PROJ_FRUSTUM:
        projection_type = GX_PERSPECTIVE;
        C_MTXFrustum(mtx, cobj->projection_param.frustum.top, cobj->projection_param.frustum.bottom,
                     cobj->projection_param.frustum.left, cobj->projection_param.frustum.right, cobj->near,
                     cobj->far);
        break;
    case PROJ_ORTHO:
        projection_type = GX_ORTHOGRAPHIC;
        C_MTXOrtho(mtx, cobj->projection_param.ortho.top, cobj->projection_param.ortho.bottom,
                   cobj->projection_param.ortho.left, cobj->projection_param.ortho.right, cobj->near, cobj->far);
        break;
    }
    return projection_type;
}

static BOOL setupOffscreenCamera(HSD_CObj* cobj)
{
    Mtx44 mtx;

    GXSetViewport(cobj->viewport.xmin, cobj->viewport.ymin, cobj->viewport.xmax - cobj->viewport.xmin,
                  cobj->viewport.ymax - cobj->viewport.ymin, 0.0f, 1.0f);
    GXSetScissor(cobj->scissor.left, cobj->scissor.top, cobj->scissor.right - cobj->scissor.left,
                 cobj->scissor.bottom - cobj->scissor.top);
    GXSetProjection(mtx, makeProjectionMtx(cobj, mtx));
    return TRUE;
}

static BOOL setupNormalCamera(HSD_CObj* cobj)
{
    Mtx44 mtx;
    f32 bottom;
    f32 right;
    f32 stop;
    f32 sleft;
    f64 y_scale;
    f32 top;
    f32 left;
    f32 width;
    f32 height;
    f64 x_scale;

    x_scale = CObjRenderMode.fbWidth / (f64) CObjRefWidth;
    y_scale = CObjRenderMode.efbHeight / (f64) CObjRefHeight;
    left = cobj->viewport.xmin * x_scale;
    top = cobj->viewport.ymin * y_scale;
    right = cobj->viewport.xmax * x_scale;
    bottom = cobj->viewport.ymax * y_scale;
    width = right - left;
    height = bottom - top;
    if (CObjRenderMode.field_rendering) {
        GXSetViewportJitter(left, top, width, height, 0.0f,
                               1.0f, VIGetNextField());
    } else {
        GXSetViewport(left, top, width, height, 0.0f,
                         1.0f);
    }
    sleft = cobj->scissor.left * x_scale;
    stop = cobj->scissor.top * y_scale;
    right = cobj->scissor.right * x_scale;
    bottom = cobj->scissor.bottom * y_scale;
    width = right - sleft;
    height = bottom - stop;
    GXSetScissor(sleft, stop, width, height);
    GXSetProjection(mtx, makeProjectionMtx(cobj, mtx));
    return TRUE;
}

static BOOL setupTopHalfCamera(HSD_CObj* cobj)
{
    Mtx44 mtx;
    s32 projection_type;
    f32 h_scale;
    f32 rad;
    f32 t;
    f32 w;
    f32 b;
    f32 top;
    f32 bottom;
    f32 left;
    f32 right;
    f32 width;
    f32 height;

    if (cobj->viewport.ymin >= CObjRenderMode.efbHeight) {
        return FALSE;
    }

    left = cobj->viewport.xmin;
    right = cobj->viewport.xmax;
    top = cobj->viewport.ymin;
    bottom = cobj->viewport.ymax;
    bottom = cobj->viewport.ymax < CObjRenderMode.efbHeight ? cobj->viewport.ymax : CObjRenderMode.efbHeight;
    width = right - left;
    height = bottom - top;
    GXSetScissor(left, top, width, height);

    top = cobj->viewport.ymin;
    bottom = cobj->viewport.ymax;
    left = cobj->viewport.xmin;
    right = cobj->viewport.xmax;
    height = (bottom < CObjRenderMode.efbHeight ? bottom : CObjRenderMode.efbHeight) - top;
    h_scale = height / (bottom - top);
    width = right - left;

    GXSetViewport(left, top, width, height, 0.0f, 1.0f);

    switch (cobj->projection_type) {
    case 1:
        projection_type = 0;
        rad = DEG_TO_RAD * (0.5 * cobj->projection_param.perspective.fov);
        t = cobj->near * (f32) tan(rad);
        w = t * cobj->projection_param.perspective.aspect;
        b = t * (1.0f - 2.0f * h_scale);
        C_MTXFrustum(mtx, t, b, -w, w, cobj->near, cobj->far);
        break;
    case 2:
        projection_type = 0;
        C_MTXFrustum(mtx, cobj->projection_param.frustum.top,
                        cobj->projection_param.frustum.top -
                            h_scale * (cobj->projection_param.frustum.top -
                                       cobj->projection_param.frustum.bottom),
                        cobj->projection_param.frustum.left,
                        cobj->projection_param.frustum.right, cobj->near,
                        cobj->far);
        break;
    case 3:
        projection_type = 1;
        C_MTXOrtho(mtx, cobj->projection_param.ortho.top,
                      cobj->projection_param.ortho.top -
                          h_scale * (cobj->projection_param.ortho.top -
                                     cobj->projection_param.ortho.bottom),
                      cobj->projection_param.ortho.left,
                      cobj->projection_param.ortho.right, cobj->near, cobj->far);
        break;
    }
    GXSetProjection(mtx, projection_type);
    return TRUE;
}

static BOOL setupBottomHalfCamera(HSD_CObj* cobj)
{
    Mtx44 mtx;
    s32 projection_type;
    u32 screen_top;
    f32 rad;
    f32 t;
    f32 w;
    f32 top_frustum;
    f32 top;
    f32 bottom;
    f32 left;
    f32 right;
    f32 width;
    f32 h_scale;
    f32 height;
    f32 h;

    screen_top = CObjRenderMode.efbHeight - 8;
    if (cobj->viewport.ymax < screen_top) {
        return FALSE;
    }

    left = cobj->scissor.left;
    right = cobj->scissor.right;
    top = (cobj->scissor.top > screen_top ? cobj->scissor.top : screen_top) - screen_top;
    bottom = cobj->scissor.bottom - screen_top;
    width = right - left;
    height = bottom - top;
    GXSetScissor(left, top, width, height);

    left = cobj->viewport.xmin;
    right = cobj->viewport.xmax;
    top = (cobj->viewport.ymin > screen_top ? cobj->viewport.ymin : screen_top) - screen_top;
    bottom = cobj->viewport.ymax;
    width = right - left;
    height = bottom - cobj->viewport.ymin;
    h = (bottom - screen_top) - top;
    h_scale = h / height;
    GXSetViewport(left, top, width, h, 0.0f, 1.0f);

    switch (cobj->projection_type) {
    case PROJ_PERSPECTIVE:
        projection_type = 0;
        rad = DEG_TO_RAD * (0.5 * cobj->projection_param.perspective.fov);
        t = cobj->near * (f32) tan(rad);
        w = t * cobj->projection_param.perspective.aspect;
        top_frustum = t * (2.0f * h_scale + -1.0f);
        C_MTXFrustum(mtx, top_frustum, -t, -w, w, cobj->near, cobj->far);
        break;
    case PROJ_FRUSTUM:
        projection_type = 0;
        C_MTXFrustum(mtx,
                        __fmadds(h_scale,
                                 cobj->projection_param.frustum.top -
                                     cobj->projection_param.frustum.bottom,
                                 cobj->projection_param.frustum.bottom),
                        cobj->projection_param.frustum.bottom,
                        cobj->projection_param.frustum.left,
                        cobj->projection_param.frustum.right, cobj->near,
                        cobj->far);
        break;
    case PROJ_ORTHO:
        projection_type = 1;
        C_MTXOrtho(mtx,
                      __fmadds(h_scale,
                               cobj->projection_param.ortho.top -
                                   cobj->projection_param.ortho.bottom,
                               cobj->projection_param.ortho.bottom),
                      cobj->projection_param.ortho.bottom,
                      cobj->projection_param.ortho.left,
                      cobj->projection_param.ortho.right, cobj->near, cobj->far);
        break;
    }
    GXSetProjection(mtx, projection_type);
    return TRUE;
}

void HSD_CObjSetupViewingMtx(HSD_CObj* cobj)
{
    Vec3 eyepos;
    Vec3 up_vec;
    Vec3 interest;

    if (!(cobj->flags & 2) && HSD_CObjMtxIsDirty(cobj)) {
        HSD_CObjGetEyePosition(cobj, &eyepos);
        if (HSD_CObjGetUpVector(cobj, &up_vec) == 0) {
            up_vec.x = 0.0f;
            up_vec.y = 1.0f;
            up_vec.z = 0.0f;
        }
        HSD_CObjGetInterest(cobj, &interest);
        C_MTXLookAt(cobj->view_mtx, &eyepos, &up_vec, &interest);
        PSVECSubtract(&interest, &eyepos, &cobj->eyevec);
        vec_normalize_check(&cobj->eyevec, &cobj->eyevec);
        HSD_WObjClearFlags(cobj->eyepos, 2);
        HSD_WObjClearFlags(cobj->interest, 2);
        HSD_CObjClearFlags(cobj, 0x40000000);
        HSD_CObjSetFlags(cobj, 0x80000000);
    }
}

BOOL HSD_CObjSetCurrent(HSD_CObj* cobj)
{
    s32 pass;
    BOOL result;

    if (cobj == NULL) {
        return FALSE;
    }

    pass = HSD_GetCurrentRenderPass();
    _HSD_ZListClear();
    current = cobj;

    switch (pass) {
    case HSD_RP_OFFSCREEN:
        result = setupOffscreenCamera(cobj);
        break;
    case HSD_RP_SCREEN:
        result = setupNormalCamera(cobj);
        break;
    case HSD_RP_TOPHALF:
        result = setupTopHalfCamera(cobj);
        break;
    case HSD_RP_BOTTOMHALF:
        result = setupBottomHalfCamera(cobj);
        break;
    default:
        HSD_PANIC(668, "unkown type of render pass.\n");
        return FALSE;
    }

    if (!result) {
        return FALSE;
    }
    HSD_CObjSetupViewingMtx(cobj);
    return TRUE;
}

void HSD_CObjEndCurrent(void)
{
    _HSD_ZListSort();
    _HSD_ZListDisp();
}

HSD_WObj* HSD_CObjGetInterestWObj(HSD_CObj* cobj)
{
    HSD_ASSERT(705, cobj);
    return cobj->interest;
}

HSD_WObj* HSD_CObjGetEyePositionWObj(HSD_CObj* cobj)
{
    HSD_ASSERT(729, cobj);
    return cobj->eyepos;
}

void HSD_CObjGetInterest(HSD_CObj* cobj, Vec3* interest)
{
    HSD_ASSERT(753, cobj);
    HSD_WObjGetPosition(HSD_CObjGetInterestWObj(cobj), interest);
}

void HSD_CObjSetInterest(HSD_CObj* cobj, Vec3* interest)
{
    HSD_ASSERT(765, cobj);
    HSD_WObjSetPosition(HSD_CObjGetInterestWObj(cobj), interest);
}

void HSD_CObjGetEyePosition(HSD_CObj* cobj, Vec3* position)
{
    HSD_ASSERT(777, cobj);
    HSD_WObjGetPosition(HSD_CObjGetEyePositionWObj(cobj), position);
}

void HSD_CObjSetEyePosition(HSD_CObj* cobj, Vec3* position)
{
    HSD_ASSERT(789, cobj);
    HSD_WObjSetPosition(HSD_CObjGetEyePositionWObj(cobj), position);
}

BOOL HSD_CObjGetEyeVector(HSD_CObj* cobj, Vec3* eye)
{
    Vec3 eyepos;
    Vec3 interest;

    if (cobj == NULL || cobj->eyepos == NULL || cobj->interest == NULL) {
        return FALSE;
    }
    if (!HSD_CObjMtxIsDirty(cobj)) {
        *eye = cobj->eyevec;
        return TRUE;
    }
    HSD_CObjGetEyePosition(cobj, &eyepos);
    HSD_CObjGetInterest(cobj, &interest);
    PSVECSubtract(&interest, &eyepos, eye);
    return !vec_normalize_check(eye, eye);
}

f32 HSD_CObjGetEyeDistance(HSD_CObj* cobj)
{
    Vec3 position;
    Vec3 interest;
    Vec3 look_vector;

    if (cobj == NULL) {
        return 0.0f;
    }
    HSD_ASSERT(850, cobj->eyepos);
    HSD_ASSERT(851, cobj->interest);
    HSD_CObjGetEyePosition(cobj, &position);
    HSD_CObjGetInterest(cobj, &interest);
    PSVECSubtract(&interest, &position, &look_vector);
    return PSVECMag(&look_vector);
}

static Vec3 orig = { 0.0F, 0.0F, 0.0F };
static Vec3 uy = { 0.0F, 1.0F, 0.0F };

static f32 upvec2roll(HSD_CObj* cobj, Vec3* up)
{
    Vec3 v;
    Vec3 eye;
    Mtx vmtx;
    f32 dot;
    f32 nx;
    f32 y;

    if (!HSD_CObjGetEyeVector(cobj, &eye)) {
        return 0.0f;
    }
    dot = 1.0f - fabsf(PSVECDotProduct(up, &eye));
    if (dot < FLT_MIN) {
        return 0.0f;
    }
    C_MTXLookAt(vmtx, &orig, &uy, &eye);
    PSMTXMultVecSR(vmtx, up, &v);
    y = v.y;
    nx = -v.x;
    if (0.0f == y) {
        if (nx >= 0.0f) {
            return 1.5707964f;
        }
        return -1.5707964f;
    }
    return atan2f(nx, y);
}

static BOOL roll2upvec(HSD_CObj* cobj, Vec3* up, f32 roll)
{
    Vec3 eye;
    Vec3 v0;
    Vec3 v1;
    Mtx mtx;

    if (!HSD_CObjGetEyeVector(cobj, &eye)) {
        return 0;
    }
    if (1.0 - fabsf(eye.y) < 0.0001) {
        v0.x = sqrtf(eye.y * eye.y + eye.z * eye.z);
        v0.y = eye.y * (-eye.x / v0.x);
        v0.z = eye.z * (-eye.x / v0.x);
    } else {
        v0.y = sqrtf(eye.x * eye.x + eye.z * eye.z);
        v0.x = eye.x * (-eye.y / v0.y);
        v0.z = eye.z * (-eye.y / v0.y);
    }
    PSMTXRotAxisRad(mtx, &eye, -roll);
    PSMTXMultVecSR(mtx, &v0, &v1);
    PSVECNormalize(&v1, up);
    return 1;
}

BOOL HSD_CObjGetUpVector(HSD_CObj* cobj, Vec3* up)
{
    if (cobj == NULL || up == NULL) {
        return FALSE;
    }
    if (cobj->flags & 1) {
        *up = cobj->u.up;
        return TRUE;
    }
    return roll2upvec(cobj, up, cobj->u.roll);
}

void HSD_CObjSetUpVector(HSD_CObj* cobj, Vec3* up)
{
    Vec3 v;

    if (!cobj || !up) {
        return;
    }
    if (cobj->flags & 1) {
        if (vec_normalize_check(up, &v)) {
            OSReport("illegal up vector.");
            HSD_ASSERT(995, 0);
        }
        if (cobj->u.up.x != v.x || cobj->u.up.y != v.y || cobj->u.up.z != v.z) {
            HSD_CObjSetMtxDirty(cobj);
            cobj->u.up = v;
        }
    } else {
        HSD_CObjSetRoll(cobj, upvec2roll(cobj, up));
    }
}

BOOL HSD_CObjGetLeftVector(HSD_CObj* cobj, Vec3* left)
{
    Vec3 eye;
    Vec3 up;

    if (cobj == NULL || left == NULL) {
        return FALSE;
    }
    if (!HSD_CObjGetEyeVector(cobj, &eye)) {
        return FALSE;
    }
    if (!HSD_CObjGetUpVector(cobj, &up)) {
        return FALSE;
    }
    PSVECCrossProduct(&up, &eye, left);
    return vec_normalize_check(left, left) == 0;
}

void HSD_CObjSetMtxDirty(HSD_CObj* cobj)
{
    cobj->flags |= (1 << 30) | (1 << 31);
}

BOOL HSD_CObjMtxIsDirty(HSD_CObj* cobj)
{
    return (cobj->flags & (1 << 30)) ||
           (cobj->eyepos != NULL && (cobj->eyepos->flags & 2)) ||
           (cobj->interest != NULL && (cobj->interest->flags & 2));
}

void HSD_CObjGetViewingMtx(HSD_CObj* cobj, Mtx mtx)
{
    PSMTXCopy(HSD_CObjGetViewingMtxPtr(cobj), mtx);
}

MtxPtr HSD_CObjGetInvViewingMtxPtrDirect(HSD_CObj* cobj)
{
    if (cobj->flags & (1 << 31)) {
        if (cobj->proj_mtx == NULL) {
            cobj->proj_mtx = HSD_MtxAlloc();
        }
        PSMTXInverse(cobj->view_mtx, *cobj->proj_mtx);
        HSD_CObjClearFlags(cobj, (1 << 31));
    }
    return *cobj->proj_mtx;
}

MtxPtr HSD_CObjGetViewingMtxPtr(HSD_CObj* cobj)
{
    HSD_CObjSetupViewingMtx(cobj);
    return cobj->view_mtx;
}

void HSD_CObjSetRoll(HSD_CObj* cobj, f32 roll)
{
    Vec3 up;

    if (cobj == NULL) {
        return;
    }
    if (cobj->flags & 1) {
        roll2upvec(cobj, &up, roll);
        HSD_CObjSetUpVector(cobj, &up);
    } else {
        if (cobj->u.roll != roll) {
            HSD_CObjSetMtxDirty(cobj);
        }
        cobj->u.roll = roll;
    }
}

f32 HSD_CObjGetFov(HSD_CObj* cobj)
{
    if (cobj == NULL || cobj->projection_type != PROJ_PERSPECTIVE) {
        return 0.0f;
    }
    return cobj->projection_param.perspective.fov;
}

void HSD_CObjSetFov(HSD_CObj* cobj, f32 fov)
{
    if (cobj == NULL || cobj->projection_type != PROJ_PERSPECTIVE) {
        return;
    }
    cobj->projection_param.perspective.fov = fov;
}

f32 HSD_CObjGetAspect(HSD_CObj* cobj)
{
    if (cobj == NULL || cobj->projection_type != PROJ_PERSPECTIVE) {
        return 0.0f;
    }
    return cobj->projection_param.perspective.aspect;
}

void HSD_CObjSetAspect(HSD_CObj* cobj, f32 aspect)
{
    if (cobj == NULL || cobj->projection_type != PROJ_PERSPECTIVE) {
        return;
    }
    cobj->projection_param.perspective.aspect = aspect;
}

f32 HSD_CObjGetNear(HSD_CObj* cobj)
{
    if (cobj == NULL) {
        return 0.0f;
    }
    return cobj->near;
}

void HSD_CObjSetNear(HSD_CObj* cobj, f32 near)
{
    if (cobj != NULL) {
        cobj->near = near;
    }
}

f32 HSD_CObjGetFar(HSD_CObj* cobj)
{
    if (cobj == NULL) {
        return 0.0f;
    }
    return cobj->far;
}

void HSD_CObjSetFar(HSD_CObj* cobj, f32 far)
{
    if (cobj != NULL) {
        cobj->far = far;
    }
}

void HSD_CObjGetScissor(HSD_CObj* cobj, HSD_Scissor* scissor)
{
    if (cobj == NULL) {
        return;
    }
    *scissor = cobj->scissor;
}

void HSD_CObjSetScissor(HSD_CObj* cobj, HSD_Scissor* scissor)
{
    if (cobj == NULL) {
        return;
    }
    cobj->scissor = *scissor;
}

void HSD_CObjSetScissorx4(HSD_CObj* cobj, u16 left, u16 right, u16 top, u16 bottom)
{
    if (cobj == NULL) {
        return;
    }
    cobj->scissor.left = left;
    cobj->scissor.right = right;
    cobj->scissor.top = top;
    cobj->scissor.bottom = bottom;
}

void HSD_CObjGetViewport(HSD_CObj* cobj, HSD_RectS16* viewport)
{
    if (cobj == NULL) {
        return;
    }
    viewport->xmin = cobj->viewport.xmin;
    viewport->xmax = cobj->viewport.xmax;
    viewport->ymin = cobj->viewport.ymin;
    viewport->ymax = cobj->viewport.ymax;
}

void HSD_CObjGetViewportf(HSD_CObj* cobj, HSD_RectF32* viewport)
{
    if (cobj == NULL) {
        return;
    }
    *viewport = cobj->viewport;
}

void HSD_CObjSetViewport(HSD_CObj* cobj, HSD_RectS16* viewport)
{
    if (cobj != NULL) {
        cobj->viewport.xmin = viewport->xmin;
        cobj->viewport.xmax = viewport->xmax;
        cobj->viewport.ymin = viewport->ymin;
        cobj->viewport.ymax = viewport->ymax;
    }
}

void HSD_CObjSetViewportf(HSD_CObj* cobj, HSD_RectF32* viewport)
{
    if (cobj == NULL) {
        return;
    }
    cobj->viewport = *viewport;
}

void HSD_CObjSetViewportfx4(HSD_CObj* cobj, f32 left, f32 right, f32 top, f32 bottom)
{
    if (cobj == NULL) {
        return;
    }
    cobj->viewport.xmin = left;
    cobj->viewport.xmax = right;
    cobj->viewport.ymin = top;
    cobj->viewport.ymax = bottom;
}

s32 HSD_CObjGetProjectionType(HSD_CObj* cobj)
{
    if (cobj == NULL) {
        return 1;
    }
    return cobj->projection_type;
}

void HSD_CObjSetProjectionType(HSD_CObj* cobj, u32 proj_type)
{
    if (cobj == NULL) {
        return;
    }
    cobj->projection_type = proj_type;
}

void HSD_CObjSetPerspective(HSD_CObj* cobj, f32 fov, f32 aspect)
{
    if (cobj == NULL) {
        return;
    }
    cobj->projection_type = PROJ_PERSPECTIVE;
    cobj->projection_param.perspective.fov = fov;
    cobj->projection_param.perspective.aspect = aspect;
}

void HSD_CObjSetFrustum(HSD_CObj* cobj, f32 top, f32 bottom, f32 left, f32 right)
{
    if (cobj == NULL) {
        return;
    }
    cobj->projection_type = PROJ_FRUSTUM;
    cobj->projection_param.frustum.top = top;
    cobj->projection_param.frustum.bottom = bottom;
    cobj->projection_param.frustum.left = left;
    cobj->projection_param.frustum.right = right;
}

void HSD_CObjSetOrtho(HSD_CObj* cobj, f32 top, f32 bottom, f32 left, f32 right)
{
    if (cobj == NULL) {
        return;
    }
    cobj->projection_type = PROJ_ORTHO;
    cobj->projection_param.ortho.top = top;
    cobj->projection_param.ortho.bottom = bottom;
    cobj->projection_param.ortho.left = left;
    cobj->projection_param.ortho.right = right;
}

void HSD_CObjSetFlags(HSD_CObj* cobj, u32 flags)
{
    if (cobj == NULL) {
        return;
    }
    cobj->flags |= flags;
}

void HSD_CObjClearFlags(HSD_CObj* cobj, u32 flags)
{
    if (cobj == NULL) {
        return;
    }
    cobj->flags &= ~flags;
}

HSD_CObj* HSD_CObjGetCurrent(void)
{
    return current;
}

void HSD_CObjSetDefaultClass(HSD_ClassInfo* info)
{
    if (info != NULL) {
        HSD_ASSERT(1938, hsdIsDescendantOf(info, &hsdCObj));
    }
    default_class = info;
}

HSD_CObj* HSD_CObjAlloc(void)
{
    HSD_CObj* cobj = hsdNew(default_class ? default_class : &hsdCObj.parent.parent);
    HSD_ASSERT(1955, cobj);
    return cobj;
}

static inline void CObjResetFlags(HSD_CObj* cobj, u32 flags)
{
    if (cobj != NULL) {
        cobj->flags = (cobj->flags & 0xC0000000) | (flags & 0x3FFFFFFF);
    }
}

static int CObjLoad(HSD_CObj* cobj, HSD_CObjDesc* desc)
{
    static Vec3 up = { 0.0F, 1.0F, 0.0F };

    cobj->flags = desc->common.flags;
    CObjResetFlags(cobj, desc->common.flags);
    HSD_CObjSetViewport(cobj, &desc->common.viewport);
    HSD_CObjSetScissor(cobj, &desc->common.scissor);
    HSD_WObjInit(cobj->eyepos, desc->common.eyepos);
    HSD_WObjInit(cobj->interest, desc->common.interest);
    HSD_CObjSetNear(cobj, desc->common.nnear);
    HSD_CObjSetFar(cobj, desc->common.ffar);
    if (desc->common.flags & 1) {
        if (desc->common.up_vector != NULL) {
            HSD_CObjSetUpVector(cobj, desc->common.up_vector);
        } else {
            HSD_CObjSetUpVector(cobj, &up);
        }
    } else {
        HSD_CObjSetRoll(cobj, desc->common.roll);
    }

    switch (desc->common.projection_type) {
    case PROJ_PERSPECTIVE:
        HSD_CObjSetPerspective(cobj, desc->perspective.fov,
                          desc->perspective.aspect);
        break;
    case PROJ_ORTHO:
        HSD_CObjSetOrtho(cobj, desc->ortho.top, desc->ortho.bottom,
                    desc->ortho.left, desc->ortho.right);
        break;
    case PROJ_FRUSTUM:
        HSD_CObjSetFrustum(cobj, desc->frustum.top, desc->frustum.bottom,
                      desc->frustum.left, desc->frustum.right);
        break;
    default:
        HSD_ASSERT(2001, 0);
        break;
    }
    return 0;
}

HSD_CObj* HSD_CObjLoadDesc(HSD_CObjDesc* desc)
{
    HSD_ClassInfo* info;
    HSD_CObj* cobj;

    if (desc != NULL) {
        if (desc->class_name == NULL || (info = hsdSearchClassInfo(desc->class_name)) == NULL) {
            cobj = HSD_CObjAlloc();
        } else {
            cobj = hsdNew(info);
            HSD_ASSERT(2040, cobj);
        }
        ((HSD_CObjInfo*) cobj->parent.parent.class_info)->load(cobj, desc);
        return cobj;
    }
    return NULL;
}

static int CObjInit(HSD_CObj* cobj)
{
    int status = ((int (*)(void*)) hsdCObj.parent.parent.head.parent->init)(cobj);
    if (status < 0) {
        return status;
    }
    if (cobj != NULL) {
        cobj->flags |= (1 << 30) | (1 << 31);
    }
    cobj->eyepos = HSD_WObjAlloc();
    cobj->interest = HSD_WObjAlloc();
    return 0;
}

static void CObjRelease(HSD_CObj* cobj)
{
    HSD_AObjRemove(cobj->aobj);
    HSD_WObjUnref(HSD_CObjGetEyePositionWObj(cobj));
    HSD_WObjUnref(HSD_CObjGetInterestWObj(cobj));
    if (cobj->proj_mtx != NULL) {
        HSD_MtxFree(cobj->proj_mtx);
    }
    hsdCObj.parent.parent.head.parent->release((HSD_Class*) cobj);
}

static void CObjAmnesia(HSD_ClassInfo* info)
{
    if (info == default_class) {
        default_class = NULL;
    }
    if (info == &hsdCObj.parent.parent) {
        current = NULL;
    }
    hsdCObj.parent.parent.head.parent->amnesia(info);
}

void CObjInfoInit(void)
{
    hsdInitClassInfo(&hsdCObj.parent.parent, &hsdObj.parent, "sysdolphin_base_library", "hsd_cobj", 0x44, 0x9C);
    hsdCObj.parent.parent.init = (void*) CObjInit;
    hsdCObj.parent.parent.release = (void*) CObjRelease;
    hsdCObj.parent.parent.amnesia = CObjAmnesia;
    hsdCObj.load = CObjLoad;
    hsdCObj.update = CObjUpdateFunc;
}
