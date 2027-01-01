#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "dolphin/mtx.h"
#include "game/lbvector.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/lbairride.h"
#include "msl/runtime.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/robj.h"
#include "sysdolphin/baselib/mobj.h"
#include "sysdolphin/baselib/tobj.h"
#include "msl/string.h"
#include "msl/stdio.h"
#include "sysdolphin/baselib/texp.h"
#include "sysdolphin/baselib/quatlib.h"

/* the file's tables, ahead of the functions' strings (lbFormatBuildDate reads its format strings through this block's base) */
s32 var_tevRegColorArgs[8] = { 14, 14, 14, 14, 2, 4, 6, 0 };
s32 var_tevRegKColorSels[4] = { 12, 13, 14, 15 };
s32 var_tevRegSlots[4] = { 7, 4, 5, 6 };
s32 var_tevRegAlphaArgs[8] = { 6, 6, 6, 6, 1, 2, 3, 0 };
s32 var_tevRegKAlphaSels[8] = { 28, 29, 30, 31, 7, 4, 5, 6 };
/* the joint lbGetDummyJoint hands out (identity transform, no children) */
HSD_Joint lbDummyJoint = { NULL, 0, NULL, NULL, NULL, { 0.0f, 0.0f, 0.0f }, { 1.0f, 1.0f, 1.0f }, { 0.0f, 0.0f, 0.0f }, NULL, NULL };

void JObj_GetWorldPosition(HSD_JObj* jobj, Vec3* offset, Vec3* out)
{
    Vec3 zero;
    Quaternion rot;
    Vec3 scale;
    f32 (*m)[4];
    f32 fzero = 0.0f; /* a literal 0.0f in the compares swaps the fcmpu operands */

    if (offset == NULL) {
        offset = &zero;
        zero.z = 0.0f;
        zero.y = 0.0f;
        zero.x = 0.0f;
    }
    if (jobj == NULL) {
        *out = *offset;
        return;
    }
    if (HSD_JObjGetParent(jobj) != NULL || (HSD_JObjGetFlags(jobj) & 0x800000)) {
        if (offset == NULL || (offset->x == fzero && offset->y == fzero &&
                               offset->z == fzero)) {
            m = HSD_JObjGetMtxPtr(jobj);
            out->x = m[0][3];
            out->y = m[1][3];
            out->z = m[2][3];
        } else {
            PSMTXMultVec(HSD_JObjGetMtxPtr(jobj), offset, out);
        }
    } else {
        if (offset == NULL || (offset->x == fzero && offset->y == fzero &&
                               offset->z == fzero)) {
            HSD_JObjGetTranslation(jobj, out);
        } else {
            HSD_JObjGetRotation(jobj, &rot);
            HSD_JObjGetScale(jobj, &scale);
            if (rot.x == fzero && rot.y == fzero &&
                rot.z == fzero && 1.0f == scale.x &&
                1.0f == scale.y && 1.0f == scale.z) {
                HSD_JObjGetTranslation(jobj, out);
                out->x += offset->x;
                out->y += offset->y;
                out->z += offset->z;
            } else {
                PSMTXMultVec(HSD_JObjGetMtxPtr(jobj), offset, out);
            }
        }
    }
}

void lbMakeOrientationMtx(Mtx m, Vec3* a, Vec3* b, Vec3* t, Vec3* s) {
    Vec3 v;

    lbvector_CrossNormalize(b, a, &v);
    m[0][0] = v.x * s->x;
    m[1][0] = v.y * s->x;
    m[2][0] = v.z * s->x;
    m[0][1] = b->x * s->y;
    m[1][1] = b->y * s->y;
    m[2][1] = b->z * s->y;
    m[0][2] = a->x * s->z;
    m[1][2] = a->y * s->z;
    m[2][2] = a->z * s->z;
    m[0][3] = t->x;
    m[1][3] = t->y;
    m[2][3] = t->z;
}

void JObj_SetOrientationMtx(HSD_JObj* jobj, Vec3* a, Vec3* b, Vec3* t, f32 s)
{
    Vec3 v;
    f32 m[3][4];

    lbvector_CrossNormalize(b, a, &v);
    m[0][0] = v.x * s;
    m[1][0] = v.y * s;
    m[2][0] = v.z * s;
    m[0][1] = b->x * s;
    m[1][1] = b->y * s;
    m[2][1] = b->z * s;
    m[0][2] = a->x * s;
    m[1][2] = a->y * s;
    m[2][2] = a->z * s;
    m[0][3] = t->x;
    m[1][3] = t->y;
    m[2][3] = t->z;
    HSD_JObjCopyMtx(jobj, m);
}

