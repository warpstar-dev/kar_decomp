/* HSD robj.c (KAR revision): alloc/anim/constraint resolvers, HSD_RObjUpdateAll, the expression evaluator and the
 * rvalue functions. Ported from the Melee decomp. the .data assert / report strings are literals. The last literal ends
 * at .data +0x166, the split at the 4-aligned +0x168. */
#include <sysdolphin/baselib/robj.h>

#include <sysdolphin/baselib/aobj.h>

#include <sysdolphin/baselib/debug.h>

#include <sysdolphin/baselib/jobj.h>

#include <sysdolphin/baselib/object.h>

#include "dolphin/mtx.h"

#include "sysdolphin/baselib/jobj.h"

#include "sysdolphin/baselib/memory.h"

#include "msl/string.h"

#include "dolphin/os/OSError.h"

#include "sysdolphin/baselib/id.h"

#include "sysdolphin/baselib/bytecode.h"

#include "sysdolphin/baselib/mtx.h"

#include "sysdolphin/baselib/util.h"
#include "msl/math_ppc.h"
#include "msl/math_ppc.h"

HSD_ObjAllocData hsdRObj_alloc_data;
HSD_ObjAllocData hsdRvalueObj_alloc_data;

void HSD_RObjInitAllocData(void)
{
    HSD_ObjAllocInit(&hsdRObj_alloc_data, sizeof(HSD_RObj), 4);
    HSD_ObjAllocInit(&hsdRvalueObj_alloc_data, sizeof(HSD_Rvalue), 4);
}

HSD_ObjAllocData* HSD_RObjGetAllocData(void)
{
    return &hsdRObj_alloc_data;
}

HSD_ObjAllocData* HSD_RvalueObjGetAllocData(void)
{
    return &hsdRvalueObj_alloc_data;
}

void HSD_RObjSetFlags(HSD_RObj* robj, u32 flags)
{
    if (robj != NULL) {
        robj->flags |= flags;
    }
}

HSD_RObj* HSD_RObjGetByType(HSD_RObj* robj, u32 type, u32 subtype)
{
    bool has_type;
    HSD_RObj* curr;

    if (robj == NULL) {
        return NULL;
    }

    for (curr = robj; curr != NULL; curr = curr->next) {
        if (curr->flags & 0x80000000) {
            has_type = true;
        } else {
            has_type = false;
        }

        if (has_type) {
            if ((curr->flags & ROBJ_TYPE_MASK) == type &&
                (!subtype || subtype == (curr->flags & 0xFFFFFFF)))
            {
                return curr;
            }
        }
    }

    return NULL;
}

static void RObjUpdateFunc(void* obj, int type, HSD_ObjData* val)
{
    HSD_RObj* robj;

    if (obj == NULL) {
        return;
    }

    if (type != 1) {
        return;
    }

    robj = (HSD_RObj*) obj;
    if (val->fv >= 0.5) {
        robj->flags = robj->flags | 0x80000000;
        return;
    }
    robj->flags = robj->flags & 0x7fffffff;
}

static inline void HSD_RObjAnim(HSD_RObj* robj)
{
    if (robj == NULL) {
        return;
    }

    HSD_AObjInterpretAnim(robj->aobj, robj, RObjUpdateFunc);
}

void HSD_RObjAnimAll(HSD_RObj* robj)
{
    HSD_RObj* curr;

    if (robj == NULL) {
        return;
    }

    for (curr = robj; curr != NULL; curr = curr->next) {
        HSD_RObjAnim(curr);
    }
}

static inline void HSD_RObjRemoveAnimByFlags(HSD_RObj* robj, u32 flags)
{
    if (robj == NULL) {
        return;
    }

    if (robj->aobj != NULL && (flags & 0x80) != 0) {
        HSD_AObjRemove(robj->aobj);
        robj->aobj = NULL;
    }
}

void HSD_RObjRemoveAnimAllByFlags(HSD_RObj* robj, u32 flags)
{
    if (robj == NULL) {
        return;
    }

    for (; robj != NULL; robj = robj->next) {
        HSD_RObjRemoveAnimByFlags(robj, flags);
    }
}

