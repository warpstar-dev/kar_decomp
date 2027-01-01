#ifndef _KAR_HSD_JOBJ_H_
#define _KAR_HSD_JOBJ_H_

/*
 * KAR jobj.h subset. Struct layout is the same as Melee (0x88 bytes);
 * HSD_JObjInfo gains an `update` slot at 0x50. Inline assert line numbers
 * are KAR's (docs/idioms/hsd-kar-layouts.md §5), not Melee's.
 */

#include <sysdolphin/baselib/forward.h>
#include <sysdolphin/baselib/class.h>
#include <dolphin/mtx.h> /* PSMTXCopy */
#include <sysdolphin/baselib/debug.h>
#include <sysdolphin/baselib/object.h>
#include <sysdolphin/baselib/hsdtypes.h>
#include <sysdolphin/baselib/hsdproto.h> /* HSD_JObjSetupMatrixSub, HSD_JObjSetMtxDirtySub, Anim/ReqAnim */

/* struct HSD_JObj, HSD_Joint and the JOBJ_* flag bits: sysdolphin/baselib/hsdtypes.h */

typedef struct HSD_JObjInfo {
    HSD_ObjInfo parent;
    int (*load)(HSD_JObj* jobj, HSD_Joint* joint, HSD_JObj* jobj_2); /* 0x3C */
    void (*make_mtx)(HSD_JObj* jobj);                                 /* 0x40 */
    void (*make_pmtx)(HSD_JObj* jobj, Mtx mtx, Mtx rmtx);             /* 0x44 */
    void (*disp)(HSD_JObj* jobj, Mtx vmtx, Mtx pmtx, u32 trsp_mask,
                 u32 rendermode);                                     /* 0x48 */
    void (*release_child)(HSD_JObj* jobj);                            /* 0x4C */
    HSD_ObjUpdateFunc update;                                         /* 0x50 KAR */
} HSD_JObjInfo;

/* lib/jobj.c: the JObj class (rd_intp_jobj and the a2d model classes derive from it) */
extern HSD_JObjInfo hsdJObj;

/* Melee jobj.h: which member of the u union a JObj uses, and its class methods. */
#define union_type_ptcl(o) ((o)->flags & JOBJ_PTCL ? true : false)
#define union_type_spline(o) ((o)->flags & JOBJ_SPLINE ? true : false)
#define union_type_dobj(o) ((o)->flags & (JOBJ_PTCL | JOBJ_SPLINE) ? false : true)

#define HSD_JOBJ_INFO(i) ((HSD_JObjInfo*) (i))
#define HSD_JOBJ_METHOD(o) HSD_JOBJ_INFO((o)->object.parent.class_info)

/* lib/jobj.c */
struct HSD_AnimJoint;
struct HSD_MatAnimJoint;
struct HSD_ShapeAnimJoint;
#ifdef __cplusplus
extern "C" {
#endif
struct HSD_ClassInfo;
struct HSD_AObj;
struct HSD_Joint;
struct HSD_JObj;
void HSD_JObjUnrefThis(HSD_JObj* jobj);
u32 HSD_JObjGetFlags(HSD_JObj* jobj);
void HSD_JObjMakeMatrix(HSD_JObj* jobj);
HSD_JObj* HSD_JObjAlloc(void);
void HSD_JObjResolveRefsAll(HSD_JObj* jobj, HSD_Joint* joint);
void HSD_JObjRemoveAll(HSD_JObj* jobj);
void HSD_JObjSetFlags(HSD_JObj* jobj, u32 flags);
void HSD_JObjClearFlags(HSD_JObj* jobj, u32 flags);
void HSD_JObjRemoveAnimAll(HSD_JObj* jobj);
HSD_JObj* HSD_JObjRemove(HSD_JObj* jobj);
void HSD_JObjReqAnimAllByFlags(HSD_JObj* jobj, u32 flags, f32 frame);
void JObjSortAnim(struct HSD_AObj* aobj);
void JObjUpdateFunc(void* obj, u32 type, HSD_ObjData* val);
HSD_DObj* HSD_JObjGetDObj(HSD_JObj* jobj);
void HSD_JObjSetDefaultClass(HSD_ClassInfo* info);
/* definer forms of src/lib/jobj.c's forward declarations (Melee jobj.h has JObjAnimAll, HSD_JObjGetPrev) */
HSD_JObj* HSD_JObjGetPrev(HSD_JObj* jobj);
void JObjAnimAll(HSD_JObj* jobj);
#ifdef __cplusplus
}
#endif