void JObj_GetOrientation(HSD_JObj* jobj, Vec3* a, Vec3* b, Vec3* c)
{
    f32 (*m)[4] = HSD_JObjGetMtxPtr(jobj);

    c->x = m[0][0];
    c->y = m[1][0];
    c->z = m[2][0];
    lbvector_NormalizeWithAxisFallback(c, c);
    b->x = m[0][1];
    b->y = m[1][1];
    b->z = m[2][1];
    lbvector_NormalizeWithAxisFallback(b, b);
    a->x = m[0][2];
    a->y = m[1][2];
    a->z = m[2][2];
    lbvector_NormalizeWithAxisFallback(a, a);
}

void JObj_GetPositionOrientation(HSD_JObj* jobj, Vec3* pos, Vec3* b, Vec3* c)
{
    HSD_JObjGetMtxPtr(jobj);
    pos->x = jobj->mtx[0][3];
    pos->y = jobj->mtx[1][3];
    pos->z = jobj->mtx[2][3];
    c->x = jobj->mtx[0][0];
    c->y = jobj->mtx[1][0];
    c->z = jobj->mtx[2][0];
    lbvector_NormalizeWithAxisFallback(c, c);
    b->x = jobj->mtx[0][2];
    b->y = jobj->mtx[1][2];
    b->z = jobj->mtx[2][2];
    lbvector_NormalizeWithAxisFallback(b, b);
}

s32 JObj_IsAObjPlaying(HSD_JObj* jobj)
{
    s32 result = 0;
    if (jobj->aobj != NULL && !(HSD_AObjGetFlags(jobj->aobj) & 0x40000000)) {
        result = 1;
    }
    return result;
}

s32 JObj_IsAnimPlaying(HSD_JObj* jobj)
{
    HSD_JObj* root = jobj;
    HSD_JObj* p;

    if (jobj == NULL || (jobj->flags & 0x1000)) {
        return 0;
    }
    if (jobj->child == NULL) {
        return JObj_IsAObjPlaying(jobj);
    }
    while (1) {
        if (JObj_IsAObjPlaying(jobj)) {
            return 1;
        }
        if ((jobj->child == NULL && jobj->next == NULL) || (jobj->flags & 0x1000)) {
            while (1) {
                p = jobj->parent;
                if (p == root) {
                    return 0;
                }
                if (p->next != NULL) {
                    jobj = p->next;
                    break;
                }
                jobj = p;
            }
        } else if (jobj->child != NULL) {
            jobj = jobj->child;
        } else {
            jobj = jobj->next;
        }
    }
}

static inline HSD_DObj* HSD_JObjGetDObj(HSD_JObj* jobj)
{
    HSD_ASSERT(0x1B8, union_type_dobj(jobj));
    return jobj->u.dobj;
}

s32 lbIsMatAnimPlaying(HSD_JObj* jobj)
{
    HSD_DObj* dobj;
    for (dobj = HSD_JObjGetDObj(jobj); dobj != NULL; dobj = dobj->next) {
        if (dobj->mobj != NULL && dobj->mobj->aobj != NULL && dobj->mobj->aobj != NULL && !(HSD_AObjGetFlags(dobj->mobj->aobj) & 0x40000000)) {
            return 1;
        }
    }
    return 0;
}

static inline s32 sTObjAnimeAll(HSD_JObj* jobj)
{
    HSD_DObj* dobj;
    HSD_ASSERT(0x1D1, union_type_dobj(jobj));
    for (dobj = jobj->u.dobj; dobj != NULL; dobj = dobj->next) {
        if (dobj->mobj != NULL && dobj->mobj->tobj != NULL && dobj->mobj->tobj->aobj != NULL && dobj->mobj->tobj->aobj != NULL && !(HSD_AObjGetFlags(dobj->mobj->tobj->aobj) & 0x40000000)) {
            return 1;
        }
    }
    return 0;
}

static inline s32 anyObjAnimeAll(HSD_JObj* jobj)
{
    if (lbIsMatAnimPlaying(jobj)) {
        return 1;
    }
    if (sTObjAnimeAll(jobj)) {
        return 1;
    }
    return 0;
}

s32 JObj_IsMatAnimPlaying(HSD_JObj* jobj)
{
    HSD_JObj* root = jobj;
    HSD_JObj* p;

    if (jobj == NULL || (jobj->flags & 0x1000)) {
        return 0;
    }
    if (jobj->child == NULL) {
        return anyObjAnimeAll(jobj);
    }
    while (1) {
        if (anyObjAnimeAll(jobj)) {
            return 1;
        }
        if ((jobj->child == NULL && jobj->next == NULL) || (jobj->flags & 0x1000)) {
            while (1) {
                p = jobj->parent;
                if (p == root) {
                    return 0;
                }
                if (p->next != NULL) {
                    jobj = p->next;
                    break;
                }
                jobj = p;
            }
        } else if (jobj->child != NULL) {
            jobj = jobj->child;
        } else {
            jobj = jobj->next;
        }
    }
}