static inline void HSD_RObjReqAnimByFlags(HSD_RObj* robj, f32 startframe, u32 flags)
{
    if (robj == NULL) {
        return;
    }

    if (robj->aobj != NULL && (flags & 0x80) != 0) {
        HSD_AObjReqAnim(robj->aobj, startframe);
    }
}

void HSD_RObjReqAnimAllByFlags(HSD_RObj* robj, f32 startframe, u32 flags)
{
    if (robj == NULL) {
        return;
    }

    for (; robj != NULL; robj = robj->next) {
        HSD_RObjReqAnimByFlags(robj, startframe, flags);
    }
}

void HSD_RObjReqAnimAll(HSD_RObj* robj, f32 startframe)
{
    HSD_RObjReqAnimAllByFlags(robj, startframe, 0x7FF);
}

static inline void HSD_RObjAddAnim(HSD_RObj* robj, HSD_RObjAnimJoint* anim)
{
    if (robj == NULL || anim == NULL) {
        return;
    }

    if (robj->aobj != NULL) {
        HSD_AObjRemove(robj->aobj);
    }
    robj->aobj = HSD_AObjLoadDesc(anim->aobjdesc);
}

void HSD_RObjAddAnimAll(HSD_RObj* robj, HSD_RObjAnimJoint* anim)
{
    HSD_RObj* i;
    HSD_RObjAnimJoint* j;

    if (robj == NULL || anim == NULL) {
        return;
    }

    for (i = robj, j = anim; i != NULL && j != NULL; i = i->next, j = j->next)
    {
        HSD_RObjAddAnim(i, j);
    }
}

static inline u32 HSD_RObjGetConstraintType(HSD_RObj* robj)
{
    bool n = !robj;
    return n ? 0 : robj->flags & 0x0FFFFFFF;
}

int HSD_RObjGetGlobalPosition(HSD_RObj* robj, int type, Vec3* p)
{
    Vec3 v = { 0.0f, 0.0f, 0.0f };
    HSD_RObj* rp;
    int n = 0;

    if (robj == NULL) {
        return 0;
    }
    for (rp = robj; rp != NULL; rp = rp->next) {
        if (((rp->flags & ROBJ_TYPE_MASK) == REFTYPE_JOBJ ? 1 : 0) != 0) {
            if (((rp->flags & 0x80000000) ? 1 : 0) != 0 &&
                (unsigned) type == HSD_RObjGetConstraintType(rp))
            {
                (rp->u.jobj) ? ((void) 0)
                             : __assert("robj.c", 0x1F2, "rp->u.jobj");
                HSD_JObjSetupMatrix(rp->u.jobj);
                n += 1;
                v.x += rp->u.jobj->mtx[0][3];
                v.y += rp->u.jobj->mtx[1][3];
                v.z += rp->u.jobj->mtx[2][3];
            }
        }
    }
    if (n != 0) {
        f32 f = 1.0f / (f32) n;
        p->x = f * v.x;
        p->y = f * v.y;
        p->z = f * v.z;
    }
    return n;
}

/* A plain static as in Melee: auto-inlined into resolveCnsDirUp, and compiled ahead of it, so its 1e-10f / 0.0f / 3.0
 * pool before resolveCnsDirUp's (double) 1e-10f as in the DOL (0.5, 1.0f, magic, 1e-10f, 0.0f, 3.0, 1e-10). The
 * linker strips the out-of-line copy. */