static inline HSD_JObj* HSD_JObjGetChild(HSD_JObj* jobj)
{
    if (jobj == NULL) {
        return 0;
    } else {
        return jobj->child;
    }
}

static inline HSD_JObj* HSD_JObjGetNext(HSD_JObj* jobj)
{
    if (jobj == NULL) {
        return 0;
    } else {
        return jobj->next;
    }
}

static inline HSD_JObj* HSD_JObjGetParent(HSD_JObj* jobj)
{
    if (jobj == NULL) {
        return 0;
    } else {
        return jobj->parent;
    }
}

static inline void HSD_JObjRef(HSD_JObj* jobj)
{
    if (jobj != NULL) {
        ref_INC(jobj);
    }
}

static inline HSD_RObj* HSD_JObjGetRObj(HSD_JObj* jobj)
{
    HSD_ASSERT(0x1C7, jobj);
    return jobj->robj;
}

static inline bool HSD_JObjMtxIsDirty(HSD_JObj* jobj)
{
    HSD_ASSERT(0x25D, jobj);
    return !(jobj->flags & JOBJ_USER_DEF_MTX) && (jobj->flags & JOBJ_MTX_DIRTY);
}

static inline void HSD_JObjSetupMatrix(HSD_JObj* jobj)
{
    if (!jobj || !HSD_JObjMtxIsDirty(jobj)) {
        return;
    }
    HSD_JObjSetupMatrixSub(jobj);
}

#define HSD_JObjSetMtxDirty(jobj)                                             \
    {                                                                         \
        if ((jobj) != NULL && !HSD_JObjMtxIsDirty(jobj)) {                    \
            HSD_JObjSetMtxDirtySub(jobj);                                 \
        }                                                                     \
    }

static inline void HSD_JObjSetRotation(HSD_JObj* jobj, Quaternion* rotate)
{
    HSD_ASSERT(0x290, jobj);
    HSD_ASSERT(0x291, rotate);
    jobj->rotate = *rotate;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}

static inline void HSD_JObjSetRotationX(HSD_JObj* jobj, f32 x)
{
    HSD_ASSERT(0x2A4, jobj);
    HSD_ASSERT(0x2A5, !(jobj->flags & JOBJ_USE_QUATERNION));
    jobj->rotate.x = x;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}

static inline void HSD_JObjSetRotationY(HSD_JObj* jobj, f32 y)
{
    HSD_ASSERT(0x2B8, jobj);
    HSD_ASSERT(0x2B9, !(jobj->flags & JOBJ_USE_QUATERNION));
    jobj->rotate.y = y;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}

static inline void HSD_JObjSetRotationZ(HSD_JObj* jobj, f32 z)
{
    HSD_ASSERT(0x2CC, jobj);
    HSD_ASSERT(0x2CD, !(jobj->flags & JOBJ_USE_QUATERNION));
    jobj->rotate.z = z;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}

static inline void HSD_JObjGetRotation(HSD_JObj* jobj, Quaternion* rotate)
{
    HSD_ASSERT(0x2DD, jobj);
    HSD_ASSERT(0x2DE, rotate);
    *rotate = jobj->rotate;
}

static inline f32 HSD_JObjGetRotationX(HSD_JObj* jobj)
{
    HSD_ASSERT(0x2EC, jobj);
    return jobj->rotate.x;
}

static inline f32 HSD_JObjGetRotationY(HSD_JObj* jobj)
{
    HSD_ASSERT(0x2FA, jobj);
    return jobj->rotate.y;
}

