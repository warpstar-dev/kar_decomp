#ifndef _KAR_HSD_COBJ_H_
#define _KAR_HSD_COBJ_H_

/* KAR cobj.h subset. Same as Melee through proj_mtx (0x88), plus eyevec at
 * 0x8C (size 0x9C); HSD_CObjInfo gains `update` at 0x40. */

#include <sysdolphin/baselib/forward.h>
#include <sysdolphin/baselib/object.h>
#include <sysdolphin/baselib/hsdtypes.h> /* HSD_CObj, HSD_RectF32, HSD_Scissor, PROJ_* */

/* Same as Melee (and kar_wj): integer viewport of HSD_CObjSetViewport and the camera descriptor. */
typedef struct HSD_RectS16 {
    s16 xmin;
    s16 xmax;
    s16 ymin;
    s16 ymax;
} HSD_RectS16;

/*
 * The camera descriptor (Melee cobj.h): a union over the projection modes.
 * CObjLoad reads the common block, then perspective.fov/aspect (0x30/0x34) or
 * frustum/ortho top..right (0x30..0x3C) by projection_type; HSD_CObjLoadDesc
 * reads class_name.
 */
typedef struct HSD_CameraDescCommon {
    /* 0x00 */ char* class_name;
    /* 0x04 */ u16 flags;
    /* 0x06 */ u16 projection_type;
    /* 0x08 */ HSD_RectS16 viewport;
    /* 0x10 */ HSD_Scissor scissor;
    /* 0x18 */ struct HSD_WObjDesc* eyepos;
    /* 0x1C */ struct HSD_WObjDesc* interest;
    /* 0x20 */ f32 roll;
    /* 0x24 */ Vec3* up_vector;
    /* 0x28 */ f32 nnear;
    /* 0x2C */ f32 ffar;
} HSD_CameraDescCommon;

typedef struct HSD_CameraDescFrustum {
    /* 0x00 */ char* class_name;
    /* 0x04 */ u16 flags;
    /* 0x06 */ u16 projection_type;
    /* 0x08 */ HSD_RectS16 viewport;
    /* 0x10 */ HSD_Scissor scissor;
    /* 0x18 */ struct HSD_WObjDesc* eyepos;
    /* 0x1C */ struct HSD_WObjDesc* interest;
    /* 0x20 */ f32 roll;
    /* 0x24 */ Vec3* up_vector;
    /* 0x28 */ f32 nnear;
    /* 0x2C */ f32 ffar;
    /* 0x30 */ f32 top;
    /* 0x34 */ f32 bottom;
    /* 0x38 */ f32 left;
    /* 0x3C */ f32 right;
} HSD_CameraDescFrustum;

typedef struct HSD_CameraDescPerspective {
    /* 0x00 */ char* class_name;
    /* 0x04 */ u16 flags;
    /* 0x06 */ u16 projection_type;
    /* 0x08 */ HSD_RectS16 viewport;
    /* 0x10 */ HSD_Scissor scissor;
    /* 0x18 */ struct HSD_WObjDesc* eyepos;
    /* 0x1C */ struct HSD_WObjDesc* interest;
    /* 0x20 */ f32 roll;
    /* 0x24 */ Vec3* up_vector;
    /* 0x28 */ f32 nnear;
    /* 0x2C */ f32 ffar;
    /* 0x30 */ f32 fov;
    /* 0x34 */ f32 aspect;
} HSD_CameraDescPerspective;

typedef union HSD_CObjDesc {
    char* class_name;
    HSD_CameraDescCommon common;
    HSD_CameraDescFrustum frustum;
    HSD_CameraDescFrustum ortho;
    HSD_CameraDescPerspective perspective;
} HSD_CObjDesc;

/* Same as Melee: the camera's animation set (HSD_CObjAddAnim). */
typedef struct HSD_CameraAnim {
    HSD_AObjDesc* aobjdesc;
    struct HSD_WObjAnim* eye_anim;
    struct HSD_WObjAnim* interest_anim;
} HSD_CameraAnim;

typedef struct HSD_CObjInfo {
    HSD_ObjInfo parent;
    int (*load)(HSD_CObj* cobj, HSD_CObjDesc* desc); /* 0x3C */
    HSD_ObjUpdateFunc update;                        /* 0x40 KAR */
} HSD_CObjInfo;

extern HSD_CObjInfo hsdCObj;