static void set_dirup_matrix(Vec3* dir_ptr, Vec3* uv_ptr, Vec3* scale_ptr,
                             void* obj, HSD_ObjUpdateFunc update_func)
{
    Vec3 z_vec;
    Vec3 v;
    f32 kz;
    f32 kdir;

    PSVECCrossProduct(dir_ptr, uv_ptr, &z_vec);
    kdir = sqrtf(1.0f /
                 (1e-10f + PSVECDotProduct(dir_ptr, dir_ptr)));
    PSVECScale(dir_ptr, dir_ptr, kdir);
    kz = sqrtf(1.0f / (1e-10f + PSVECDotProduct(&z_vec, &z_vec)));
    PSVECScale(&z_vec, &z_vec, kz);
    PSVECCrossProduct(&z_vec, dir_ptr, uv_ptr);
    v.x = dir_ptr->x * scale_ptr->x;
    v.y = dir_ptr->y * scale_ptr->x;
    v.z = dir_ptr->z * scale_ptr->x;
    update_func(obj, 50, (HSD_ObjData*) &v);
    v.x = uv_ptr->x * scale_ptr->y;
    v.y = uv_ptr->y * scale_ptr->y;
    v.z = uv_ptr->z * scale_ptr->y;
    update_func(obj, 51, (HSD_ObjData*) &v);
    v.x = z_vec.x * scale_ptr->z;
    v.y = z_vec.y * scale_ptr->z;
    v.z = z_vec.z * scale_ptr->z;
    update_func(obj, 52, (HSD_ObjData*) &v);
    update_func(obj, 55, NULL);
}

static void resolveCnsDirUp(HSD_RObj* robj, void* obj, HSD_ObjUpdateFunc update_func)
{
    Vec3 this_scale = { 1.0f, 1.0f, 1.0f };
    Vec3 up = { 0.0f, 1.0f, 0.0f };
    Vec3 this_pos;
    Vec3 dir;
    f32 k;

    if (HSD_RObjGetGlobalPosition(robj, 2, &this_pos) != 0) {
        dir.x = ((HSD_JObj*) obj)->mtx[0][3];
        dir.y = ((HSD_JObj*) obj)->mtx[1][3];
        dir.z = ((HSD_JObj*) obj)->mtx[2][3];
        PSVECSubtract(&this_pos, &dir, &this_pos);
        if (HSD_RObjGetGlobalPosition(robj, 3, &up) != 0) {
            PSVECSubtract(&up, &dir, &up);
        } else {
            k = 1.0f - PSVECDotProduct(&this_pos, &up);
            if (__fabs(k) < 1e-10f) {
                up.x = 0.0f;
                up.y = 0.0f;
                up.z = 1.0f;
            }
        }

        if (((HSD_JObj*) obj)->scl != NULL) {
            this_scale = *((HSD_JObj*) obj)->scl;
        }
        set_dirup_matrix(&this_pos, &up, &this_scale, obj, update_func);
    }
}

int RObjOrientationUpdateKinds[3] = { 0x32, 0x33, 0x34 };

static inline void HSD_MtxColVec(MtxPtr mtx, int col, Vec3* vec)
{
    vec->x = mtx[0][col];
    vec->y = mtx[1][col];
    vec->z = mtx[2][col];
}

/* Inlined into HSD_RObjUpdateAll; the out-of-line copy is dead-stripped but keeps "obj" and the update-type table in this
 * file. */