static inline f32 HSD_JObjGetRotationZ(HSD_JObj* jobj)
{
    HSD_ASSERT(0x308, jobj);
    return jobj->rotate.z;
}

static inline void HSD_JObjSetScale(HSD_JObj* jobj, Vec3* scale)
{
    HSD_ASSERT(0x316, jobj);
    HSD_ASSERT(0x317, scale);
    jobj->scale = *scale;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}

static inline void HSD_JObjSetScaleX(HSD_JObj* jobj, f32 x)
{
    HSD_ASSERT(0x325, jobj);
    jobj->scale.x = x;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}

static inline void HSD_JObjSetScaleY(HSD_JObj* jobj, f32 y)
{
    HSD_ASSERT(0x333, jobj);
    jobj->scale.y = y;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}

static inline void HSD_JObjSetScaleZ(HSD_JObj* jobj, f32 z)
{
    HSD_ASSERT(0x341, jobj);
    jobj->scale.z = z;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}

static inline void HSD_JObjGetScale(HSD_JObj* jobj, Vec3* scale)
{
    HSD_ASSERT(0x351, jobj);
    HSD_ASSERT(0x352, scale);
    *scale = jobj->scale;
}

static inline f32 HSD_JObjGetScaleX(HSD_JObj* jobj)
{
    HSD_ASSERT(0x383, jobj);
    return jobj->scale.x;
}

static inline f32 HSD_JObjGetScaleY(HSD_JObj* jobj)
{
    HSD_ASSERT(0x38F, jobj);
    return jobj->scale.y;
}

static inline void HSD_JObjSetTranslate(HSD_JObj* jobj, const Vec3* translate)
{
    HSD_ASSERT(0x3A9, jobj);
    HSD_ASSERT(0x3AA, translate);
    jobj->translate = *translate;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}

static inline void HSD_JObjSetTranslateX(HSD_JObj* jobj, f32 x)
{
    HSD_ASSERT(0x3B8, jobj);
    jobj->translate.x = x;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}

static inline void HSD_JObjSetTranslateY(HSD_JObj* jobj, f32 y)
{
    HSD_ASSERT(0x3C6, jobj);
    jobj->translate.y = y;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}

static inline void HSD_JObjSetTranslateZ(HSD_JObj* jobj, f32 z)
{
    HSD_ASSERT(0x3D4, jobj);
    jobj->translate.z = z;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}

static inline void HSD_JObjGetTranslation(HSD_JObj* jobj, Vec3* translate)
{
    HSD_ASSERT(0x3E4, jobj);
    HSD_ASSERT(0x3E5, translate);
    *translate = jobj->translate;
}

static inline f32 HSD_JObjGetTranslationX(HSD_JObj* jobj)
{
    HSD_ASSERT(0x3F1, jobj);
    return jobj->translate.x;
}

static inline f32 HSD_JObjGetTranslationY(HSD_JObj* jobj)
{
    HSD_ASSERT(0x3FD, jobj);
    return jobj->translate.y;
}

static inline f32 HSD_JObjGetTranslationZ(HSD_JObj* jobj)
{
    HSD_ASSERT(0x409, jobj);
    return jobj->translate.z;
}

static inline void HSD_JObjAddRotationX(HSD_JObj* jobj, f32 x)
{
    HSD_ASSERT(0x412, jobj);
    jobj->rotate.x += x;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}

static inline void HSD_JObjAddRotationY(HSD_JObj* jobj, f32 y)
{
    HSD_ASSERT(0x41D, jobj);
    jobj->rotate.y += y;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}

static inline void HSD_JObjAddTranslationX(HSD_JObj* jobj, f32 x)
{
    HSD_ASSERT(0x455, jobj);
    jobj->translate.x += x;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}

static inline void HSD_JObjAddTranslationY(HSD_JObj* jobj, f32 y)
{
    HSD_ASSERT(0x460, jobj);
    jobj->translate.y += y;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}