s32 JObj_IsAObjRewinded(HSD_JObj* jobj)
{
    HSD_AObj* aobj = jobj->aobj;
    if (aobj != NULL && (aobj->flags & AOBJ_REWINDED)) {
        return 1;
    }
    return 0;
}

s32 JObj_IsAnimRewinded(HSD_JObj* jobj) {
    HSD_JObj* root = jobj;
    HSD_JObj* parent;
    HSD_AObj* aobj;
    BOOL rewound;

    if (jobj == NULL || (jobj->flags & JOBJ_INSTANCE) != 0) {
        return FALSE;
    }

    if (jobj->child == NULL) {
        aobj = jobj->aobj;
        if (aobj != NULL && (aobj->flags & AOBJ_REWINDED) != 0) {
            return TRUE;
        }
        return FALSE;
    }

    for (;;) {
        aobj = jobj->aobj;
        if (aobj != NULL && (aobj->flags & AOBJ_REWINDED) != 0) {
            rewound = TRUE;
        } else {
            rewound = FALSE;
        }
        if (rewound) {
            return TRUE;
        }
        if ((jobj->child != NULL || jobj->next != NULL) && (jobj->flags & JOBJ_INSTANCE) == 0) {
            goto descend;
        }
        for (;;) {
            parent = jobj->parent;
            if (parent == root) {
                return FALSE;
            }
            if (parent->next != NULL) {
                jobj = parent->next;
                break;
            }
            jobj = parent;
        }
        continue;
descend:
        if (jobj->child != NULL) {
            jobj = jobj->child;
        } else {
            jobj = jobj->next;
        }
    }
}

static inline s32 sAObjFlagAll(HSD_JObj* jobj)
{
    HSD_DObj* dobj;
    HSD_ASSERT(0x269, union_type_dobj(jobj));
    for (dobj = jobj->u.dobj; dobj != NULL; dobj = dobj->next) {
        if (dobj->mobj != NULL && dobj->mobj->aobj != NULL && (*(u32*)dobj->mobj->aobj & 0x04000000)) {
            return 1;
        }
    }
    return 0;
}

static inline s32 sTObjFlagAll(HSD_JObj* jobj)
{
    HSD_DObj* dobj;
    HSD_ASSERT(0x282, union_type_dobj(jobj));
    for (dobj = jobj->u.dobj; dobj != NULL; dobj = dobj->next) {
        if (dobj->mobj != NULL && dobj->mobj->tobj != NULL && dobj->mobj->tobj->aobj != NULL && (*(u32*)dobj->mobj->tobj->aobj & 0x04000000)) {
            return 1;
        }
    }
    return 0;
}

static inline s32 anyObjFlagAll(HSD_JObj* jobj)
{
    if (sAObjFlagAll(jobj)) {
        return 1;
    }
    if (sTObjFlagAll(jobj)) {
        return 1;
    }
    return 0;
}

s32 fn_JObj_IsMatAnimRewinded(HSD_JObj* jobj)
{
    HSD_JObj* root = jobj;
    HSD_JObj* p;

    if (jobj == NULL || (jobj->flags & 0x1000)) {
        return 0;
    }
    if (jobj->child == NULL) {
        return anyObjFlagAll(jobj);
    }
    while (1) {
        if (anyObjFlagAll(jobj)) {
            return 1;
        }
        if ((jobj->child == NULL && jobj->next == NULL) || (jobj->flags & 0x1000)) {
            while (1) {
                p = jobj->parent;
                if (p == root) {
                    return 0;
                }
                if (p->next != NULL) {
                    jobj = p->next;
                    break;
                }
                jobj = p;
            }
        } else if (jobj->child != NULL) {
            jobj = jobj->child;
        } else {
            jobj = jobj->next;
        }
    }
}

void JObj_SetAllAOBJRateByFlags(HSD_JObj* obj, u32 mask, f32 rate)
{
    HSD_ForeachAnim(obj, 6, mask, HSD_AObjSetRate, 1, rate);
}

void JObj_SetAllAOBJLoopByFlags(HSD_JObj* obj, u32 mask)
{
    HSD_ForeachAnim(obj, 6, mask, HSD_AObjSetFlags, 3, 0x20000000);
}