static void resolveLimits(HSD_RObj* robj, void* obj, HSD_ObjUpdateFunc update_func)
{
    HSD_JObj* jobj = (HSD_JObj*) obj;
    HSD_RObj* rp;
    BOOL update_mtx = FALSE;

    if (jobj == NULL) {
        __assert("robj.c", 0x29E, "jobj");
    }

    rp = robj;
    while (rp != NULL) {
        if ((rp->flags & ROBJ_TYPE_MASK) == REFTYPE_LIMIT) {
            break;
        }
        rp = rp->next;
    }

    if (rp != NULL) {
        for (rp = robj; rp != NULL; rp = rp->next) {
            if (((rp->flags & ROBJ_TYPE_MASK) == REFTYPE_LIMIT ? 1 : 0) != 0) {
                switch (rp->flags & 0xFFFFFFF) {
                default:
                    continue;
                case 1:
                    if (jobj->rotate.x < rp->u.limit) {
                        jobj->rotate.x = rp->u.limit;
                    }
                    break;
                case 2:
                    if (jobj->rotate.x > rp->u.limit) {
                        jobj->rotate.x = rp->u.limit;
                    }
                    break;
                case 3:
                    if (jobj->rotate.y < rp->u.limit) {
                        jobj->rotate.y = rp->u.limit;
                    }
                    break;
                case 4:
                    if (jobj->rotate.y > rp->u.limit) {
                        jobj->rotate.y = rp->u.limit;
                    }
                    break;
                case 5:
                    if (jobj->rotate.z < rp->u.limit) {
                        jobj->rotate.z = rp->u.limit;
                    }
                    break;
                case 6:
                    if (jobj->rotate.z > rp->u.limit) {
                        jobj->rotate.z = rp->u.limit;
                    }
                    break;
                case 7:
                    if (jobj->translate.x < rp->u.limit) {
                        jobj->translate.x = rp->u.limit;
                    }
                    break;
                case 8:
                    if (jobj->translate.x > rp->u.limit) {
                        jobj->translate.x = rp->u.limit;
                    }
                    break;
                case 9:
                    if (jobj->translate.y < rp->u.limit) {
                        jobj->translate.y = rp->u.limit;
                    }
                    break;
                case 10:
                    if (jobj->translate.y > rp->u.limit) {
                        jobj->translate.y = rp->u.limit;
                    }
                    break;
                case 11:
                    if (jobj->translate.y < rp->u.limit) {
                        jobj->translate.y = rp->u.limit;
                    }
                    break;
                case 12:
                    if (jobj->translate.y > rp->u.limit) {
                        jobj->translate.y = rp->u.limit;
                    }
                    break;
                }
                update_mtx = TRUE;
            }
        }
        if (update_mtx) {
            HSD_JObjMakeMatrix(jobj);
        }
    }
}

/* resolveLimits' switch jump table (.data 0x80504078) is the compiler's own. */

static inline f32 HSD_MtxColMag2(MtxPtr mtx, int col)
{
    return sqrtf((mtx[0][col] * mtx[0][col]) + (mtx[1][col] * mtx[1][col]) +
                  (mtx[2][col] * mtx[2][col]));
}

static inline void orient_loop(Vec3* pv, Mtx mtx0, void* obj, HSD_ObjUpdateFunc update_func, int i)
{
    f32 sval;
    HSD_JObj* jobj = obj;

    for (; i < 3; i++) {
        HSD_MtxColVec(mtx0, i, pv);
        sval = PSVECMag(pv);
        if (sval > 1e-10f) {
            sval = 1.0f / sval;
        }
        sval *= HSD_MtxColMag2(jobj->mtx, i);
        pv->x *= sval;
        pv->y *= sval;
        pv->z *= sval;
        update_func(obj, RObjOrientationUpdateKinds[i], (HSD_ObjData*) pv);
    }
}

void HSD_RObjUpdateAll(HSD_RObj* robj, void* obj, HSD_ObjUpdateFunc update_func)
{
    HSD_RObj* rp;
    Vec3 vec;

    if (robj != NULL) {
        if (HSD_RObjGetGlobalPosition(robj, 1, &vec) != 0) {
            update_func(obj, 0x35, (HSD_ObjData*) &vec);
            update_func(obj, 0x38, NULL);
        }
        resolveCnsDirUp(robj, obj, update_func);
        {
            Mtx mtx0;
            f32 sval;
            Vec3 v;
            HSD_JObj* jobj;
            HSD_RObj* ro;
            int i;

            obj ? ((void) 0) : __assert("robj.c", 0x276, "obj");

            ro = HSD_RObjGetByType(robj, 0x10000000, 4);
            if (ro != NULL) {
                PSMTXCopy(HSD_JObjGetMtxPtr(ro->u.jobj), mtx0);
                jobj = obj;

                orient_loop(&v, mtx0, obj, update_func, 0);
                update_func(obj, 0x37, NULL);
            }
        }
        resolveLimits(robj, obj, update_func);

        for (rp = robj; rp != NULL; rp = rp->next) {
            if (RObjHasFlags(rp) && RObjHasFlags2(rp)) {
                expEvaluate(&rp->u.exp, rp->flags & 0xFFFFFFF, obj, update_func);
            }
        }
    }
}

/* .sbss is emitted in REVERSE declaration order by mwcc: the target has
 * ...DE2D8 at +0 and ...DE2DC at +4, so declare ...DE2DC first. */
u32 RObjArgBufferSize;