static inline void HSD_JObjAddTranslationZ(HSD_JObj* jobj, f32 z)
{
    HSD_ASSERT(0x46B, jobj);
    jobj->translate.z += z;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}

static inline MtxPtr HSD_JObjGetMtxPtr(HSD_JObj* jobj)
{
    HSD_ASSERT(0x47C, jobj);
    HSD_JObjSetupMatrix(jobj);
    return jobj->mtx;
}

static inline void HSD_JObjCopyMtx(HSD_JObj* jobj, MtxPtr mtx)
{
    HSD_ASSERT(0x495, jobj);
    HSD_ASSERT(0x496, mtx);
    PSMTXCopy(mtx, jobj->mtx);
    jobj->flags |= JOBJ_USER_DEF_MTX | JOBJ_MTX_INDEP_PARENT | JOBJ_MTX_INDEP_SRT;
    HSD_JObjSetMtxDirty(jobj);
}

/* takes back what HSD_JObjCopyMtx sets */
static inline void HSD_JObjClearMtxFlags(HSD_JObj* jobj)
{
    HSD_ASSERT(0x4AF, jobj);
    jobj->flags &= ~(JOBJ_USER_DEF_MTX | JOBJ_MTX_INDEP_PARENT | JOBJ_MTX_INDEP_SRT);
    HSD_JObjSetMtxDirty(jobj);
}

static inline void HSD_JObjRefThis(HSD_JObj* jobj)
{
    if (jobj != NULL) {
        iref_INC(jobj);
    }
}

void HSD_JObjCheckDepend(HSD_JObj* jobj);
void JObjResetRST(struct HSD_JObj* jobj, struct HSD_Joint* joint);
void HSD_JObjDeleteRObj(HSD_JObj* jobj, HSD_RObj* robj);
void HSD_JObjPrependRObj(HSD_JObj* jobj, HSD_RObj* robj);

struct HSD_JObj;

struct HSD_JObj;
#ifdef __cplusplus
extern "C" {
#endif
void HSD_JObjRemoveAnimByFlags(struct HSD_JObj* jobj, u32 flags);
void HSD_JObjSetJSoundCallback(void* cb);
s32 JObjLoad(struct HSD_JObj* jobj, struct HSD_Joint* joint);
void HSD_JObjResolveRefs(struct HSD_JObj* jobj, struct HSD_Joint* joint);
void HSD_JObjSetDPtclCallback(void* cb);
void HSD_JObjModifyFlags(struct HSD_JObj* jobj, u32 flags, u32 mask);
void HSD_JObjSetCurrent(struct HSD_JObj* jobj);
struct HSD_JObj* HSD_JObjGetCurrent(void);
struct HSD_JObj* jobj_get_effector_checked(struct HSD_JObj* eff);
void resolveIKJoint1(struct HSD_JObj* jobj);
void resolveIKJoint2(struct HSD_JObj* jobj);

struct HSD_JObj;
struct HSD_Joint;
void HSD_JObjResetRST(struct HSD_JObj* jobj, struct HSD_Joint* joint);
typedef void (*HSD_JObjWalkTreeCallback)(struct HSD_JObj*, f32**, s32);
void HSD_JObjWalkTree0(struct HSD_JObj* jobj, HSD_JObjWalkTreeCallback cb, f32** cb_args);
void HSD_JObjAddChild(struct HSD_JObj* jobj, struct HSD_JObj* child);
struct HSD_JObj* HSD_JObjReparent(struct HSD_JObj* jobj, struct HSD_JObj* parent);
struct ItWork;
s32 Item_SetJObjOrientation(struct ItWork* p, HSD_JObj* j, Vec3* a, Vec3* b);
void JObjInfoInit(void);
void HSD_JObjSetPtclTargetCallback(void (*cb)(HSD_JObj*, s32));
int JObjInit(void* o);
void JObjReleaseChild(struct HSD_JObj* jobj);
void JObjRelease(void* o);
void JObjAmnesia(struct HSD_ClassInfo* info);

#ifdef __cplusplus
}
#endif

#endif