HSD_JObj* JObj_AddDummyChild(HSD_JObj* parent)
{
    HSD_JObj* jobj;
    HSD_JObj* child;

    jobj = HSD_JObjLoadJoint(lbGetDummyJoint());
    HSD_JObjSetFlags(jobj, 0x70000008);
    if (parent == NULL) {
        child = NULL;
    } else {
        child = parent->child;
    }
    jobj->child = child;
    jobj->parent = parent;
    parent->child = jobj;
    if (child != NULL) {
        child->parent = jobj;
    }
    return jobj;
}

inline HSD_JObj* JObj_GetNext(HSD_JObj* jobj)
{
    if (jobj == NULL) {
        return NULL;
    }
    return jobj->next;
}

inline HSD_JObj* JObj_GetChild(HSD_JObj* jobj)
{
    if (jobj == NULL) {
        return NULL;
    }
    return jobj->child;
}

void lbCopyJointSRT(HSD_JObj* jobj, HSD_Joint* src)
{
    if (jobj == NULL || src == NULL) {
        return;
    }
    jobj->rotate.x = src->rotation.x;
    jobj->rotate.y = src->rotation.y;
    jobj->rotate.z = src->rotation.z;
    jobj->scale = src->scale;
    jobj->translate = src->position;
    HSD_JObjClearFlags(jobj, 0x20000);
    HSD_JObjSetFlags(jobj, 0x40);
}

void lbCopyJointSRTAll(HSD_JObj* jobj, HSD_Joint* src)
{
    if (jobj == NULL || src == NULL) {
        return;
    }
    if (JObj_GetChild(jobj) != NULL) {
        lbCopyJointSRTAll(JObj_GetChild(jobj), src->child);
    }
    if (JObj_GetNext(jobj) != NULL) {
        lbCopyJointSRTAll(JObj_GetNext(jobj), src->next);
    }
    lbCopyJointSRT(jobj, src);
}

void lbCopyJObjSRT(HSD_JObj* src, HSD_JObj* dst)
{
    dst->rotate = src->rotate;
    dst->scale = src->scale;
    dst->translate = src->translate;
    if (HSD_JObjGetFlags(src) & 0x20000) {
        HSD_JObjSetFlags(dst, 0x20000);
    } else {
        HSD_JObjClearFlags(dst, 0x20000);
    }
    HSD_JObjSetFlags(dst, 0x40);
}

#define ABS(x) ((x) < 0.0f ? -(x) : (x))

/* Blend two joints' SRT by weights (weight1, weight2); rotation goes through quaternion slerp
 * on the shorter arc (lb_8000C490 in Melee). */
void lbBlendJObjSRT(HSD_JObj* jobj1, HSD_JObj* jobj2, HSD_JObj* dst, f32 weight1, f32 weight2)
{
    f32 dx;
    f32 dy;
    f32 dz;
    f32 dw;
    s32 is_quat_1;
    s32 is_quat_2;
    Vec3 euler1;
    Vec3 euler2;
    Quaternion quat1;
    Quaternion quat2;

    {
        f32 x0 = jobj1->translate.x * weight1;
        f32 x1 = jobj2->translate.x * weight2;
        f32 y0 = jobj1->translate.y * weight1;
        f32 y1 = jobj2->translate.y * weight2;
        f32 z0 = jobj1->translate.z * weight1;
        f32 z1 = jobj2->translate.z * weight2;
        dst->translate.x = x0 + x1;
        dst->translate.y = y0 + y1;
        dst->translate.z = z0 + z1;
    }
    {
        f32 x0 = jobj1->scale.x * weight1;
        f32 x1 = jobj2->scale.x * weight2;
        f32 y0 = jobj1->scale.y * weight1;
        f32 y1 = jobj2->scale.y * weight2;
        f32 z0 = jobj1->scale.z * weight1;
        f32 z1 = jobj2->scale.z * weight2;
        dst->scale.x = x0 + x1;
        dst->scale.y = y0 + y1;
        dst->scale.z = z0 + z1;
    }
    is_quat_1 = HSD_JObjGetFlags(jobj1) & 0x20000;
    is_quat_2 = HSD_JObjGetFlags(jobj2) & 0x20000;
    if (!is_quat_1 && !is_quat_2) {
        dx = jobj1->rotate.x - jobj2->rotate.x;
        dy = jobj1->rotate.y - jobj2->rotate.y;
        dz = jobj1->rotate.z - jobj2->rotate.z;
        if (ABS(dx) <= 0.0001f && ABS(dy) <= 0.0001f &&
            ABS(dz) <= 0.0001f) {
            dst->rotate = jobj1->rotate;
            HSD_JObjClearFlags(dst, 0x20000);
            HSD_JObjSetFlags(dst, 0x40);
            return;
        }
    }
    if (is_quat_1) {
        quat1 = jobj1->rotate;
    } else {
        euler1.x = jobj1->rotate.x;
        euler1.y = jobj1->rotate.y;
        euler1.z = jobj1->rotate.z;
        EulerToQuat(&euler1, &quat1);
    }
    if (is_quat_2) {
        quat2 = jobj2->rotate;
    } else {
        euler2.x = jobj2->rotate.x;
        euler2.y = jobj2->rotate.y;
        euler2.z = jobj2->rotate.z;
        EulerToQuat(&euler2, &quat2);
    }

    {
        /* the order of these declarations sets the registers */
        f32 ax;
        f32 ay;
        f32 bx;
        f32 by;
        f32 bz;
        f32 az;
        f32 bw;
        f32 sz;
        f32 aw;
        f32 sx;
        f32 sy;
        f32 sw;
        ax = quat1.x;
        ay = quat1.y;
        az = quat1.z;
        aw = quat1.w;
        if ((ax - (bx = quat2.x)) * (ax - bx) + (ay - (by = quat2.y)) * (ay - by) + (az - (bz = quat2.z)) * (az - bz) + (aw - (bw = quat2.w)) * (aw - bw) > (sx = ax + bx) * sx + (sy = ay + by) * sy + (sz = az + bz) * sz + (sw = aw + bw) * sw) {
            quat2.x = -quat2.x;
            quat2.y = -quat2.y;
            quat2.z = -quat2.z;
            quat2.w = -quat2.w;
        }
    }
    QuatSlerp(&quat1, &quat2, &dst->rotate, weight2);
    HSD_JObjSetFlags(dst, 0x20000);
    HSD_JObjSetFlags(dst, 0x40);
}