/* lib/cobj.c (cobj.c) */
#ifdef __cplusplus
extern "C" {
#endif
void HSD_CObjSetDefaultClass(HSD_ClassInfo* info);
HSD_CObj* HSD_CObjAlloc(void);
HSD_CObj* HSD_CObjLoadDesc(HSD_CObjDesc* desc);
void HSD_CObjAnim(HSD_CObj* cobj);
void HSD_CObjReqAnim(HSD_CObj* cobj, f32 startframe);
void HSD_CObjAddAnim(HSD_CObj* cobj, HSD_CameraAnim* canim);
void HSD_CObjSetupViewingMtx(HSD_CObj* cobj);
BOOL HSD_CObjSetCurrent(HSD_CObj* cobj);
void HSD_CObjEndCurrent(void);
HSD_CObj* HSD_CObjGetCurrent(void);
HSD_WObj* HSD_CObjGetInterestWObj(HSD_CObj* cobj);
HSD_WObj* HSD_CObjGetEyePositionWObj(HSD_CObj* cobj);
void HSD_CObjGetInterest(HSD_CObj* cobj, Vec3* interest);
void HSD_CObjSetInterest(HSD_CObj* cobj, Vec3* interest);
void HSD_CObjGetEyePosition(HSD_CObj* cobj, Vec3* position);
void HSD_CObjSetEyePosition(HSD_CObj* cobj, Vec3* position);
BOOL HSD_CObjGetEyeVector(HSD_CObj* cobj, Vec3* eye);
f32 HSD_CObjGetEyeDistance(HSD_CObj* cobj);
BOOL HSD_CObjGetUpVector(HSD_CObj* cobj, Vec3* up);
void HSD_CObjSetUpVector(HSD_CObj* cobj, Vec3* up);
BOOL HSD_CObjGetLeftVector(HSD_CObj* cobj, Vec3* left);
void HSD_CObjSetMtxDirty(HSD_CObj* cobj);
BOOL HSD_CObjMtxIsDirty(HSD_CObj* cobj);
void HSD_CObjGetViewingMtx(HSD_CObj* cobj, Mtx mtx);
MtxPtr HSD_CObjGetInvViewingMtxPtrDirect(HSD_CObj* cobj);
MtxPtr HSD_CObjGetViewingMtxPtr(HSD_CObj* cobj);
void HSD_CObjSetRoll(HSD_CObj* cobj, f32 roll);
f32 HSD_CObjGetFov(HSD_CObj* cobj);
void HSD_CObjSetFov(HSD_CObj* cobj, f32 fov);
f32 HSD_CObjGetAspect(HSD_CObj* cobj);
void HSD_CObjSetAspect(HSD_CObj* cobj, f32 aspect);
f32 HSD_CObjGetNear(HSD_CObj* cobj);
void HSD_CObjSetNear(HSD_CObj* cobj, f32 near);
f32 HSD_CObjGetFar(HSD_CObj* cobj);
void HSD_CObjSetFar(HSD_CObj* cobj, f32 far);
void HSD_CObjSetScissorx4(HSD_CObj* cobj, u16 left, u16 right, u16 top, u16 bottom);
void HSD_CObjGetViewportf(HSD_CObj* cobj, HSD_RectF32* viewport);
void HSD_CObjSetViewportf(HSD_CObj* cobj, HSD_RectF32* viewport);
void HSD_CObjSetViewport(HSD_CObj* cobj, HSD_RectS16* viewport);
void HSD_CObjSetScissor(HSD_CObj* cobj, HSD_Scissor* scissor);
void HSD_CObjSetViewportfx4(HSD_CObj* cobj, f32 left, f32 right, f32 top, f32 bottom);
s32 HSD_CObjGetProjectionType(HSD_CObj* cobj);
void HSD_CObjSetProjectionType(HSD_CObj* cobj, u32 proj_type);
void HSD_CObjSetPerspective(HSD_CObj* cobj, f32 fov, f32 aspect);
void HSD_CObjSetFrustum(HSD_CObj* cobj, f32 top, f32 bottom, f32 left, f32 right);
void HSD_CObjSetOrtho(HSD_CObj* cobj, f32 top, f32 bottom, f32 left, f32 right);
void HSD_CObjSetFlags(HSD_CObj* cobj, u32 flags);
void HSD_CObjClearFlags(HSD_CObj* cobj, u32 flags);
void HSD_CObjGetScissor(HSD_CObj* cobj, HSD_Scissor* scissor);

struct HSD_CObj;
void HSD_CObjEraseScreen(struct HSD_CObj* cobj, s32 enable_color, s32 enable_alpha, s32 enable_depth);
struct HSD_RectS16;
void HSD_CObjGetViewport(struct HSD_CObj* cobj, struct HSD_RectS16* viewport);
void CObjInfoInit(void);

#ifdef __cplusplus
}
#endif

static inline MtxPtr HSD_CObjGetViewingMtxPtrDirect(HSD_CObj* cobj)
{
    return cobj->view_mtx;
}

#endif