f32* RObjArgBuffer;

void HSD_RObjResolveRefsAll(HSD_RObj* robj, HSD_RObjDesc* desc)
{
    for (; robj != NULL && desc != NULL; robj = robj->next, desc = desc->next)
    {
        if (robj != NULL && desc != NULL) {
            switch (robj->flags & ROBJ_TYPE_MASK) {
            case REFTYPE_JOBJ:
                HSD_JObjUnrefThis(robj->u.jobj);
                robj->u.jobj =
                    HSD_IDGetDataFromTable(NULL, (u32) desc->u.joint, NULL);
                (robj->u.jobj) ? ((void) 0)
                               : __assert("robj.c", 0x330, "robj->u.jobj");
                HSD_JObjRefThis(robj->u.jobj);
                break;
            case 0x0:
                HSD_RvalueResolveRefsAll(robj->u.exp.rvalue,
                                            desc->u.exp->rvalue);
                break;
            }
        }
    }
}

static void expLoadDesc(HSD_Exp* exp, HSD_ExpDesc* desc);
static void bcexpLoadDesc(HSD_Exp* exp, HSD_ByteCodeExpDesc* desc);
HSD_RObj* HSD_RObjLoadDesc(HSD_RObjDesc* robjdesc)
{
    HSD_RObj* robj;

    if (robjdesc != NULL) {
        robj = HSD_RObjAlloc();
        robj->next = HSD_RObjLoadDesc(robjdesc->next);
        robj->flags = robjdesc->flags;
        switch (robj->flags & ROBJ_TYPE_MASK) {
        case REFTYPE_JOBJ:
            break;
        case REFTYPE_LIMIT: {
            switch (robj->flags & 0xFFFFFFF) {
            case 1:
            case 2:
            case 3:
            case 4:
            case 5:
            case 6:
                robj->u.limit = 0.017453292F * robjdesc->u.limit;
                break;
            default:
                robj->u.limit = robjdesc->u.limit;
                break;
            }
        } break;
        case REFTYPE_EXP:
            expLoadDesc(&robj->u.exp, robjdesc->u.exp);
            break;
        case REFTYPE_BYTECODE:
            bcexpLoadDesc(&robj->u.exp, robjdesc->u.bcexp);
            robj->flags &= ~ROBJ_TYPE_MASK;
            break;
        case REFTYPE_IKHINT:
            robj->u.ik_hint.bone_length = robjdesc->u.ik_hint->bone_length;
            robj->u.ik_hint.rotate_x = robjdesc->u.ik_hint->rotate_x;
            break;
        default:
            HSD_Panic("robj.c", 0x37D, "unexpected type of robj.\n");
            break;
        }
        return robj;
    }
    return NULL;
}

void HSD_RObjRemove(HSD_RObj* robj)
{
    if (robj != NULL) {
        switch (robj->flags & ROBJ_TYPE_MASK) {
        case REFTYPE_JOBJ:
            HSD_JObjUnrefThis(robj->u.jobj);
            break;
        case 0x0:
            HSD_RvalueRemoveAll(robj->u.exp.rvalue);
            break;
        }
        HSD_AObjRemove(robj->aobj);
        HSD_RObjFree(robj);
    }
}

void HSD_RObjRemoveAll(HSD_RObj* robj)
{
    HSD_RObj* next;

    for (; robj != NULL; robj = next) {
        next = robj->next;
        HSD_RObjRemove(robj);
    }
}

HSD_RObj* HSD_RObjAlloc(void)
{
    HSD_RObj* new = HSD_ObjAlloc(&hsdRObj_alloc_data);
    (new) ? ((void) 0) : __assert("robj.c", 0x3C5, "new");
    memset(new, 0, sizeof(*new));
    return new;
}

void HSD_RObjFree(HSD_RObj* robj)
{
    HSD_ObjFree(&hsdRObj_alloc_data, robj);
}

char RObjAssertPtrNItems[0x18] = "(ptr && nitems) || !ptr"; /* unread: Melee's file-scope string at this place */