/* adds the idx-th entry of each anim joint list to jobj (a list may be NULL) */
static inline void addAnimsByIndex(HSD_JObj* jobj, s32 idx, struct HSD_AnimJoint** anims, struct HSD_MatAnimJoint** matanims,
                                   struct HSD_ShapeAnimJoint** shapeanims)
{
    struct HSD_AnimJoint* aj;
    struct HSD_MatAnimJoint* maj;
    struct HSD_ShapeAnimJoint* saj;

    if (anims != NULL) {
        aj = anims[idx];
    } else {
        aj = NULL;
    }
    if (matanims != NULL) {
        maj = matanims[idx];
    } else {
        maj = NULL;
    }
    if (shapeanims != NULL) {
        saj = shapeanims[idx];
    } else {
        saj = NULL;
    }
    HSD_JObjAddAnimAll(jobj, aj, maj, saj);
}

void JObj_AddAnimSet(void* jobj, s32 idx, DynamicModelDesc* set)
{
    addAnimsByIndex(jobj, idx, set->anims, set->matanims, set->shapeanims);
}

void JObj_ReqAnimAllMOBJ(HSD_JObj* jobj, f32 frame)
{
    HSD_JObjReqAnimAllByFlags(jobj, 4, frame);
}

void JObj_ReqAnimAllTOBJ(HSD_JObj* jobj, f32 frame)
{
    HSD_JObjReqAnimAllByFlags(jobj, 0x10, frame);
}

HSD_JObj* GObj_GetJObjAtIndex(HSD_GObj* gobj, s32 idx)
{
    HSD_JObj* jobj = gobj->hsd_obj;
    s32 i;

    if (idx != 0) {
        for (i = 0; i < idx; i++) {
            if (HSD_JObjGetChild(jobj)) {
                jobj = HSD_JObjGetChild(jobj);
            } else if (HSD_JObjGetNext(jobj)) {
                jobj = HSD_JObjGetNext(jobj);
            } else {
                while (1) {
                    if (HSD_JObjGetParent(jobj) == NULL) {
                        jobj = NULL;
                        break;
                    }
                    if (HSD_JObjGetNext(HSD_JObjGetParent(jobj))) {
                        jobj = HSD_JObjGetNext(HSD_JObjGetParent(jobj));
                        break;
                    }
                    jobj = HSD_JObjGetParent(jobj);
                }
            }
            if (jobj == NULL) {
                break;
            }
        }
    }
    return jobj;
}

void JObj_AttachPosition(HSD_JObj* jobj, HSD_JObj* target)
{
    HSD_RObj* robj = HSD_RObjAlloc();
    HSD_RObjSetFlags(robj, 0x90000001);
    HSD_RObjSetConstraintObj(robj, target);
    HSD_JObjPrependRObj(jobj, robj);
}

