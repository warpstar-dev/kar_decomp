#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/mobj.h"
#include "sysdolphin/baselib/shapeanim.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "dolphin/mtx.h"
#include "dolphin/os/OSError.h"
#include "msl/math.h"
#include "msl/string.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/robj.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/class.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/spline.h"
#include "sysdolphin/baselib/id.h"
#include "sysdolphin/baselib/displayfunc.h"
#include "sysdolphin/baselib/dobj.h"
#include "sysdolphin/baselib/mtx.h"
#include "msl/math_ppc.h"

static void (*JObjJSoundPtclCallback)(int, int, int, HSD_JObj*); /* JObjLoad's particle joints; Melee has no such slot */
static HSD_JObj* current_jobj;
static void (*ptcltgt_callback)(HSD_JObj*, s32);
static void (*jsound_callback)(s32);
static void (*dptcl_callback)(int, int, int, HSD_JObj*);
static HSD_SList* ufc_callbacks;
static HSD_ClassInfo* default_class;

HSD_JObjInfo hsdJObj = { JObjInfoInit };

#undef HSD_JObjSetMtxDirty
static inline void HSD_JObjSetMtxDirty(HSD_JObj* jobj)
{
    if (!jobj || HSD_JObjMtxIsDirty(jobj)) {
        return;
    }
    HSD_JObjSetMtxDirtySub(jobj);
}

void HSD_JObjCheckDepend(HSD_JObj* jobj)
{
    if (jobj == NULL || HSD_JObjMtxIsDirty(jobj)) {
        return;
    }
    if (jobj->flags & JOBJ_USER_DEF_MTX) {
        if (!(jobj->flags & JOBJ_MTX_INDEP_PARENT) && jobj->parent != NULL && HSD_JObjMtxIsDirty(jobj->parent)) {
            jobj->flags |= JOBJ_MTX_DIRTY;
        }
    } else if ((jobj->parent != NULL && (jobj->parent->flags & JOBJ_MTX_DIRTY)) ||
               (jobj->flags & JOBJ_EFFECTOR) == JOBJ_JOINT1 ||
               (jobj->flags & JOBJ_EFFECTOR) == JOBJ_JOINT2 ||
               (jobj->flags & JOBJ_EFFECTOR) == JOBJ_EFFECTOR ||
               jobj->robj != NULL)
    {
        jobj->flags |= JOBJ_MTX_DIRTY;
    }
}

/* Reconstructed, not linked, and not in Melee's jobj.c: only a function at this place is indicated. The out-of-line
 * HSD_JObjMtxIsDirty follows HSD_JObjCheckDepend in the DOL, so something here called it past the inline depth, as a walk
 * over the tree does. Body and name are taken from the other ..All functions. */
void HSD_JObjCheckDependAll(HSD_JObj* jobj)
{
    if (jobj != NULL) {
        HSD_JObjCheckDepend(jobj);
        if (!(jobj->flags & JOBJ_INSTANCE)) {
            HSD_JObj* child = jobj->child;
            while (child != NULL) {
                HSD_JObjCheckDependAll(child);
                child = child->next;
            }
        }
    }
}