void expEvaluate(HSD_Exp* exp, u32 type, void* obj,
                    HSD_ObjUpdateFunc update_func)
{
    HSD_Rvalue* rvalue;
    Vec3 scale;
    f32* cur_arg;
    int cur_bit;
    HSD_JObj* jobj;
    Quaternion rot;
    HSD_ObjData objdata;

    if (exp->nb_args == -1) {
        u32 nb_args = 0;
        HSD_Rvalue* rvalue;
        for (rvalue = exp->rvalue; rvalue != NULL; rvalue = rvalue->next) {
            nb_args += HSD_GetNbBits(rvalue->flags);
        }
        exp->nb_args = nb_args;
    }
    if (RObjArgBuffer == NULL) {
        if (RObjArgBufferSize == 0) {
            RObjArgBufferSize = 100;
        }
        RObjArgBuffer = HSD_Alloc(RObjArgBufferSize * sizeof(f32));
    }
    if (RObjArgBufferSize < exp->nb_args) {
        OSReport("Number of argment of expression exceeds the argument buffer\n"
                 "size. (requested num of arg %d, allocated %d)\n", exp->nb_args, RObjArgBufferSize);
        HSD_Panic("robj.c", 0x41B, "");
    }
    cur_arg = RObjArgBuffer;
    for (rvalue = exp->rvalue; rvalue != NULL; rvalue = rvalue->next) {
        jobj = rvalue->jobj;
        (jobj) ? ((void) 0) : __assert("robj.c", 0x424, "jobj");
        HSD_JObjSetupMatrix(rvalue->jobj);
        for (cur_bit = 1; cur_bit && cur_bit <= rvalue->flags; cur_bit <<= 1) {
            switch (rvalue->flags & cur_bit) {
            case 0x1:
                *cur_arg++ = 57.29578F * jobj->rotate.x;
                break;
            case 0x2:
                *cur_arg++ = 57.29578F * jobj->rotate.y;
                break;
            case 0x4:
                *cur_arg++ = 57.29578F * jobj->rotate.z;
                break;
            case 0x8:
                break;
            case 0x10:
                *cur_arg++ = jobj->translate.x;
                break;
            case 0x20:
                *cur_arg++ = jobj->translate.y;
                break;
            case 0x40:
                *cur_arg++ = jobj->translate.z;
                break;
            case 0x80:
                *cur_arg++ = jobj->scale.x;
                break;
            case 0x100:
                *cur_arg++ = jobj->scale.y;
                break;
            case 0x200:
                *cur_arg++ = jobj->scale.z;
                break;
            case 0x400:
            case 0x800:
                break;
            case 0x10000:
                HSD_MtxGetRotation(jobj->mtx, &rot);
                *cur_arg++ = 57.29578F * rot.x;
                break;
            case 0x20000:
                HSD_MtxGetRotation(jobj->mtx, &rot);
                *cur_arg++ = 57.29578F * rot.y;
                break;
            case 0x40000:
                HSD_MtxGetRotation(jobj->mtx, &rot);
                *cur_arg++ = 57.29578F * rot.z;
                break;
            case 0x100000:
                *cur_arg++ = jobj->mtx[0][3];
                break;
            case 0x200000:
                *cur_arg++ = jobj->mtx[1][3];
                break;
            case 0x400000:
                *cur_arg++ = jobj->mtx[2][3];
                break;
            case 0x800000:
                HSD_MtxGetScale(jobj->mtx, &scale);
                *cur_arg++ = scale.x;
                break;
            case 0x1000000:
                HSD_MtxGetScale(jobj->mtx, &scale);
                *cur_arg++ = scale.y;
                break;
            case 0x2000000:
                HSD_MtxGetScale(jobj->mtx, &scale);
                *cur_arg++ = scale.z;
                break;
            }
        }
    }
    if (exp->is_bytecode) {
        objdata.fv = HSD_ByteCodeEval(exp->expr.bytecode, RObjArgBuffer, exp->nb_args);
    } else {
        objdata.fv = exp->expr.func(RObjArgBuffer);
    }
    if (type == 1 || type == 2 || type == 3) {
        objdata.fv = 0.017453292F * objdata.fv;
    }
    update_func(obj, type, &objdata);
}