void JObj_AttachPositionRotation(HSD_JObj* jobj, HSD_JObj* target)
{
    HSD_RObj* robj = HSD_RObjAlloc();
    HSD_RObjSetFlags(robj, 0x90000001);
    HSD_RObjSetConstraintObj(robj, target);
    HSD_JObjPrependRObj(jobj, robj);
    robj = HSD_RObjAlloc();
    HSD_RObjSetFlags(robj, 0x90000004);
    HSD_RObjSetConstraintObj(robj, target);
    HSD_JObjPrependRObj(jobj, robj);
}

static inline HSD_RObj* RObjNext(HSD_RObj* robj)
{
    return robj ? robj->next : NULL;
}

void JObj_Detach(HSD_JObj* jobj)
{
    HSD_RObj* robj;
    HSD_RObj* next;

    robj = HSD_JObjGetRObj(jobj);
    while (1) {
        robj = HSD_RObjGetByType(robj, 0x10000000, 0);
        if (robj == NULL) {
            break;
        }
        next = RObjNext(robj);
        HSD_JObjDeleteRObj(jobj, robj);
        HSD_RObjRemove(robj);
        robj = next;
    }
}

struct HSD_Joint* lbGetDummyJoint(void)
{
    return &lbDummyJoint;
}

void JObj_Anim(HSD_JObj* jobj)
{
    if (jobj != NULL) {
        HSD_JObjCheckDepend(jobj);
        HSD_AObjInterpretAnim(jobj->aobj, jobj, HSD_JOBJ_METHOD(jobj)->update);
        HSD_RObjAnimAll(jobj->robj);
    }
}

void JObj_AnimAllSub(HSD_JObj* jobj)
{
    HSD_JObj* child;

    if (jobj != NULL) {
        JObj_Anim(jobj);
        if (!(jobj->flags & JOBJ_INSTANCE)) {
            for (child = jobj->child; child != NULL; child = child->next) {
                JObj_AnimAllSub(child);
            }
        }
    }
}

void JObj_AnimAll(HSD_JObj* jobj)
{
    if (jobj != NULL) {
        HSD_AObjInitEndCallBack();
        JObj_AnimAllSub(jobj);
        HSD_AObjInvokeCallBacks();
    }
}

/* the MObj animation step (the body of lib/mobj.c's, line 190): the material's AObj with its class's update */
void MObj_Anim(HSD_MObj* mobj)
{
    if (mobj != NULL) {
        HSD_AObjInterpretAnim(mobj->aobj, mobj, HSD_MOBJ_METHOD(mobj)->update);
    }
}

#pragma push
#pragma auto_inline off
void DObj_AddTexAnimAll(HSD_DObj* dobj, HSD_MatAnim* anim)
{
    HSD_DObj* dp;
    HSD_MatAnim* ap;

    if (dobj == NULL) {
        return;
    }
    for (dp = dobj, ap = anim; dp != NULL; dp = dp->next, ap = ap != NULL ? ap->next : NULL) {
        if (dp->mobj != NULL && ap != NULL) {
            HSD_TObjAddAnimAll(dp->mobj->tobj, ap->texanim);
        }
    }
}
#pragma pop

#define DADD(J, A, dp) \
    if (((J)->flags & 0x4020) ? 0 : 1) { \
        HSD_MatAnim* ap; \
        ap = (A) != NULL ? (A)->matanim : NULL; \
        dp = (J)->u.dobj; \
        if (dp != NULL) { \
        for (; dp != NULL; dp = dp->next, ap = ap != NULL ? ap->next : NULL) { \
            if (dp->mobj != NULL && ap != NULL) { \
                HSD_TObjAddAnimAll(dp->mobj->tobj, ap->texanim); \
            } \
        } \
        } \
    }