void JObjResetRST(HSD_JObj* jobj, HSD_Joint* joint)
{
    if (jobj == NULL || joint == NULL) {
        return;
    }
    jobj->rotate.x = joint->rotation.x;
    jobj->rotate.y = joint->rotation.y;
    jobj->rotate.z = joint->rotation.z;
    jobj->scale = joint->scale;
    jobj->translate = joint->position;
    if (!(jobj->flags & JOBJ_MTX_INDEP_SRT)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}

void HSD_JObjResetRST(HSD_JObj* jobj, HSD_Joint* joint)
{
    if (jobj == NULL || joint == NULL) {
        return;
    }
    JObjResetRST(jobj, joint);
    if (!(jobj->flags & JOBJ_INSTANCE)) {
        HSD_JObj* child_jobj = jobj->child;
        HSD_Joint* child_joint = joint->child;
        while (child_jobj != NULL) {
            HSD_JObjResetRST(child_jobj, child_joint);
            child_jobj = child_jobj->next;
            child_joint = child_joint != NULL ? child_joint->next : NULL;
        }
    }
}

void HSD_JObjWalkTree0(HSD_JObj* jobj, HSD_JObjWalkTreeCallback cb, f32** cb_args)
{
    u32 type;

    if (jobj == NULL) {
        return;
    }
    HSD_ASSERT(0xAD, jobj->parent);
    type = jobj->parent->child == jobj ? 1 : 2;
    if (cb != NULL) {
        cb(jobj, cb_args, type);
    }
    if (!(jobj->flags & JOBJ_INSTANCE)) {
        HSD_JObj* child = jobj->child;
        while (child != NULL) {
            HSD_JObjWalkTree0(child, cb, cb_args);
            child = child->next;
        }
    }
}

void HSD_JObjWalkTree(HSD_JObj* jobj, HSD_JObjWalkTreeCallback cb,
                         f32** cb_args)
{
    if (jobj == NULL) {
        return;
    }
    if (cb != NULL) {
        cb(jobj, cb_args, 0);
    }
    if (!(jobj->flags & JOBJ_INSTANCE)) {
        HSD_JObj* child = jobj->child;
        while (child != NULL) {
            HSD_JObjWalkTree0(child, cb, cb_args);
            child = child->next;
        }
    }
}

static inline BOOL has_scl(HSD_JObj* jobj)
{
    BOOL result = FALSE;
    if (jobj != NULL && jobj->scl != NULL) {
        result = TRUE;
    }
    return result;
}

void HSD_JObjMakeMatrix(HSD_JObj* jobj)
{
    Vec3* scl;

    HSD_JObjSetupMatrix(jobj->parent);
    if (jobj->flags & 8) {
        if (jobj->parent != NULL && jobj->parent->scl != NULL) {
            if (jobj->scl == NULL) {
                jobj->scl = HSD_VecAlloc();
            }
            *jobj->scl = *jobj->parent->scl;
        } else {
            if (jobj->scl != NULL) {
                HSD_VecFree(jobj->scl);
                jobj->scl = NULL;
            }
        }
    } else {
        if (jobj->scl == NULL) {
            jobj->scl = HSD_VecAlloc();
        }
        if (jobj->parent != NULL && jobj->parent->scl != NULL) {
            jobj->scl->x = jobj->scale.x * jobj->parent->scl->x;
            jobj->scl->y = jobj->scale.y * jobj->parent->scl->y;
            jobj->scl->z = jobj->scale.z * jobj->parent->scl->z;
        } else {
            *jobj->scl = jobj->scale;
        }
    }
    if (jobj->flags & 0x20000) {
        if (has_scl(jobj->parent)) {
            scl = jobj->parent->scl;
        } else {
            scl = NULL;
        }
        HSD_MtxSRTQuat(jobj->mtx, &jobj->scale, &jobj->rotate,
                          &jobj->translate, scl);
    } else {
        if (has_scl(jobj->parent)) {
            scl = jobj->parent->scl;
        } else {
            scl = NULL;
        }
        HSD_MtxSRT(jobj->mtx, &jobj->scale, &jobj->rotate,
                      &jobj->translate, scl);
    }
    if (jobj->parent != NULL) {
        PSMTXConcat(jobj->parent->mtx, jobj->mtx, jobj->mtx);
    }
    if (jobj->aobj != NULL && jobj->aobj->hsd_obj != NULL) {
        Vec3 vec;
        HSD_JObj* aobj_jobj = (HSD_JObj*) jobj->aobj->hsd_obj;
        HSD_JObjSetupMatrix((HSD_JObj*) jobj->aobj->hsd_obj);
        PSMTXMultVec(aobj_jobj->mtx, &jobj->translate, &vec);
        jobj->mtx[0][3] = vec.x;
        jobj->mtx[1][3] = vec.y;
        jobj->mtx[2][3] = vec.z;
    }
}

void HSD_JObjRemoveAnimByFlags(HSD_JObj* jobj, u32 flags)
{
    if (jobj != NULL) {
        if (flags & 1) {
            HSD_AObjRemove(jobj->aobj);
            jobj->aobj = NULL;
        }
        if (union_type_dobj(jobj)) {
            HSD_DObjRemoveAnimAllByFlags(jobj->u.dobj, flags);
        }
        HSD_RObjRemoveAnimAllByFlags(jobj->robj, flags);
    }
}

void HSD_JObjRemoveAnimAllByFlags(HSD_JObj* jobj, u32 flags)
{
    if (jobj) {
        HSD_JObjRemoveAnimByFlags(jobj, flags);
        if (!(jobj->flags & JOBJ_INSTANCE)) {
            HSD_JObj* child;

            for (child = jobj->child; child; child = child->next) {
                HSD_JObjRemoveAnimAllByFlags(child, flags);
            }
        }
    }
}

void HSD_JObjRemoveAnim(HSD_JObj* jobj)
{
    HSD_JObjRemoveAnimByFlags(jobj, 0x7FF);
}

void HSD_JObjRemoveAnimAll(HSD_JObj* jobj)
{
    HSD_JObjRemoveAnimAllByFlags(jobj, 0x7FF);
}

void HSD_JObjReqAnimByFlags(HSD_JObj* jobj, u32 flags, f32 frame)
{
    if (jobj != NULL) {
        if (flags & 1) {
            HSD_AObjReqAnim(jobj->aobj, frame);
        }
        if (union_type_dobj(jobj)) {
            HSD_DObjReqAnimAllByFlags(jobj->u.dobj, frame, flags);
        }
        HSD_RObjReqAnimAllByFlags(jobj->robj, frame, flags);
    }
}

void HSD_JObjReqAnimAllByFlags(HSD_JObj* jobj, u32 flags, f32 frame)
{
    if (jobj) {
        HSD_JObjReqAnimByFlags(jobj, flags, frame);
        if (!(jobj->flags & JOBJ_INSTANCE)) {
            HSD_JObj* child;

            for (child = jobj->child; child; child = child->next) {
                HSD_JObjReqAnimAllByFlags(child, flags, frame);
            }
        }
    }
}

void HSD_JObjReqAnimAll(HSD_JObj* jobj, f32 frame)
{
    HSD_JObjReqAnimAllByFlags(jobj, 0x7FF, frame);
}

void HSD_JObjReqAnim(HSD_JObj* jobj, f32 frame)
{
    HSD_JObjReqAnimByFlags(jobj, 0x7FF, frame);
}

void JObjSortAnim(HSD_AObj* aobj)
{
    HSD_FObj* fobj;
    HSD_FObj** fobj_ptr;

    if (aobj == NULL || aobj->fobj == NULL) {
        return;
    }
    for (fobj_ptr = &aobj->fobj; *fobj_ptr != NULL; fobj_ptr = &fobj->next) {
        fobj = *fobj_ptr;
        if (fobj->obj_type == 0xC) {
            *fobj_ptr = fobj->next;
            fobj->next = aobj->fobj;
            aobj->fobj = fobj;
            break;
        }
    }
}

void HSD_JObjAddAnim(HSD_JObj* jobj, HSD_AnimJoint* an_joint,
                           HSD_MatAnimJoint* mat_joint, HSD_ShapeAnimJoint* sh_joint)
{
    if (jobj != NULL) {
        if (an_joint != NULL) {
            if (jobj->aobj != NULL) {
                HSD_AObjRemove(jobj->aobj);
            }
            jobj->aobj = HSD_AObjLoadDesc(an_joint->aobjdesc);
            JObjSortAnim(jobj->aobj);
            HSD_RObjAddAnimAll(jobj->robj, an_joint->robj_anim);
            if (an_joint->flags & 1) {
                HSD_JObjSetFlags(jobj, JOBJ_CLASSICAL_SCALE);
            } else {
                HSD_JObjClearFlags(jobj, JOBJ_CLASSICAL_SCALE);
            }
        }
        if (union_type_dobj(jobj)) {
            HSD_DObjAddAnimAll(
                jobj->u.dobj, mat_joint != NULL ? mat_joint->matanim : NULL,
                sh_joint != NULL ? sh_joint->shapeanimdobj : NULL);
        }
    }
}

void HSD_JObjAddAnimAll(HSD_JObj* jobj, HSD_AnimJoint* ajoint,
                        HSD_MatAnimJoint* mjoint, HSD_ShapeAnimJoint* sjoint)
{
    HSD_JObj* jp;
    HSD_AnimJoint* aj;
    HSD_MatAnimJoint* mj;
    HSD_ShapeAnimJoint* sj;

    if (jobj != NULL) {
        HSD_JObjAddAnim(jobj, ajoint, mjoint, sjoint);
        if (!(jobj->flags & JOBJ_INSTANCE)) {
            jp = jobj->child;
            aj = ajoint != NULL ? ajoint->child : NULL;
            mj = mjoint != NULL ? mjoint->child : NULL;
            sj = sjoint != NULL ? sjoint->child : NULL;
            while (jp != NULL) {
                HSD_JObjAddAnimAll(jp, aj, mj, sj);
                jp = jp->next;
                aj = aj != NULL ? aj->next : NULL;
                mj = mj != NULL ? mj->next : NULL;
                sj = sj != NULL ? sj->next : NULL;
            }
        }
    }
}

typedef void (*ufc_callback)(HSD_JObj*, u32, f32);

void JObjUpdateFunc(void* obj, u32 type, HSD_ObjData* val)
{
    HSD_JObj* jobj = obj;
    ufc_callback cb;
    Vec3 p;
    HSD_JObj* jp;
    HSD_RObj* robj;
    Mtx mtx;

    if (jobj != NULL) {
        switch (type) {
        case 4:
            if (val->fv < 0.0) {
                val->fv = 0.0f;
            }
            if (1.0 < val->fv) {
                val->fv = 1.0f;
            }
            HSD_ASSERT(0x24e, jobj->aobj);
            jp = (HSD_JObj*) jobj->aobj->hsd_obj;
            HSD_ASSERT(0x250, jp);
            HSD_ASSERT(0x251, jp->u.spline);
            splArcLengthPoint(&p, jp->u.spline, val->fv);
            HSD_JObjSetTranslateX(jobj, p.x);
            HSD_JObjSetTranslateY(jobj, p.y);
            HSD_JObjSetTranslateZ(jobj, p.z);
            break;
        case 1:
            if (jobj->flags & JOBJ_JOINT1) {
                robj = HSD_RObjGetByType(jobj->robj, 0x40000000, 0);
                if (robj != NULL) {
                    robj->u.ik_hint.rotate_x = val->fv;
                }
            }
            HSD_JObjSetRotationX(jobj, val->fv);
            break;
        case 2:
            HSD_JObjSetRotationY(jobj, val->fv);
            break;
        case 3:
            HSD_JObjSetRotationZ(jobj, val->fv);
            break;
        case 5:
            HSD_JObjSetTranslateX(jobj, val->fv);
            break;
        case 6:
            HSD_JObjSetTranslateY(jobj, val->fv);
            break;
        case 7:
            HSD_JObjSetTranslateZ(jobj, val->fv);
            break;
        case 8:
            HSD_JObjSetScaleX(jobj, val->fv);
            break;
        case 9:
            HSD_JObjSetScaleY(jobj, val->fv);
            break;
        case 10:
            HSD_JObjSetScaleZ(jobj, val->fv);
            break;
        case 12:
            if (val->fv > 0.5) {
                HSD_JObjClearFlagsAll(jobj, JOBJ_HIDDEN);
            } else {
                HSD_JObjSetFlagsAll(jobj, JOBJ_HIDDEN);
            }
            break;
        case 11:
            if (val->fv > 0.5) {
                HSD_JObjClearFlags(jobj, JOBJ_HIDDEN);
            } else {
                HSD_JObjSetFlags(jobj, JOBJ_HIDDEN);
            }
            break;
        case 20:
        case 21:
        case 22:
        case 23:
        case 24:
        case 25:
        case 26:
        case 27:
        case 28:
        case 29: {
            HSD_SList* callback_node = ufc_callbacks;
            while (callback_node != NULL) {
                cb = callback_node->data;
                cb(jobj, type, val->iv);
                callback_node = callback_node->next;
            }
            break;
        }
        case 30:
        case 31:
        case 32:
        case 33:
        case 34:
        case 35:
        case 36:
        case 37:
        case 38:
        case 39: {
            HSD_SList* callback_node = ufc_callbacks;
            while (callback_node != NULL) {
                cb = callback_node->data;
                cb(jobj, type, val->fv);
                callback_node = callback_node->next;
            }
            break;
        }
        case 0x28: {
            s32 iv = val->iv;
            s32 lo = iv & 0x3F;
            s32 hi = iv >> 6 & 0xFFFFFF;
            if (dptcl_callback != NULL) {
                dptcl_callback(0, lo, hi, jobj);
            }
        } break;
        case 0x29:
            if (jsound_callback != NULL) {
                jsound_callback(val->iv);
            }
            break;
        case 0x2A:
            if (ptcltgt_callback != NULL) {
                ptcltgt_callback(jobj, val->iv);
            }
            break;
        case 0x32:
            jobj->mtx[0][0] = val->p.x;
            jobj->mtx[1][0] = val->p.y;
            jobj->mtx[2][0] = val->p.z;
            break;
        case 0x33:
            jobj->mtx[0][1] = val->p.x;
            jobj->mtx[1][1] = val->p.y;
            jobj->mtx[2][1] = val->p.z;
            break;
        case 0x34:
            jobj->mtx[0][2] = val->p.x;
            jobj->mtx[1][2] = val->p.y;
            jobj->mtx[2][2] = val->p.z;
            break;
        case 0x35:
            jobj->mtx[0][3] = val->p.x;
            jobj->mtx[1][3] = val->p.y;
            jobj->mtx[2][3] = val->p.z;
            break;
        case 0x36:
        case 0x37:
        case 0x38:
        case 0x39:
            if (jobj->parent != NULL) {
                HSD_MtxInverseConcat(jobj->parent->mtx, jobj->mtx, mtx);
            } else {
                PSMTXCopy(jobj->mtx, mtx);
            }
            if (type == 0x36U || type == 0x38U) {
                HSD_MtxGetTranslate(mtx, &jobj->translate);
            }
            if (type == 0x36 || type == 0x37) {
                HSD_MtxGetRotation(mtx, &jobj->rotate);
            }
            if (type == 0x36U || type == 0x39U) {
                HSD_MtxGetScale(mtx, &jobj->scale);
            }
            break;
        }
    }
}

void HSD_JObjAnim(HSD_JObj* jobj)
{
    if (jobj != NULL) {
        HSD_JObjCheckDepend(jobj);
        HSD_AObjInterpretAnim(jobj->aobj, jobj, HSD_JOBJ_METHOD(jobj)->update);
        HSD_RObjAnimAll(jobj->robj);
        if (union_type_dobj(jobj)) {
            HSD_DObjAnimAll(jobj->u.dobj);
        }
    }
}

void JObjAnimAll(HSD_JObj* jobj)
{
    HSD_JObj* child;
    if (jobj != NULL) {
        HSD_JObjAnim(jobj);
        if (!(jobj->flags & JOBJ_INSTANCE)) {
            child = jobj->child;
            while (child != NULL) {
                JObjAnimAll(child);
                child = child->next;
            }
        }
    }
}

void HSD_JObjAnimAll(HSD_JObj* jobj)
{
    if (jobj != NULL) {
        HSD_AObjInitEndCallBack();
        JObjAnimAll(jobj);
        HSD_AObjInvokeCallBacks();
    }
}

static void setupInstanceMtx(MtxPtr vmtx, HSD_JObj* jobj, MtxPtr mtx)
{
    HSD_CObj* cobj;

    HSD_JObjSetupMatrix(jobj);
    HSD_JObjSetupMatrix(jobj->child);
    PSMTXInverse(jobj->child->mtx, mtx);
    PSMTXConcat(jobj->mtx, mtx, mtx);
    if (vmtx) {
        PSMTXConcat(vmtx, mtx, mtx);
    } else {
        cobj = HSD_CObjGetCurrent();
        if (cobj != NULL) {
            PSMTXConcat(HSD_CObjGetViewingMtxPtrDirect(cobj), mtx, mtx);
        }
    }
}

void HSD_JObjDispAll(HSD_JObj* jobj, MtxPtr vmtx, u32 flags, u32 rendermode)
{
    if (jobj != NULL) {
        if (jobj->flags & JOBJ_INSTANCE) {
            if (!(jobj->flags & JOBJ_HIDDEN)) {
                Mtx mtx;
                setupInstanceMtx(vmtx, jobj, mtx);
                HSD_JObjDispAll(jobj->child, mtx, flags, rendermode);
            }
        } else {
            if (jobj->flags & (flags << 0x12)) {
                HSD_JObjDisp(jobj, vmtx, flags, rendermode);
            }
            if (jobj->flags & (flags << 0x1C)) {
                jobj = jobj->child;
                while (jobj != NULL) {
                    HSD_JObjDispAll(jobj, vmtx, flags, rendermode);
                    jobj = jobj->next;
                }
            }
        }
    }
}

void HSD_JObjSetDefaultClass(HSD_ClassInfo* info)
{
    if (info != NULL) {
        HSD_ASSERT(0x3b2, hsdIsDescendantOf(info, &hsdJObj));
    }
    default_class = info;
}

/* the asserts of a function that is not linked: only their text is left */
static char jobj_root_assert[] = "jobj_root";
static char jobj_root_null_assert[] = "jobj_root == NULL";

void HSD_JObjSetJSoundCallback(void* cb)
{
    JObjJSoundPtclCallback = cb;
}

static inline HSD_JObj* JObjLoadJointSub(HSD_Joint* joint, HSD_JObj* parent)
{
    HSD_JObj* jobj;
    HSD_ClassInfo* info;
    if (joint == NULL) {
        return NULL;
    }
    if (joint->class_name == NULL ||
        !(info = hsdSearchClassInfo(joint->class_name)))
    {
        jobj = HSD_JObjAlloc();
    } else {
        jobj = hsdNew(info);
        HSD_ASSERT(0x3d5, jobj);
    }
    HSD_JOBJ_METHOD(jobj)->load(jobj, joint, parent);
    return jobj;
}

s32 JObjLoad(HSD_JObj* jobj, HSD_Joint* joint)
{
    HSD_JObj* child;
    HSD_Joint* cj;

    jobj->child = NULL;
    jobj->next = NULL;
    jobj->parent = NULL;
    jobj->flags |= joint->flags;
    if (union_type_spline(jobj)) {
        jobj->u.spline = joint->u.spline;
    } else if (union_type_ptcl(jobj)) {
        if (JObjJSoundPtclCallback != NULL) {
            HSD_SList* slist = joint->u.ptcl;
            while (slist != NULL) {
                u32 v = (u32) slist->data;
                JObjJSoundPtclCallback(0, v & 0x3F, v >> 6 & 0xFFFFFF, jobj);
                slist = slist->next;
            }
        }
    } else {
        jobj->u.dobj = HSD_DObjLoadDesc(joint->u.dobjdesc);
    }
    jobj->robj = HSD_RObjLoadDesc(joint->robjdesc);
    jobj->rotate.x = joint->rotation.x;
    jobj->rotate.y = joint->rotation.y;
    jobj->rotate.z = joint->rotation.z;
    jobj->scale = joint->scale;
    jobj->translate = joint->position;
    PSMTXIdentity(jobj->mtx);
    jobj->scl = NULL;
    if (joint->mtx != NULL) {
        jobj->envelopemtx = HSD_MtxAlloc();
        memcpy(jobj->envelopemtx, joint->mtx, sizeof(Mtx));
    }
    HSD_IDInsertToTable(NULL, (u32) joint, jobj);
    jobj->id = (u32) joint;
    if (!(joint->flags & JOBJ_INSTANCE)) {
        for (cj = joint->child; cj != NULL; cj = cj->next) {
            child = JObjLoadJointSub(cj, jobj);
            if (child == NULL) {
                return -1;
            }
            HSD_JObjAddChild(jobj, child);
        }
    }
    return 0;
}

HSD_JObj* HSD_JObjLoadJoint(HSD_Joint* joint)
{
    HSD_JObj* jobj = JObjLoadJointSub(joint, NULL);
    HSD_JObjResolveRefsAll(jobj, joint);
    return jobj;
}

void HSD_JObjResolveRefs(HSD_JObj* jobj, HSD_Joint* joint)
{
    if (jobj == NULL || joint == NULL) {
        return;
    }

    HSD_RObjResolveRefsAll(jobj->robj, joint->robjdesc);
    if (jobj->flags & JOBJ_INSTANCE) {
        HSD_JObjUnref(jobj->child);
        jobj->child = HSD_IDGetData((u32) joint->child, NULL);
        HSD_ASSERT(0x478, jobj->child);
        HSD_JObjRef(jobj->child);
    }
    if (union_type_dobj(jobj)) {
        HSD_DObjResolveRefsAll(jobj->u.dobj, joint->u.dobjdesc);
    }
}

void HSD_JObjResolveRefsAll(HSD_JObj* jobj, HSD_Joint* joint)
{
    while (jobj != NULL && joint != NULL) {
        HSD_JObjResolveRefs(jobj, joint);
        if (!(jobj->flags & JOBJ_INSTANCE)) {
            HSD_JObjResolveRefsAll(jobj->child, joint->child);
        }
        jobj = jobj->next;
        joint = joint->next;
    }
}

void HSD_JObjUnref(HSD_JObj* jobj)
{
    if (jobj != NULL && ref_DEC(jobj)) {
        if (iref_CNT(jobj) - 1 < 0) {
            hsdDelete(jobj);
        } else {
            iref_INC(jobj);
            HSD_JOBJ_METHOD(jobj)->release_child(jobj);
            if (iref_DEC(jobj)) {
                hsdDelete(jobj);
            }
        }
    }
}

void HSD_JObjUnrefThis(HSD_JObj* jobj)
{
    if (jobj != NULL && iref_DEC(jobj) && ref_CNT(jobj) < 0) {
        hsdDelete(jobj);
    }
}

HSD_JObj* HSD_JObjRemove(HSD_JObj* jobj)
{
    HSD_JObj* child;
    HSD_JObj* next;
    HSD_JObj* prev;

    if (jobj == NULL) {
        return NULL;
    }
    child = jobj->child;
    if (child != NULL) {
        HSD_ASSERT(0x4e4, child->next == NULL);
    }

    next = child != NULL ? child : jobj->next;

    prev = HSD_JObjGetPrev(jobj);
    if (prev != NULL) {
        prev->next = next;
    } else if (jobj->parent != NULL) {
        jobj->parent->child = next;
    }
    if (next != NULL && next == child) {
        next->next = jobj->next;
        next->parent = jobj->parent;
    }
    jobj->parent = NULL;
    jobj->child = NULL;
    jobj->next = NULL;
    HSD_JObjUnref(jobj);
    return child;
}

void HSD_JObjRemoveAll(HSD_JObj* jobj)
{
    HSD_JObj* prev;
    HSD_JObj* next;

    if (jobj == NULL) {
        return;
    }
    if (jobj->parent != NULL) {
        prev = HSD_JObjGetPrev(jobj);
        if (prev != NULL) {
            prev->next = NULL;
        } else {
            jobj->parent->child = NULL;
        }
    }
    while (jobj != NULL) {
        next = jobj->next;
        jobj->parent = NULL;
        jobj->next = NULL;
        HSD_JObjUnref(jobj);
        jobj = next;
    }
}

#define JOBJ_ROOT_MASK 0x70000000

static inline void UpdateParentTrspBits(HSD_JObj* jobj, HSD_JObj* child)
{
    u32 flags = (child->flags | (child->flags << 10)) & JOBJ_ROOT_MASK;
    while (jobj != NULL) {
        if (!(flags & ~jobj->flags)) {
            break;
        }
        jobj->flags |= flags;
        jobj = jobj->parent;
    }
}

void HSD_JObjAddChild(HSD_JObj* jobj, HSD_JObj* child)
{
    HSD_JObj* last;

    if (jobj == NULL || child == NULL) {
        return;
    }
    if (child->parent != NULL) {
        OSReport("child should be a orphan.\n");
        __assert("jobj.c", 0x56a, "child->parent == NULL");
    }
    if (child->next != NULL) {
        OSReport("child should not have siblings");
        __assert("jobj.c", 0x56b, "child->next == NULL");
    }
    if (jobj->child == NULL) {
        jobj->child = child;
    } else {
        HSD_ASSERT(0x571, !(jobj->flags & JOBJ_INSTANCE));
        last = jobj->child;
        while (last->next != NULL) {
            HSD_ASSERT(0x574, last != child);
            last = last->next;
        }
        last->next = child;
    }
    child->parent = jobj;
    UpdateParentTrspBits(jobj, child);
}

static inline void RecalcParentTrspBits(HSD_JObj* jobj)
{
    while (jobj != NULL) {
        HSD_JObj* child = jobj->child;
        u32 flags = ~JOBJ_ROOT_MASK;
        while (child != NULL) {
            flags |= (child->flags | child->flags << 10) & JOBJ_ROOT_MASK;
            child = child->next;
        }
        if (!(jobj->flags & ~flags)) {
            break;
        }
        jobj->flags &= flags;
        jobj = jobj->next;
    }
}

HSD_JObj* HSD_JObjReparent(HSD_JObj* jobj, HSD_JObj* parent)
{
    HSD_JObj* next;

    if (jobj == NULL) {
        return NULL;
    }
    next = jobj->next;
    if (jobj->parent != NULL) {
        if (jobj->parent->child == jobj) {
            jobj->parent->child = next;
        } else {
            HSD_JObj* prev = HSD_JObjGetPrev(jobj);
            HSD_ASSERT(0x593, prev);
            prev->next = next;
        }
        RecalcParentTrspBits(jobj->parent);
        jobj->parent = NULL;
    }
    jobj->next = NULL;
    HSD_JObjAddChild(parent, jobj);
    return next;
}

HSD_JObj* HSD_JObjGetPrev(HSD_JObj* jobj)
{
    HSD_JObj* cur;

    if (jobj == NULL || jobj->parent == NULL) {
        return NULL;
    }
    if (jobj == jobj->parent->child) {
        return NULL;
    }
    cur = jobj->parent->child;
    while (cur != NULL) {
        if (cur->next == jobj) {
            return cur;
        }
        cur = cur->next;
    }
    HSD_PANIC(0x610, "can not find specified jobj. maybe jobj tree is broken.\n");
    return NULL;
}

HSD_DObj* HSD_JObjGetDObj(HSD_JObj* jobj)
{
    if (jobj == NULL || !union_type_dobj(jobj)) {
        return NULL;
    }
    return jobj->u.dobj;
}

static inline HSD_RObj* robj_set_next(HSD_RObj* robj, HSD_RObj* next)
{
    if (robj == NULL) {
        return next;
    }
    robj->next = next;
    return robj;
}

void HSD_JObjPrependRObj(HSD_JObj* jobj, HSD_RObj* robj)
{
    if (jobj == NULL || robj == NULL) {
        return;
    }
    jobj->robj = robj_set_next(robj, jobj->robj);
}

void HSD_JObjDeleteRObj(HSD_JObj* jobj, HSD_RObj* robj)
{
    if (jobj == NULL || robj == NULL) {
        return;
    }
    if (robj != NULL) {
        HSD_RObj** cur_ptr = &jobj->robj;
        HSD_RObj* cur;
        while (*cur_ptr != NULL) {
            cur = *cur_ptr;
            if (cur == robj) {
                *cur_ptr = cur->next;
                robj->next = NULL;
                return;
            }
            cur_ptr = &cur->next;
        }
    }
}

u32 HSD_JObjGetFlags(HSD_JObj* jobj)
{
    if (jobj != NULL) {
        return jobj->flags;
    }
    return 0;
}

void HSD_JObjSetFlags(HSD_JObj* jobj, u32 flags)
{
    if (jobj != NULL) {
        if ((jobj->flags ^ flags) & JOBJ_CLASSICAL_SCALE) {
            HSD_JObjSetMtxDirty(jobj);
        }
        jobj->flags |= flags;
    }
}

void HSD_JObjSetFlagsAll(HSD_JObj* jobj, u32 flags)
{
    if (jobj != NULL) {
        HSD_JObjSetFlags(jobj, flags);
        if (!(jobj->flags & JOBJ_INSTANCE)) {
            HSD_JObj* i;
            for (i = jobj->child; i != NULL; i = i->next) {
                HSD_JObjSetFlagsAll(i, flags);
            }
        }
    }
}

void HSD_JObjClearFlags(HSD_JObj* jobj, u32 flags)
{
    if (jobj != NULL) {
        if ((jobj->flags ^ flags) & JOBJ_CLASSICAL_SCALE) {
            HSD_JObjSetMtxDirty(jobj);
        }
        jobj->flags &= ~flags;
    }
}

void HSD_JObjClearFlagsAll(HSD_JObj* jobj, u32 flags)
{
    if (jobj != NULL) {
        HSD_JObjClearFlags(jobj, flags);
        if (!(jobj->flags & JOBJ_INSTANCE)) {
            HSD_JObj* i;
            for (i = jobj->child; i != NULL; i = i->next) {
                HSD_JObjClearFlagsAll(i, flags);
            }
        }
    }
}

void HSD_JObjModifyFlags(HSD_JObj* jobj, u32 flags, u32 mask)
{
    if (jobj != NULL) {
        flags &= mask;
        if ((jobj->flags ^ flags) & JOBJ_CLASSICAL_SCALE) {
            HSD_JObjSetMtxDirty(jobj);
        }
        jobj->flags = flags | (jobj->flags & ~mask);
    }
}

void HSD_JObjModifyFlagsAll(HSD_JObj* jobj, u32 flags, u32 mask)
{
    if (jobj != NULL) {
        HSD_JObjModifyFlags(jobj, flags, mask);
        if (!(jobj->flags & JOBJ_INSTANCE)) {
            HSD_JObj* i;
            for (i = jobj->child; i != NULL; i = i->next) {
                HSD_JObjModifyFlagsAll(i, flags, mask);
            }
        }
    }
}

HSD_JObj* HSD_JObjAlloc(void)
{
    HSD_JObj* jobj = hsdNew(default_class != NULL ? default_class : HSD_CLASS_INFO(&hsdJObj));
    HSD_ASSERT(0x7f7, jobj);
    return jobj;
}

void HSD_JObjSetCurrent(HSD_JObj* jobj)
{
    HSD_JObjRef(jobj);
    HSD_JObjUnref(current_jobj);
    current_jobj = jobj;
}

HSD_JObj* HSD_JObjGetCurrent(void)
{
    return current_jobj;
}

static inline HSD_JObj* jobj_get_effector(HSD_JObj* jobj)
{
    while (jobj != NULL) {
        if ((jobj->flags & JOBJ_EFFECTOR) == JOBJ_EFFECTOR) {
            return jobj;
        }
        jobj = jobj->next;
    }
    return NULL;
}

static inline HSD_JObj* jobj_get_joint2(HSD_JObj* jobj)
{
    while (jobj != NULL) {
        if ((jobj->flags & JOBJ_EFFECTOR) == JOBJ_JOINT2) {
            return jobj;
        }
        jobj = jobj->next;
    }
    return NULL;
}

static inline f32 acosf_(f32 x)
{
    return acos(x);
}

HSD_JObj* jobj_get_effector_checked(HSD_JObj* eff)
{
    eff = jobj_get_effector(eff);
    HSD_ASSERT(0x845, eff);
    if (HSD_RObjGetByType(eff->robj, REFTYPE_JOBJ, 1) != NULL) {
        return eff;
    } else {
        return NULL;
    }
}

void resolveIKJoint1(HSD_JObj* jobj)
{
    HSD_JObj* eff;
    HSD_JObj* joint2;
    Vec3* jobj_scl;
    f32 rot_x;
    f32 bone1_len;
    f32 bone2_len;
    Vec3 scl = { 1.0f, 1.0f, 1.0f };
    Vec3 root_pos;
    s32 flip;
    HSD_RObj* robj;
    Vec3 up_n;
    Vec3 eff_pos;
    Vec3 fwd;
    Vec3 fwd_n;
    Vec3 dir;
    Vec3 target;
    Vec3 up;
    Mtx rotmtx;
    f32 dist2;
    f32 bone1_sq, bone2_sq;
    f32 diff, chord2;
    f32 y2;
    f32 y_len, y_scale;
    f32 x_scale;

    flip = 0;
    bone2_len = 0.0f;
    joint2 = jobj_get_joint2(jobj->child);
    {
        Vec3 zero = { 0.0f, 0.0f, 0.0f };
        root_pos = zero;
    }
    jobj_scl = jobj->scl;
    if (jobj_scl != NULL) {
        scl = *jobj_scl;
    }
    robj = HSD_RObjGetByType(jobj->robj, REFTYPE_IKHINT, 0);
    HSD_ASSERT(0x874, robj);
    rot_x = robj->u.ik_hint.rotate_x;
    bone1_len = robj->u.ik_hint.bone_length * scl.x;
    if (joint2 != NULL) {
        robj = HSD_RObjGetByType(joint2->robj, REFTYPE_IKHINT, 0);
        HSD_ASSERT(0x87F, robj);
        bone2_len = robj->u.ik_hint.bone_length * joint2->scale.x * scl.x;
        flip = (robj->flags & 4) ? 1 : 0;
        eff = jobj_get_effector_checked(joint2->child);
    } else {
        eff = jobj_get_effector_checked(jobj->child);
    }
    if (eff != NULL) {
        if (HSD_RObjGetByType(jobj->robj, REFTYPE_JOBJ, 3) == NULL && jobj != NULL) {
            if (jobj->robj != NULL) {
                HSD_RObjUpdateAll(jobj->robj, jobj, HSD_JOBJ_METHOD(jobj)->update);
                if (HSD_JObjMtxIsDirty(jobj)) {
                    HSD_JOBJ_METHOD(jobj)->make_mtx(jobj);
                    jobj->flags &= ~JOBJ_MTX_DIRTY;
                }
            }
        }
        if (jobj->parent != NULL) {
            HSD_MtxGetTranslate(jobj->parent->mtx, &root_pos);
        }
        HSD_RObjGetGlobalPosition(eff->robj, 1, &eff->translate);
        PSVECSubtract(&eff->translate, &root_pos, &eff_pos);
        dist2 = PSVECDotProduct(&eff_pos, &eff_pos);

        if (dist2 > 1e-08f) {
            dir = eff_pos;
            if (HSD_RObjGetGlobalPosition(jobj->robj, 3, &target)) {
                PSVECSubtract(&target, &root_pos, &target);
                if (0.0f != rot_x) {
                    PSMTXRotAxisRad(rotmtx, &dir, rot_x);
                    PSMTXMultVec(rotmtx, &target, &target);
                }
                PSVECCrossProduct(&dir, &target, &up);
                PSVECCrossProduct(&up, &dir, &target);
            } else {
                up.x = jobj->mtx[0][2];
                up.y = jobj->mtx[1][2];
                up.z = jobj->mtx[2][2];
                PSVECCrossProduct(&up, &dir, &target);
                PSVECCrossProduct(&dir, &target, &up);
            }
            x_scale = sqrtf(1.0f / (1e-10f + PSVECDotProduct(&up, &up)));
            PSVECScale(&up, &fwd, x_scale);
            x_scale = sqrtf(1.0f / (1e-10f + PSVECDotProduct(&target, &target)));
            PSVECScale(&target, &fwd_n, x_scale);
            bone1_sq = bone1_len * bone1_len;
            bone2_sq = bone2_len * bone2_len;
            diff = bone1_sq - bone2_sq;
            chord2 = 0.25f * (__fmsubs(2.0f, bone1_sq + bone2_sq, dist2) - ((diff * diff) / dist2));
            if (chord2 < 0.0f) {
                chord2 = 0.0f;
            }
            y2 = (bone1_sq - chord2) / dist2;
            x_scale = sqrtf(1.0f / (1e-10f + y2));
            y_len = y2 * x_scale;
            x_scale = sqrtf(1.0f / (1e-10f + chord2));
            bone2_len = chord2 * x_scale;
        } else {
            y_len = 0.0f;
            bone2_len = bone1_len;
        }
        if (flip != 0) {
            bone2_len = -bone2_len;
        }
        if ((bone2_sq - chord2) < dist2) {
            PSVECScale(&eff_pos, &up_n, y_len);
        } else {
            PSVECScale(&eff_pos, &up_n, -y_len);
        }
        PSVECScale(&fwd_n, &target, bone2_len);
        PSVECAdd(&up_n, &target, &up_n);
        x_scale = sqrtf(1.0f / (1e-10f + PSVECDotProduct(&up_n, &up_n)));
        PSVECScale(&up_n, &up_n, x_scale);
        jobj->mtx[0][0] = up_n.x * scl.x;
        jobj->mtx[1][0] = up_n.y * scl.x;
        jobj->mtx[2][0] = up_n.z * scl.x;
        PSVECCrossProduct(&fwd, &up_n, &target);
        jobj->mtx[0][1] = target.x * scl.y;
        jobj->mtx[1][1] = target.y * scl.y;
        jobj->mtx[2][1] = target.z * scl.y;
        jobj->mtx[0][2] = fwd.x * scl.z;
        jobj->mtx[1][2] = fwd.y * scl.z;
        jobj->mtx[2][2] = fwd.z * scl.z;
        jobj->mtx[0][3] = root_pos.x;
        jobj->mtx[1][3] = root_pos.y;
        jobj->mtx[2][3] = root_pos.z;
    }
}

static inline f32 myacos(f32 x)
{
    if (x >= 1.0f) {
        return 0.0f;
    } else if (x <= -1.0f) {
        return 3.1415927f;
    } else {
        return acosf_(x);
    }
}

void resolveIKJoint2(HSD_JObj* jobj)
{
    Mtx rotmtx;
    Vec3 scale;
    Vec3 pos;
    Vec3 parent_pos;
    Vec3 x_axis;
    Vec3 y_axis;
    Vec3 z_axis;
    Vec3 parent_x;
    Vec3 parent_z;

    HSD_JObj* effector;
    f32 cos_angle;
    f32 angle;
    f32 x_scale;
    s32 limited;
    s32 var_r30;
    HSD_RObj* min_limit;
    HSD_RObj* max_limit;
    HSD_RObj* robj;

    x_scale = 1.0f;
    {
        Vec3 one = { 1.0f, 1.0f, 1.0f };
        scale = one;
    }
    effector = jobj_get_effector_checked(jobj->child);
    if (effector == NULL || jobj->parent == NULL) {
        return;
    }
    if (jobj->scl != NULL) {
        scale = *jobj->scl;
    }
    {
        MtxPtr mtx = jobj->parent->mtx;
        parent_pos.x = mtx[0][3];
        parent_pos.y = mtx[1][3];
        parent_pos.z = mtx[2][3];
    }
    {
        MtxPtr mtx = jobj->parent->mtx;
        x_axis.x = mtx[0][0];
        x_axis.y = mtx[1][0];
        x_axis.z = mtx[2][0];
    }
    PSVECScale(&x_axis, &x_axis, sqrtf(1.0f / (1e-10f + PSVECDotProduct(&x_axis, &x_axis))));
    if (jobj->parent->scl != NULL) {
        x_scale = jobj->parent->scl->x;
    }
    robj = (HSD_RObj*) HSD_RObjGetByType(jobj->parent->robj, 0x40000000, 0);
    HSD_ASSERT(0x91d, robj);
    PSVECScale(&x_axis, &x_axis, robj->u.ik_hint.bone_length * x_scale);
    PSVECAdd(&parent_pos, &x_axis, &pos);
    PSVECSubtract(&effector->translate, &pos, &x_axis);
    PSVECScale(&x_axis, &x_axis, sqrtf(1.0f / (1e-10f + PSVECDotProduct(&x_axis, &x_axis))));
    min_limit = (HSD_RObj*) HSD_RObjGetByType(jobj->robj, 0x20000000, 5);
    max_limit = (HSD_RObj*) HSD_RObjGetByType(jobj->robj, 0x20000000, 6);
    if ((min_limit != NULL) || (max_limit != NULL)) {
        limited = 0;
        robj = (HSD_RObj*) HSD_RObjGetByType(jobj->robj, 0x40000000, 0);
        HSD_ASSERT(0x93f, robj);
        var_r30 = robj->flags & 4 ? 1 : 0;
        {
            MtxPtr mtx = jobj->parent->mtx;
            parent_x.x = mtx[0][0];
            parent_x.y = mtx[1][0];
            parent_x.z = mtx[2][0];
        }
        PSVECNormalize(&parent_x, &parent_x);
        cos_angle = PSVECDotProduct(&parent_x, &x_axis);
        angle = myacos(cos_angle);
        if (var_r30 == 0) {
            angle = -angle;
        }
        if (min_limit != NULL && angle < min_limit->u.limit) {
            angle = min_limit->u.limit;
            limited = 1;
        } else if (max_limit != NULL) {
            if (max_limit->u.limit < angle) {
                angle = max_limit->u.limit;
                limited = 1;
            }
        }
        if (limited != 0) {
            {
                MtxPtr mtx = jobj->parent->mtx;
                parent_z.x = mtx[0][2];
                parent_z.y = mtx[1][2];
                parent_z.z = mtx[2][2];
            }
            PSMTXRotAxisRad(rotmtx, &parent_z, angle);
            PSMTXMultVec(rotmtx, &parent_x, &x_axis);
        }
    }
    {
        MtxPtr mtx = jobj->parent->mtx;
        z_axis.x = mtx[0][2];
        z_axis.y = mtx[1][2];
        z_axis.z = mtx[2][2];
    }
    PSVECCrossProduct(&z_axis, &x_axis, &y_axis);
    PSVECScale(&y_axis, &y_axis, sqrtf(1.0f / (1e-10f + PSVECDotProduct(&y_axis, &y_axis))));
    PSVECCrossProduct(&x_axis, &y_axis, &z_axis);
    jobj->mtx[0][0] = x_axis.x * scale.x;
    jobj->mtx[1][0] = x_axis.y * scale.x;
    jobj->mtx[2][0] = x_axis.z * scale.x;
    jobj->mtx[0][1] = y_axis.x * scale.y;
    jobj->mtx[1][1] = y_axis.y * scale.y;
    jobj->mtx[2][1] = y_axis.z * scale.y;
    jobj->mtx[0][2] = z_axis.x * scale.z;
    jobj->mtx[1][2] = z_axis.y * scale.z;
    jobj->mtx[2][2] = z_axis.z * scale.z;
    jobj->mtx[0][3] = pos.x;
    jobj->mtx[1][3] = pos.y;
    jobj->mtx[2][3] = pos.z;
}

/* the text of a JObj dump function that is not linked */
static char dump_jobj[] = "jobj[%d,%d]";
static char dump_skeleton_root[] = "SKELETON_ROOT ";
static char dump_skeleton[] = "SKELETON ";
static char dump_envelope_model[] = "ENVELOPE_MODEL ";
static char dump_effector[] = "EFFECTOR ";
static char dump_rot_l[] = "  rot(L): ";
static char dump_sca_l[] = "  sca(L): ";
static char dump_tra_l[] = "  tra(L): ";
static char dump_rot_g[] = "  rot(G): ";
static char dump_sca_g[] = "  sca(G): ";
static char dump_tra_g[] = "  tra(G): ";

void HSD_JObjSetupMatrixSub(HSD_JObj* jobj)
{
    Vec3 pos;
    Vec3 parent_pos;
    Vec3 x_axis;
    HSD_JObj* parent;
    HSD_RObj* robj;
    f32 x_scale;

    HSD_JOBJ_METHOD(jobj)->make_mtx(jobj);
    jobj->flags &= ~JOBJ_MTX_DIRTY;
    if (!(jobj->flags & JOBJ_USER_DEF_MTX)) {
        switch (jobj->flags & JOBJ_EFFECTOR) {
        case JOBJ_JOINT1:
            resolveIKJoint1(jobj);
            break;
        case JOBJ_JOINT2:
            resolveIKJoint2(jobj);
            break;
        case JOBJ_EFFECTOR:
            parent = jobj->parent;
            x_scale = 1.0f;
            if (parent != NULL) {
                robj = HSD_RObjGetByType(parent->robj, 0x40000000, 0);
                if (robj != NULL) {
                    parent_pos.x = parent->mtx[0][3];
                    parent_pos.y = parent->mtx[1][3];
                    parent_pos.z = parent->mtx[2][3];
                    x_axis.x = parent->mtx[0][0];
                    x_axis.y = parent->mtx[1][0];
                    x_axis.z = parent->mtx[2][0];
                    PSVECScale(&x_axis, &x_axis,
                        sqrtf(1.0f / (1e-10f + PSVECDotProduct(&x_axis, &x_axis))));
                    if (parent->scl != NULL) {
                        x_scale = parent->scl->x;
                    }
                    PSVECScale(&x_axis, &x_axis, robj->u.ik_hint.bone_length * x_scale);
                    PSVECAdd(&parent_pos, &x_axis, &pos);
                    jobj->mtx[0][3] = pos.x;
                    jobj->mtx[1][3] = pos.y;
                    jobj->mtx[2][3] = pos.z;
                }
            }
            break;
        default:
            if (jobj->robj != NULL && jobj != NULL && jobj->robj != NULL) {
                HSD_RObjUpdateAll(jobj->robj, jobj, HSD_JOBJ_METHOD(jobj)->update);
                if (HSD_JObjMtxIsDirty(jobj)) {
                    HSD_JOBJ_METHOD(jobj)->make_mtx(jobj);
                    jobj->flags &= ~JOBJ_MTX_DIRTY;
                }
            }
            break;
        }
        jobj->flags &= ~JOBJ_MTX_DIRTY;
    }
}

void HSD_JObjSetMtxDirtySub(HSD_JObj* jobj)
{
    jobj->flags |= JOBJ_MTX_DIRTY;
    if (!(jobj->flags & JOBJ_INSTANCE)) {
        HSD_JObj* child = jobj->child;
        while (child != NULL) {
            if (!(child->flags & JOBJ_MTX_INDEP_PARENT)) {
                if (!HSD_JObjMtxIsDirty(child)) {
                    HSD_JObjSetMtxDirtySub(child);
                }
            }
            child = child->next;
        }
    }
}

void HSD_JObjSetDPtclCallback(void* cb)
{
    dptcl_callback = cb;
}

void HSD_JObjSetPtclTargetCallback(void (*cb)(HSD_JObj*, s32))
{
    ptcltgt_callback = cb;
}

int JObjInit(void* o)
{
    int status = HSD_OBJECT_PARENT_INFO(&hsdJObj)->init(o);
    if (status >= 0) {
        HSD_JObj* jobj = (HSD_JObj*) o;
        status = 0;
        jobj->flags = JOBJ_MTX_DIRTY;
        jobj->scale.x = 1.0f;
        jobj->scale.y = 1.0f;
        jobj->scale.z = 1.0f;
    }
    return status;
}

void JObjReleaseChild(HSD_JObj* jobj)
{
    HSD_JObj* child;

    if ((child = jobj->child) != NULL) {
        if (jobj->flags & JOBJ_INSTANCE) {
            HSD_JObjUnref(child);
        } else {
            child->parent = NULL;
            HSD_JObjRemoveAll(jobj->child);
        }
        jobj->child = NULL;
    }
    if (jobj->parent != NULL) {
        HSD_JObjReparent(jobj, NULL);
    }
    if (union_type_dobj(jobj)) {
        if (jobj->u.dobj != NULL) {
            HSD_DObjRemoveAll(jobj->u.dobj);
            jobj->u.dobj = NULL;
        }
    }
    if (jobj->robj != NULL) {
        HSD_RObjRemoveAll(jobj->robj);
        jobj->robj = NULL;
    }
    if (jobj->aobj != NULL) {
        HSD_AObjRemove(jobj->aobj);
        jobj->aobj = NULL;
    }
}

void JObjRelease(void* o)
{
    HSD_JObj* jobj = (HSD_JObj*) o;
    HSD_JOBJ_METHOD(jobj)->release_child(jobj);

    if (HSD_IDGetDataFromTable(NULL, jobj->id, NULL) == jobj) {
        u32 id = jobj->id;
        HSD_IDRemoveByIDFromTable(NULL, id);
    }
    if (jobj->scl != NULL) {
        HSD_VecFree(jobj->scl);
    }
    if (jobj->envelopemtx != NULL) {
        HSD_MtxFree(jobj->envelopemtx);
    }
    HSD_OBJECT_PARENT_INFO(&hsdJObj)->release(o);
}

void JObjAmnesia(HSD_ClassInfo* info)
{
    if (info == HSD_CLASS_INFO(default_class)) {
        default_class = NULL;
    }
    if (info == HSD_CLASS_INFO(&hsdJObj)) {
        ufc_callbacks = NULL;
        current_jobj = NULL;
    }
    HSD_OBJECT_PARENT_INFO(&hsdJObj)->amnesia(info);
}

void JObjInfoInit(void)
{
    hsdInitClassInfo(&hsdJObj.parent.parent, &hsdObj.parent, "sysdolphin_base_library", "hsd_jobj", 0x54, 0x88);
    hsdJObj.parent.parent.init = (void*) JObjInit;
    hsdJObj.parent.parent.release = (void*) JObjRelease;
    hsdJObj.parent.parent.amnesia = (void*) JObjAmnesia;
    hsdJObj.make_mtx = (void*) HSD_JObjMakeMatrix;
    hsdJObj.make_pmtx = (void*) HSD_JObjMakePositionMtx;
    hsdJObj.disp = (void*) HSD_JObjDispSub;
    hsdJObj.load = (void*) JObjLoad;
    hsdJObj.release_child = (void*) JObjReleaseChild;
    hsdJObj.update = (void*) JObjUpdateFunc;
}