static f32 dummy_func(void* unused)
{
    return 0.0f;
}

static inline HSD_Rvalue* HSD_RvalueAlloc(void)
{
    HSD_Rvalue* rvalue = HSD_ObjAlloc(&hsdRvalueObj_alloc_data);
    (rvalue) ? ((void) 0) : __assert("robj.c", 0x485, "rvalue");
    memset(rvalue, 0, sizeof(HSD_Rvalue));
    return rvalue;
}

static inline void HSD_RvalueRemove(HSD_Rvalue* rvalue)
{
    if (rvalue != NULL) {
        HSD_JObjUnrefThis(rvalue->jobj);
        HSD_ObjFree(&hsdRvalueObj_alloc_data, rvalue);
    }
}

void HSD_RvalueRemoveAll(HSD_Rvalue* rvalue)
{
    HSD_Rvalue* next;

    for (; rvalue != NULL; rvalue = next) {
        next = rvalue->next;
        HSD_RvalueRemove(rvalue);
    }
}

static inline HSD_Rvalue* loadRvalue(HSD_RvalueList* list)
{
    HSD_Rvalue* rp;
    HSD_SList rv;

    rv.next = NULL;
    rp = (HSD_Rvalue*) &rv;
    if (list == NULL) {
        return NULL;
    } else {
        for (; list->joint != NULL; list++) {
            rp->next = HSD_RvalueAlloc();
            rp->next->flags = list->flags;
            rp = rp->next;
        }
    }
    return (HSD_Rvalue*) rv.next;
}

static void expLoadDesc(HSD_Exp* exp, HSD_ExpDesc* desc)
{
    memset(exp, 0, sizeof(HSD_Exp));
    if (desc != NULL) {
        if (desc->func != NULL) {
            exp->expr.func = desc->func;
        } else {
            exp->expr.func = dummy_func;
        }
        exp->rvalue = loadRvalue(desc->rvalue);
        exp->nb_args = -1;
    }
}

static void bcexpLoadDesc(HSD_Exp* exp, HSD_ByteCodeExpDesc* desc)
{
    memset(exp, 0, sizeof(HSD_Exp));
    if (desc != NULL) {
        if (desc->bytecode != NULL) {
            exp->expr.bytecode = desc->bytecode;
        } else {
            exp->expr.bytecode = NULL;
        }
        exp->rvalue = loadRvalue(desc->rvalue);
        exp->nb_args = -1;
        exp->is_bytecode = 1;
    }
}

void HSD_RvalueResolveRefsAll(HSD_Rvalue* rvalue, HSD_RvalueList* list)
{
    if (list == NULL) {
        return;
    }
    for (; rvalue != NULL && list->joint != NULL; rvalue = rvalue->next, list++)
    {
        if (rvalue != NULL && list != NULL) {
            HSD_JObjUnrefThis(rvalue->jobj);
            rvalue->jobj =
                HSD_IDGetDataFromTable(NULL, (u32) list->joint, NULL);
            (rvalue->jobj) ? ((void) 0)
                           : __assert("robj.c", 0x4F2, "rvalue->jobj");
            HSD_JObjRefThis(rvalue->jobj);
        }
    }
}

void HSD_RObjSetConstraintObj(HSD_RObj* robj, void* jobj)
{
    bool isDesc;

    if (robj != NULL) {
        if (robj->u.jobj != NULL) {
            HSD_JObjUnrefThis(robj->u.jobj);
            robj->u.jobj = NULL;
        }

        if (isDesc = hsdObjIsDescendantOf(jobj, HSD_CLASS_INFO(&hsdJObj)), isDesc != 0) {
            robj->u.jobj = jobj;
            HSD_JObjRefThis((HSD_JObj*) jobj);
        } else {
            OSReport("constraint only support jobj target.\n");
            __assert("robj.c", 0x51D, "0");
        }
    }
}

void _HSD_RObjForgetMemory(void)
{
    if (_HSD_MemCheckOwn(RObjArgBuffer)) {
        RObjArgBuffer = NULL;
        RObjArgBufferSize = 0;
    }
}