void JObj_AddTexAnimAll(HSD_JObj* jobj, HSD_MatAnimJoint* an)
{
    HSD_JObj* c1;
    HSD_DObj* dp0;
    HSD_MatAnimJoint* a2;
    HSD_JObj* c2;
    HSD_DObj* dp1;
    HSD_MatAnimJoint* a3;
    HSD_JObj* c3;
    HSD_MatAnimJoint* a1;
    HSD_DObj* dp2;
    HSD_MatAnimJoint* a4;
    HSD_JObj* c4;

    if (jobj == NULL) {
        return;
    }
    DADD(jobj, an, dp0)
    if (jobj->flags & 0x1000) return;
    for (c1 = jobj->child, a1 = an != NULL ? an->child : NULL; c1 != NULL; c1 = c1->next, a1 = a1 != NULL ? a1->next : NULL) {
        if (c1 != NULL) {
        DADD(c1, a1, dp1)
        if (!(c1->flags & 0x1000)) {
        for (c2 = c1->child, a2 = a1 != NULL ? a1->child : NULL; c2 != NULL; c2 = c2->next, a2 = a2 != NULL ? a2->next : NULL) {
            if (c2 != NULL) {
            DADD(c2, a2, dp2)
            if (!(c2->flags & 0x1000)) {
            for (c3 = c2->child, a3 = a2 != NULL ? a2->child : NULL; c3 != NULL; c3 = c3->next, a3 = a3 != NULL ? a3->next : NULL) {
                if (c3 != NULL) {
                if ((c3->flags & 0x4020) ? 0 : 1) {
                    DObj_AddTexAnimAll(c3->u.dobj, a3 != NULL ? a3->matanim : NULL);
                }
                if (!(c3->flags & 0x1000)) {
                for (c4 = c3->child, a4 = a3 != NULL ? a3->child : NULL; c4 != NULL; c4 = c4->next, a4 = a4 != NULL ? a4->next : NULL) {
                    JObj_AddTexAnimAll(c4, a4);
                }
                }
                }
            }
            }
            }
        }
        }
        }
    }
}

void DObj_AnimAllTOBJ(HSD_DObj* dobj)
{
    HSD_DObj* dp;

    if (dobj == NULL) {
        return;
    }
    for (dp = dobj; dp != NULL; dp = dp->next) {
        if (dp->mobj != NULL) {
            HSD_TObjAnimAll(dp->mobj->tobj);
        }
    }
}

void JObj_AnimAllTOBJ(HSD_JObj* jobj)
{
    HSD_JObj* child;

    if (jobj) {
        if (union_type_dobj(jobj)) {
            DObj_AnimAllTOBJ(jobj->u.dobj);
        }
        if (!(jobj->flags & JOBJ_INSTANCE)) {
            for (child = jobj->child; child; child = child->next) {
                JObj_AnimAllTOBJ(child);
            }
        }
    }
}

void PObj_CountVertsTris(HSD_PObj* pobj, u8 flag, s32* outVerts, s32* outTris)
{
    s32 verts = 0;
    s32 tris = 0;
    s32 i;
    s32 len;
    u8* dl;
    u32 op;
    s32 attr;
    u32 cnt;
    s32 size;
    s32 n;

    HSD_VtxDescList* vd;
    for (; pobj != NULL; pobj = pobj->next) {
        if (flag != 0 && (pobj->flags & 0x800)) {
            continue;
        }
        size = 0;
        for (vd = pobj->verts; (attr = vd->attr) != 0xFF; vd++) {
            switch (vd->attr_type) {
            case 2:
                size += 1;
                break;
            case 3:
                size += 2;
                break;
            case 1:
                if (attr == 0xB || attr == 0xC) {
                    switch (vd->comp_type) {
                    case 0:
                    case 3:
                        n = 2;
                        break;
                    case 1:
                    case 4:
                        n = 3;
                        break;
                    case 2:
                    case 5:
                        n = 4;
                        break;
                    }
                } else {
                    switch (vd->comp_type) {
                    case 0:
                    case 1:
                        n = 1;
                        break;
                    case 2:
                    case 3:
                        n = 2;
                        break;
                    case 4:
                        n = 4;
                        break;
                    default:
                        goto next;
                    }
                }
                switch (attr) {
                case 0:
                    size += 1;
                    break;
                case 9:
                    if (vd->comp_cnt == 0) {
                        size += n * 2;
                    } else {
                        size += n * 3;
                    }
                    break;
                case 10:
                    if (vd->comp_cnt == 0) {
                        size += n * 3;
                    }
                    break;
                case 11:
                case 12:
                    size += n;
                    break;
                case 13:
                case 14:
                case 15:
                case 16:
                case 17:
                case 18:
                case 19:
                case 20:
                    if (vd->comp_cnt == 0) {
                        size += n;
                    } else {
                        size += n * 2;
                    }
                    break;
                default:
                    goto next;
                }
                break;
            }
        }
        dl = pobj->display;
        len = pobj->n_display << 5;
        if (dl == NULL) {
            continue;
        }
        for (i = 0; i < len;) {
            op = dl[i++] & 0xF8;
            if (op != 0) {
                cnt = ((u16)dl[i] << 8) + dl[i + 1];
                verts += cnt;
                i += cnt * size + 2;
                switch (op) {
                case 0x90:
                    tris += cnt / 3;
                    break;
                case 0x98:
                case 0xA0:
                    tris += cnt - 2;
                    break;
                case 0x80:
                    tris += cnt >> 1;
                    break;
                }
            }
        }
    next:;
    }
    if (outVerts != NULL) {
        *outVerts = verts;
    }
    if (outTris != NULL) {
        *outTris = tris;
    }
}

void DObj_CountVertsTris(HSD_DObj* dobj, u8 flag, s32* outA, s32* outB)
{
    s32 a;
    s32 b;
    s32 totalA = 0;
    s32 totalB = 0;

    for (; dobj != NULL; dobj = dobj->next) {
        if (flag == 0 || !(dobj->flags & 1)) {
            PObj_CountVertsTris(dobj->pobj, flag, &a, &b);
            totalA += a;
            totalB += b;
        }
    }
    if (outA != NULL) {
        *outA = totalA;
    }
    if (outB) {
        *outB = totalB;
    }
}

void JObj_CountVertsTris(HSD_JObj* jobj, u8 flag, s32* outA, s32* outB)
{
    s32 a = 0;
    s32 b = 0;
    HSD_JObj* child;

    if (jobj) {
        if (jobj->flags & JOBJ_INSTANCE) {
            JObj_CountVertsTris(jobj->child, flag, &a, &b);
        } else {
            if ((!flag || !(jobj->flags & JOBJ_HIDDEN)) && union_type_dobj(jobj)) {
                DObj_CountVertsTris(jobj->u.dobj, flag, &a, &b);
            }
            for (child = jobj->child; child; child = child->next) {
                s32 ca;
                s32 cb;
                JObj_CountVertsTris(child, flag, &ca, &cb);
                a += ca;
                b += cb;
            }
        }
    }
    if (outA) {
        *outA = a;
    }
    if (outB) {
        *outB = b;
    }
}

void JObj_SetInstance(HSD_JObj* jobj, HSD_JObj* child)
{
    HSD_JObjSetFlags(jobj, 0x1000);
    jobj->child = child;
    HSD_JObjRef(jobj->child);
}

void JObj_ClearInstance(HSD_JObj* jobj)
{
    HSD_JObjClearFlags(jobj, 0x1000);
    HSD_JObjUnref(jobj->child);
    jobj->child = NULL;
}

/* The first register index >= start (below 7) that none of the material's TEV stages (their colour output register,
 * through var_tevRegSlots), constant expressions or the caller's extra constants use (lbcolanim's free TEV
 * register search, through MObj_FindFreeTevReg). */
s32 lbFindFreeTevReg(s32 start, HSD_TevDesc* tev, HSD_TExp* cnst, HSD_TExp* extra)
{
    s32 used[8];
    s32 i;
    u8 reg;

    used[0] = 0;
    used[1] = 0;
    used[2] = 0;
    used[3] = 0;
    used[4] = 0;
    used[5] = 0;
    used[6] = 0;
    used[7] = 0;
    for (; cnst != NULL; cnst = cnst->cnst.next) {
        reg = cnst->cnst.reg;
        if (reg < 8) {
            used[reg] = 1;
        }
    }
    for (; tev != NULL; tev = tev->next) {
        used[var_tevRegSlots[tev->u.tevconf.clr_out_reg]] = 1;
    }
    for (; extra != NULL; extra = extra->cnst.next) {
        reg = extra->cnst.reg;
        if (reg < 8) {
            used[reg] = 1;
        }
    }
    for (i = start; i < 7; i++) {
        if (used[i] == 0) {
            return i;
        }
    }
    return -1;
}

s32 MObj_FindFreeTevReg(s32 start, HSD_MObj* mobj, HSD_TExp* extra)
{
    return lbFindFreeTevReg(start, &mobj->tevdesc->desc, mobj->texp, extra);
}

s32 lbGetTevRegColorArg(s32 i)
{
    return var_tevRegColorArgs[i];
}

s32 lbGetTevRegKColorSel(s32 i)
{
    return var_tevRegKColorSels[i];
}

s32 lbGetTevRegAlphaArg(s32 i)
{
    return var_tevRegAlphaArgs[i];
}

s32 lbGetTevRegKAlphaSel(s32 i)
{
    return var_tevRegKAlphaSels[i];
}

void lbFormatBuildDate(const char* date, const char* time, char* buf)
{
    s32 year;
    s32 day;
    s32 hour;
    s32 min;
    s32 sec;
    char* months[12] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
    char** p;
    s32 month;

    sscanf(date, "%s %d %d", buf, &day, &year);
    year %= 100;
    for (month = 1, p = months; month <= 12; month++, p++) {
        if (strcmp(*p, buf) == 0) {
            break;
        }
    }
    sscanf(time, "%d:%d:%d", &hour, &min, &sec);
    sprintf(buf, "%02d%02d%02d%02d%02d", year, month, day, hour, min);
}
