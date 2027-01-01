#include "types.h"
#include "dolphin/gx/GXEnum.h"
#include "dolphin/gx/GXVert.h"
#include "dolphin/gx.h"
#include "dolphin/gxcolor.h"
#include "dolphin/mtx.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/os/OSError.h"
#include "msl/string.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/class.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/displayfunc.h"
#include "sysdolphin/baselib/forward.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/id.h"
#include "sysdolphin/baselib/initialize.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/list.h"
#include "sysdolphin/baselib/memory.h"
#include "sysdolphin/baselib/mtx.h"
#include "sysdolphin/baselib/perf.h"
#include "sysdolphin/baselib/util.h"
#include "sysdolphin/baselib/pobj.h"
#include "sysdolphin/baselib/shapeanim.h"
#include "sysdolphin/baselib/state.h"
#include "sysdolphin/baselib/tobj.h"

#define HSD_POBJ_METHOD(o) ((HSD_PObjInfo*) (o)->parent.class_info)

#define POBJ_ANIM (1 << 3)
#define POBJ_TYPE_MASK 0x3000
#define POBJ_SKIN (0 << 12)
#define POBJ_SHAPEANIM (1 << 12)
#define POBJ_ENVELOPE (2 << 12)
#define pobj_type(o) ((o)->flags & POBJ_TYPE_MASK)

#define SHAPESET_ADDITIVE 2

static void PObjInfoInit(void);

HSD_PObjInfo hsdPObj = { PObjInfoInit };

static HSD_VtxDescList* prev_vtxdesc;
static HSD_VtxDescList* prev_vtxdesclist_array;
static u32 normal_buffer_size;
static u32 vertex_buffer_size;
static f32 (*normal_buffer)[3];
static f32 (*vertex_buffer)[3];
static HSD_PObjInfo* default_class;

static struct mtx_mark_t {
    void* obj;
    u32 mark;
} mtx_mark[2];

u32 HSD_PObjGetFlags(HSD_PObj* pobj)
{
    if (pobj != NULL) {
        return pobj->flags;
    }
    return 0;
}

static void HSD_PObjRemoveAnimByFlags(HSD_PObj* pobj, u32 flags)
{
    if (pobj == NULL) {
        return;
    }
    if (flags & POBJ_ANIM) {
        HSD_AObjRemove(pobj->aobj);
        pobj->aobj = NULL;
    }
}

void HSD_PObjRemoveAnimAllByFlags(HSD_PObj* pobj, u32 flags)
{
    HSD_PObj* pp;

    if (pobj == NULL) {
        return;
    }
    for (pp = pobj; pp != NULL; pp = pp->next) {
        HSD_PObjRemoveAnimByFlags(pp, flags);
    }
}

#define next_p(p) ((p) != NULL ? (p)->next : NULL)

static void HSD_PObjAddAnim(HSD_PObj* pobj, HSD_ShapeAnim* shapeanim)
{
    if (pobj == NULL) {
        return;
    }
    if (pobj->aobj) {
        HSD_AObjRemove(pobj->aobj);
    }
    pobj->aobj = HSD_AObjLoadDesc(shapeanim->aobjdesc);
}

void HSD_PObjAddAnimAll(HSD_PObj* pobj, HSD_ShapeAnim* shapeanim)
{
    HSD_PObj* po;
    HSD_ShapeAnim* sa;

    if (pobj == NULL || shapeanim == NULL) {
        return;
    }
    for (po = pobj, sa = shapeanim; po != NULL; po = po->next, sa = next_p(sa)) {
        HSD_PObjAddAnim(po, sa);
    }
}

static void HSD_PObjReqAnimByFlags(HSD_PObj* pobj, f32 startframe, u32 flags)
{
    if (pobj == NULL) {
        return;
    }
    if (flags & POBJ_ANIM) {
        HSD_AObjReqAnim(pobj->aobj, startframe);
    }
}

void HSD_PObjReqAnimAllByFlags(HSD_PObj* pobj, f32 startframe, u32 flags)
{
    HSD_PObj* pp;

    if (pobj == NULL) {
        return;
    }
    for (pp = pobj; pp; pp = pp->next) {
        HSD_PObjReqAnimByFlags(pp, startframe, flags);
    }
}

static void ShapeSetSetAnimResult(HSD_ShapeSet* shape_set, u32 type, HSD_ObjData* val)
{
    if (shape_set->flags & SHAPESET_ADDITIVE) {
        shape_set->blend.bp[type - 2] = val->fv;
    } else {
        shape_set->blend.bl = val->fv;
    }
}

static void PObjUpdateFunc(void* obj, s32 type, HSD_ObjData* val)
{
    HSD_PObj* pobj = obj;
    if (pobj == NULL) {
        return;
    }
    if (pobj_type(pobj) == POBJ_SHAPEANIM) {
        ShapeSetSetAnimResult(pobj->u.shape_set, type, val);
    }
}

static void HSD_PObjAnim(HSD_PObj* pobj)
{
    if (pobj != NULL) {
        HSD_AObjInterpretAnim(pobj->aobj, pobj, HSD_POBJ_METHOD(pobj)->update);
    }
}

void HSD_PObjAnimAll(HSD_PObj* pobj)
{
    HSD_PObj* pp;

    if (pobj != NULL) {
        for (pp = pobj; pp != NULL; pp = pp->next) {
            HSD_PObjAnim(pp);
        }
    }
}

static HSD_Envelope* HSD_EnvelopeAlloc(void)
{
    HSD_Envelope* envelope = hsdAllocMemPiece(sizeof(HSD_Envelope));
    HSD_ASSERT(0x1AC, envelope);
    memset(envelope, 0, sizeof(HSD_Envelope));
    return envelope;
}

static HSD_SList* loadEnvelopeDesc(HSD_EnvelopeDesc** edesc_p)
{
    HSD_SList* list = NULL;
    HSD_SList** list_p = &list;

    if (edesc_p == NULL) {
        return NULL;
    }

    while (*edesc_p) {
        HSD_Envelope* envelope = NULL;
        HSD_Envelope** env_p = &envelope;
        HSD_EnvelopeDesc* edesc = *edesc_p;

        while (edesc->joint) {
            *env_p = HSD_EnvelopeAlloc();
            (*env_p)->weight = edesc->weight;
            env_p = &(*env_p)->next;
            edesc++;
        }

        (*list_p) = HSD_SListAlloc();
        (*list_p)->data = envelope;
        list_p = &(*list_p)->next;
        edesc_p++;
    }
    return list;
}

static HSD_ShapeSet* HSD_ShapeSetAlloc(void)
{
    HSD_ShapeSet* shape_set = hsdAllocMemPiece(sizeof(HSD_ShapeSet));
    HSD_ASSERT(0x1E5, shape_set);
    memset(shape_set, 0, sizeof(HSD_ShapeSet));
    return shape_set;
}

static HSD_ShapeSet* loadShapeSetDesc(HSD_PObjDesc* desc)
{
    HSD_ShapeSet* shape_set;
    HSD_ShapeSetDesc* sdesc = desc->u.shape_set;
    int i;

    shape_set = HSD_ShapeSetAlloc();
    shape_set->flags = sdesc->flags;
    shape_set->nb_shape = sdesc->nb_shape;
    shape_set->nb_vertex_index = sdesc->nb_vertex_index;
    shape_set->vertex_desc = sdesc->vertex_desc;
    shape_set->vertex_idx_list = sdesc->vertex_idx_list;
    shape_set->nb_normal_index = sdesc->nb_normal_index;
    shape_set->normal_desc = sdesc->normal_desc;
    shape_set->normal_idx_list = sdesc->normal_idx_list;
    if (shape_set->flags & SHAPESET_ADDITIVE) {
        shape_set->blend.bp = HSD_Alloc(shape_set->nb_shape * sizeof(f32));
        for (i = 0; i < shape_set->nb_shape; i++) {
            shape_set->blend.bp[i] = 0.0f;
        }
    } else {
        shape_set->blend.bl = 0.0f;
    }
    return shape_set;
}

static int PObjLoad(HSD_PObj* pobj, HSD_PObjDesc* desc)
{
    pobj->next = HSD_PObjLoadDesc(desc->next);
    pobj->verts = desc->verts;
    pobj->flags = desc->flags;
    pobj->n_display = desc->n_display;
    pobj->display = desc->display;
    switch (pobj_type(pobj)) {
    case POBJ_SHAPEANIM:
        pobj->u.shape_set = loadShapeSetDesc(desc);
        break;
    case POBJ_ENVELOPE:
        pobj->u.envelope_list = loadEnvelopeDesc(desc->u.envelope_p);
        break;
    case POBJ_SKIN:
        break;
    default:
        HSD_PANIC(0x22D, "pobj: unexected type.\n");
    }
    _HSD_NeedCacheInvalidate(1);
    return 0;
}

HSD_PObj* HSD_PObjLoadDesc(HSD_PObjDesc* pobjdesc)
{
    if (pobjdesc != NULL) {
        HSD_PObj* pobj;
        HSD_ClassInfo* info;

        if (!pobjdesc->class_name || !(info = hsdSearchClassInfo(pobjdesc->class_name))) {
            pobj = HSD_PObjAlloc();
        } else {
            pobj = hsdNew(info);
            HSD_ASSERT(0x24A, pobj);
        }
        HSD_POBJ_METHOD(pobj)->load(pobj, pobjdesc);
        return pobj;
    } else {
        return NULL;
    }
}

static void HSD_PObjRemove(HSD_PObj* pobj)
{
    if (pobj != NULL) {
        HSD_POBJ_METHOD(pobj)->parent.release((HSD_Class*) pobj);
        HSD_POBJ_METHOD(pobj)->parent.destroy((HSD_Class*) pobj);
    }
}

void HSD_PObjRemoveAll(HSD_PObj* pobj)
{
    HSD_PObj* next;

    while (pobj != NULL) {
        next = pobj->next;
        HSD_PObjRemove(pobj);
        pobj = next;
    }
}

void HSD_PObjSetDefaultClass(HSD_PObjInfo* info)
{
    if (info != NULL) {
        HSD_ASSERT(0x28E, hsdIsDescendantOf(info, &hsdPObj));
    }
    default_class = info;
}

HSD_PObjInfo* HSD_PObjGetCurrent(void)
{
    return default_class ? default_class : &hsdPObj;
}

static HSD_PObjInfo* HSD_PObjGetDefaultClass(void)
{
    return default_class ? default_class : &hsdPObj;
}

HSD_PObj* HSD_PObjAlloc(void)
{
    HSD_PObj* pobj = hsdNew(&HSD_PObjGetDefaultClass()->parent);
    HSD_ASSERT(0x2AC, pobj);
    return pobj;
}

static void resolveEnvelope(HSD_SList* list, HSD_EnvelopeDesc** edesc_p)
{
    if (list == NULL || edesc_p == NULL) {
        return;
    }

    for (; list && *edesc_p; list = list->next, edesc_p++) {
        HSD_Envelope* env = list->data;
        HSD_EnvelopeDesc* edesc = *edesc_p;

        while (env && edesc->joint) {
            HSD_JObjUnrefThis(env->jobj);
            env->jobj = HSD_IDGetDataFromTable(NULL, (u32) edesc->joint, NULL);
            HSD_ASSERT(0x2CD, env->jobj);
            HSD_JObjRefThis(env->jobj);
            env = env->next;
            edesc++;
        }
    }
}

static void HSD_PObjResolveRefs(HSD_PObj* pobj, HSD_PObjDesc* pdesc)
{
    if (!pobj || !pdesc) {
        return;
    }

    switch (pobj_type(pobj)) {
    case POBJ_ENVELOPE:
        resolveEnvelope(pobj->u.envelope_list, pdesc->u.envelope_p);
        break;
    case POBJ_SKIN:
        HSD_JObjUnrefThis(pobj->u.jobj);
        pobj->u.jobj = NULL;
        if (pdesc->u.joint != NULL) {
            pobj->u.jobj = HSD_IDGetDataFromTable(NULL, (u32) pdesc->u.joint, NULL);
            HSD_ASSERT(0x2E8, pobj->u.jobj);
            HSD_JObjRefThis(pobj->u.jobj);
        }
        break;
    default:
        break;
    }
}

void HSD_PObjResolveRefsAll(HSD_PObj* pobj, HSD_PObjDesc* pdesc)
{
    for (; pobj != NULL && pdesc != NULL; pobj = pobj->next, pdesc = pdesc->next) {
        HSD_PObjResolveRefs(pobj, pdesc);
    }
}

void HSD_ClearVtxDesc(void)
{
    GXClearVtxDesc();
    prev_vtxdesclist_array = 0;
    prev_vtxdesc = 0;
}

static void get_shape_vertex_xyz(HSD_ShapeSet* shape_set, int shape_id, int arrayidx,
                             f32 dst[3]) {
    u8* index_array = shape_set->vertex_idx_list[shape_id];
    s32 idx;
    void* src_base;
    s32 comp_type;

    if (shape_set->vertex_desc->attr_type == GX_INDEX16) {
        idx = index_array[arrayidx * 2];
        idx = (idx << 8) + index_array[arrayidx * 2 + 1];
    } else {
        idx = index_array[arrayidx];
    }

    HSD_ASSERT(0x43D, shape_set->vertex_desc->comp_cnt == GX_POS_XYZ);
    src_base = ((u8*) shape_set->vertex_desc->vertex) + idx * shape_set->vertex_desc->stride;
    comp_type = shape_set->vertex_desc->comp_type;

    if (comp_type == GX_F32) {
        memcpy(dst, src_base, 12);
    } else {
        s32 decimal_point = 1 << shape_set->vertex_desc->frac;
        switch (comp_type) {
        case GX_U8: {
            u8* src = src_base;
            dst[0] = (f32) src[0] / decimal_point;
            dst[1] = (f32) src[1] / decimal_point;
            dst[2] = (f32) src[2] / decimal_point;
        } break;

        case GX_S8: {
            s8* src = src_base;
            dst[0] = (f32) src[0] / decimal_point;
            dst[1] = (f32) src[1] / decimal_point;
            dst[2] = (f32) src[2] / decimal_point;
        } break;

        case GX_U16: {
            u16* src = src_base;
            dst[0] = (f32) src[0] / decimal_point;
            dst[1] = (f32) src[1] / decimal_point;
            dst[2] = (f32) src[2] / decimal_point;
        } break;

        case GX_S16: {
            s16* src = src_base;
            dst[0] = (f32) src[0] / decimal_point;
            dst[1] = (f32) src[1] / decimal_point;
            dst[2] = (f32) src[2] / decimal_point;
        } break;

        default:
            HSD_PANIC(0x468, "unexpected vertex type.\n");
        }
    }
}

static void get_shape_normal_xyz(HSD_ShapeSet* shape_set, int shape_id, int arrayidx,
                             f32 dst[3])
{
    u8* index_array = shape_set->normal_idx_list[shape_id];
    s32 idx;
    void* src_base;
    s32 comp_type;

    if (shape_set->normal_desc->attr_type == GX_INDEX16) {
        idx = index_array[arrayidx * 2];
        idx = (idx << 8) + index_array[arrayidx * 2 + 1];
    } else {
        idx = index_array[arrayidx];
    }

    HSD_ASSERT(0x47C, shape_set->normal_desc->comp_cnt == GX_NRM_XYZ);

    comp_type = shape_set->normal_desc->comp_type;
    src_base = ((u8*) shape_set->normal_desc->vertex)
        + idx * shape_set->normal_desc->stride;

    if (comp_type == GX_F32) {
        memcpy(dst, src_base, sizeof(f32[3]));
    } else {
        s32 decimal_point = 1 << shape_set->normal_desc->frac;
        switch (comp_type) {
        case GX_U8: {
            u8* src = src_base;
            dst[0] = (f32) src[0] / decimal_point;
            dst[1] = (f32) src[1] / decimal_point;
            dst[2] = (f32) src[2] / decimal_point;
        } break;
        case GX_S8: {
            s8* src = src_base;
            dst[0] = (f32) src[0] / decimal_point;
            dst[1] = (f32) src[1] / decimal_point;
            dst[2] = (f32) src[2] / decimal_point;
        } break;
        case GX_U16: {
            u16* src = src_base;
            dst[0] = (f32) src[0] / decimal_point;
            dst[1] = (f32) src[1] / decimal_point;
            dst[2] = (f32) src[2] / decimal_point;
        } break;
        case GX_S16: {
            s16* src = src_base;
            dst[0] = (f32) src[0] / decimal_point;
            dst[1] = (f32) src[1] / decimal_point;
            dst[2] = (f32) src[2] / decimal_point;
        } break;
        default:
            HSD_PANIC(0x4A7, "unexpected normal type.");
        }
    }
}

static void get_shape_nbt_xyz(HSD_ShapeSet* shape_set, int shape_id, int arrayidx, f32* dst)
{
    u8* index_array = shape_set->normal_idx_list[shape_id];
    int i;
    s32 idx;
    s32 comp_type;
    void* src_base;

    HSD_ASSERT(0x4B4, shape_set->normal_desc->attr == GX_VA_NBT);

    if (shape_set->normal_desc->attr_type == GX_INDEX16) {
        idx = index_array[arrayidx * 2];
        idx = (idx << 8) + index_array[arrayidx * 2 + 1];
    } else {
        idx = index_array[arrayidx];
    }

    HSD_ASSERT(0x4BD, shape_set->normal_desc->comp_cnt == GX_NRM_XYZ);

    comp_type = shape_set->normal_desc->comp_type;
    src_base = ((u8*) shape_set->normal_desc->vertex) + idx * shape_set->normal_desc->stride;

    if (comp_type == GX_F32) {
        memcpy(dst, src_base, sizeof(f32[9]));
    } else {
        s32 decimal_point = 1 << shape_set->normal_desc->frac;
        switch (comp_type) {
        case GX_U8:
            for (i = 0; i < 9; i++) {
                dst[i] = (f32) ((u8*) src_base)[i] / decimal_point;
            }
            break;
        case GX_S8:
            for (i = 0; i < 9; i++) {
                dst[i] = (f32) ((s8*) src_base)[i] / decimal_point;
            }
            break;
        case GX_U16:
            for (i = 0; i < 9; i++) {
                dst[i] = (f32) ((u16*) src_base)[i] / decimal_point;
            }
            break;
        case GX_S16:
            for (i = 0; i < 9; i++) {
                dst[i] = (f32) ((s16*) src_base)[i] / decimal_point;
            }
            break;
        default:
            HSD_PANIC(0x4DC, "unexpected normal type.");
        }
    }
}

/* the pointer-macro form over GXVert.h's PPCWGPipe (the absolute-address GXWGFifo compiles differently) */
#define GXWGFifo_isa (*(volatile PPCWGPipe*)0xCC008000)

static inline void GXPosition3f32_isa(f32 x, f32 y, f32 z)
{
    GXWGFifo_isa.f32 = x;
    GXWGFifo_isa.f32 = y;
    GXWGFifo_isa.f32 = z;
}
static inline void GXNormal3f32_isa(f32 x, f32 y, f32 z)
{
    GXWGFifo_isa.f32 = x;
    GXWGFifo_isa.f32 = y;
    GXWGFifo_isa.f32 = z;
}
static inline void GXColor3u8_isa(u8 r, u8 g, u8 b)
{
    GXWGFifo_isa.u8 = r;
    GXWGFifo_isa.u8 = g;
    GXWGFifo_isa.u8 = b;
}
static inline void GXColor4u8_isa(u8 r, u8 g, u8 b, u8 a)
{
    GXWGFifo_isa.u8 = r;
    GXWGFifo_isa.u8 = g;
    GXWGFifo_isa.u8 = b;
    GXWGFifo_isa.u8 = a;
}
static inline void GXMatrixIndex1u8_isa(u8 x) { GXWGFifo_isa.u8 = x; }
static inline void GXTexCoord1x16_isa(u16 x) { GXWGFifo_isa.u16 = x; }
static inline void GXTexCoord1x8_isa(u8 x) { GXWGFifo_isa.u8 = x; }
static inline void GXColor1x16_isa(u16 x) { GXWGFifo_isa.u16 = x; }
static inline void GXColor1x8_isa(u8 x) { GXWGFifo_isa.u8 = x; }
static inline void GXColor1u16_isa(u16 x) { GXWGFifo_isa.u16 = x; }

static void interpretShapeAnimDisplayList(HSD_PObj* pobj, f32 (*vertex)[3], f32 (*normal)[3])
{
    u8* dl = pobj->display;
    s32 length = pobj->n_display << 5;
    s32 l;

    for (l = 0; l + 3 < length;) {
        s32 n = dl[1] << 8 | dl[2];
        s32 m = 3;
        s32 i, j;

        if ((dl[0] & 0xF8) == 0) {
            break;
        }
        GXBegin(dl[0] & 0xF8, dl[0] & 7, n);
        for (i = 0; i < n; i++) {
            for (j = 0;; j++) {
                HSD_VtxDescList* desc = &pobj->verts[j];
                if (GX_VA_NULL == desc->attr) {
                    break;
                } else {
                    u16 idx = dl[m++];
                    switch (desc->attr) {
                    case GX_VA_PNMTXIDX:
                    case GX_VA_TEX0MTXIDX:
                    case GX_VA_TEX1MTXIDX:
                    case GX_VA_TEX2MTXIDX:
                    case GX_VA_TEX3MTXIDX:
                    case GX_VA_TEX4MTXIDX:
                    case GX_VA_TEX5MTXIDX:
                    case GX_VA_TEX6MTXIDX:
                    case GX_VA_TEX7MTXIDX:
                        GXMatrixIndex1u8_isa(idx);
                        break;

                    case GX_VA_POS:
                        if (desc->attr_type == GX_INDEX16) {
                            idx = (idx << 8) | dl[m++];
                        }
                        GXPosition3f32_isa(vertex[idx][0], vertex[idx][1], vertex[idx][2]);
                        break;

                    case GX_VA_NRM:
                        if (desc->attr_type == GX_INDEX16) {
                            idx = (idx << 8) | dl[m++];
                        }
                        GXNormal3f32_isa(normal[idx][0], normal[idx][1], normal[idx][2]);
                        break;

                    case GX_VA_NBT:
                        if (desc->attr_type == GX_INDEX16) {
                            idx = (idx << 8) | dl[m++];
                        }
                        idx *= 3;
                        GXNormal3f32_isa(normal[idx + 0][0], normal[idx + 0][1], normal[idx + 0][2]);
                        GXNormal3f32_isa(normal[idx + 1][0], normal[idx + 1][1], normal[idx + 1][2]);
                        GXNormal3f32_isa(normal[idx + 2][0], normal[idx + 2][1], normal[idx + 2][2]);
                        break;

                    case GX_VA_TEX0:
                    case GX_VA_TEX1:
                    case GX_VA_TEX2:
                    case GX_VA_TEX3:
                    case GX_VA_TEX4:
                    case GX_VA_TEX5:
                    case GX_VA_TEX6:
                    case GX_VA_TEX7:
                        if (desc->attr_type == GX_INDEX16) {
                            idx = (idx << 8) | dl[m++];
                            GXTexCoord1x16_isa(idx);
                        } else {
                            GXTexCoord1x8_isa(idx);
                        }
                        break;

                    case GX_VA_CLR0:
                    case GX_VA_CLR1:
                        if (desc->attr_type == GX_INDEX16) {
                            idx = (idx << 8) | dl[m++];
                            GXColor1x16_isa(idx);
                        } else if (desc->attr_type == GX_INDEX8) {
                            GXColor1x8_isa(idx);
                        } else {
                            switch (desc->comp_type) {
                            case 0:
                            case 3:
                                GXColor1u16_isa((idx << 8) | dl[m++]);
                                break;
                            case 1:
                            case 4:
                                GXColor3u8_isa(idx, dl[m], dl[m + 1]);
                                m += 2;
                                break;
                            case 2:
                            case 5:
                                GXColor4u8_isa(idx, dl[m], dl[m + 1], dl[m + 2]);
                                m += 3;
                                break;
                            }
                        }
                        break;
                    default:
                        if (desc->attr_type == GX_INDEX16) {
                            idx = (idx << 8) | dl[m++];
                        }
                        OSReport("attr(%d) is not supported by sysdolphin\n", desc->attr);
                        break;
                    }
                }
            }
        }
        l = l + (m);
        dl += m;
    }
}
#define DS_MIN(a, b) ((a) < (b) ? (a) : (b))
#define DS_MAX(a, b) ((a) > (b) ? (a) : (b))

static void drawShapeAnim(HSD_PObj* pobj)
{
    HSD_ShapeSet* shape_set = pobj->u.shape_set;
    f32 blend;
    int shape_id, i;
    int blend_nbt;

    if (vertex_buffer_size == 0) {
        vertex_buffer_size = 2000;
        vertex_buffer = HSD_Alloc(vertex_buffer_size * sizeof(f32[3]));
    }
    HSD_ASSERT(0x56E, vertex_buffer_size >= shape_set->nb_vertex_index);
    if (shape_set->normal_desc && normal_buffer_size == 0) {
        normal_buffer_size = 2000;
        normal_buffer = HSD_Alloc(normal_buffer_size * sizeof(f32[3]));
    }

    if (shape_set->normal_desc) {
        if (shape_set->normal_desc->attr == GX_VA_NRM) {
            HSD_ASSERT(0x577, normal_buffer_size >= shape_set->nb_normal_index);
            blend_nbt = 0;
        } else {
            HSD_ASSERT(0x57A, normal_buffer_size >= shape_set->nb_normal_index * 3);
            blend_nbt = 1;
        }
    }

    if (shape_set->flags & 1) {
        blend = shape_set->blend.bl;
        shape_id = DS_MIN(DS_MAX(0, (int) blend), shape_set->nb_shape - 1);
        blend = DS_MIN(DS_MAX(0.0, blend - (f32) shape_id), 1.0);
        for (i = 0; i < shape_set->nb_vertex_index; i++) {
            f32 s0[3], s1[3];

            get_shape_vertex_xyz(shape_set, shape_id, i, s0);
            get_shape_vertex_xyz(shape_set, DS_MIN(shape_id + 1, shape_set->nb_shape - 1), i, s1);
            vertex_buffer[i][0] = (s1[0] - s0[0]) * blend + s0[0];
            vertex_buffer[i][1] = (s1[1] - s0[1]) * blend + s0[1];
            vertex_buffer[i][2] = (s1[2] - s0[2]) * blend + s0[2];
        }
        if (shape_set->nb_normal_index) {
            if (blend_nbt) {
                for (i = 0; i < shape_set->nb_normal_index; i++) {
                    f32 s0[9], s1[9];
                    int j;
                    s32 idx = i * 3;

                    get_shape_nbt_xyz(shape_set, shape_id, i, s0);
                    get_shape_nbt_xyz(shape_set, DS_MIN(shape_id + 1, shape_set->nb_shape - 1), i, s1);
                    for (j = 0; j < 9; j++) {
                        normal_buffer[idx][j] = (s1[j] - s0[j]) * blend + s0[j];
                    }
                }
            } else {
                for (i = 0; i < shape_set->nb_normal_index; i++) {
                    f32 s0[3], s1[3];

                    get_shape_normal_xyz(shape_set, shape_id, i, s0);
                    get_shape_normal_xyz(shape_set, DS_MIN(shape_id + 1, shape_set->nb_shape - 1), i, s1);
                    normal_buffer[i][0] = (s1[0] - s0[0]) * blend + s0[0];
                    normal_buffer[i][1] = (s1[1] - s0[1]) * blend + s0[1];
                    normal_buffer[i][2] = (s1[2] - s0[2]) * blend + s0[2];
                }
            }
        }
    } else {
        int j;
        f32* blend_bp;
        blend_bp = shape_set->blend.bp;
        for (i = 0; i < shape_set->nb_vertex_index; i++) {
            get_shape_vertex_xyz(shape_set, 0, i, vertex_buffer[i]);
            for (j = 0; j < shape_set->nb_shape; j++) {
                f32 b = DS_MAX(0.0, blend_bp[j]);
                f32 s[3];

                get_shape_vertex_xyz(shape_set, j + 1, i, s);
                vertex_buffer[i][0] += s[0] * b;
                vertex_buffer[i][1] += s[1] * b;
                vertex_buffer[i][2] += s[2] * b;
            }
        }
        if (shape_set->nb_normal_index) {
            if (blend_nbt) {
                for (i = 0; i < shape_set->nb_normal_index; i++) {
                    s32 idx = i * 3;
                    get_shape_nbt_xyz(shape_set, 0, i, normal_buffer[idx]);
                    for (j = 0; j < shape_set->nb_shape; j++) {
                        f32 b = DS_MAX(0.0, blend_bp[j]);
                        f32 s[9];
                        int k;

                        get_shape_nbt_xyz(shape_set, j + 1, i, s);
                        for (k = 0; k < 9; k++) {
                            normal_buffer[idx][k] += s[k] * b;
                        }
                    }
                }
            } else {
                for (i = 0; i < shape_set->nb_normal_index; i++) {
                    get_shape_normal_xyz(shape_set, 0, i, normal_buffer[i]);
                    for (j = 0; j < shape_set->nb_shape; j++) {
                        f32 b = DS_MAX(0.0, blend_bp[j]);
                        f32 s[3];

                        get_shape_normal_xyz(shape_set, j + 1, i, s);
                        normal_buffer[i][0] += s[0] * b;
                        normal_buffer[i][1] += s[1] * b;
                        normal_buffer[i][2] += s[2] * b;
                    }
                }
            }
        }
    }
    interpretShapeAnimDisplayList(pobj, vertex_buffer, normal_buffer);
}

#define SETUP_NONE 0
#define SETUP_NORMAL 1
#define SETUP_REFLECTION 2
#define SETUP_HIGHLIGHT 4
#define SETUP_NORMAL_PROJECTION 6
#define SETUP_JOINT0 1
#define SETUP_JOINT1 2

static inline void HSD_PerfCountMtxLoad(void)
{
    HSD_PerfCurrentStat.nb_mtx_load += 1;
}

static inline void HSD_MtxInverseTranspose(Mtx src, Mtx dest)
{
    if (!PSMTXInvXpose(src, dest)) {
        PSMTXCopy(src, dest);
    }
}

static void HSD_PObjSetMtxMark(int idx, void* obj, u32 mark)
{
    if (idx >= 2) {
        return;
    }

    if (0 <= idx && idx < 2) {
    } else {
        mtx_mark[idx].obj = obj;
        mtx_mark[idx].mark = mark;
    }
}

static void HSD_PObjGetMtxMark(int idx, void** obj, u32* mark)
{
    if (idx < 0 || 2 <= idx) {
        *obj = NULL;
        *mark = 0;
    } else {
        *obj = mtx_mark[idx].obj;
        *mark = mtx_mark[idx].mark;
    }
}

static s32 GetSetupFlags(HSD_JObj* jobj, u32 rendermode)
{
    s32 flags = SETUP_NONE;
    if (jobj->flags & JOBJ_LIGHTING) {
        flags |= SETUP_NORMAL;
    }
    if (_HSD_TObjGetCurrentByType(NULL, 1)) {
        flags |= SETUP_NORMAL | SETUP_REFLECTION;
    }
    if (_HSD_TObjGetCurrentByType(NULL, 2)) {
        flags |= SETUP_NORMAL | SETUP_HIGHLIGHT;
    }
    return flags;
}

static void SetupRigidModelMtx(HSD_PObj* pobj, Mtx vmtx, Mtx pmtx,
                                      u32 rendermode)
{
    HSD_JObj* jobj;
    Mtx n;
    s32 flags;

    jobj = HSD_JObjGetCurrent();

    {
        void* obj;
        u32 mark;

        HSD_PObjGetMtxMark(0, &obj, &mark);
        if (obj == jobj && mark == 1) {
            return;
        }
        HSD_PObjSetMtxMark(0, jobj, 1);
    }

    GXSetCurrentMtx(0);
    GXLoadPosMtxImm(pmtx, 0);
    HSD_PerfCountMtxLoad();

    flags = GetSetupFlags(jobj, rendermode);

    if (flags & SETUP_NORMAL) {
        HSD_MtxInverseTranspose(pmtx, n);
        if (jobj->flags & JOBJ_LIGHTING) {
            GXLoadNrmMtxImm(n, 0);
            HSD_PerfCountMtxLoad();
        }
        if (flags & SETUP_NORMAL_PROJECTION) {
            GXLoadTexMtxImm(n, 30, 0);
            HSD_PerfCountMtxLoad();
        }
    }
}

void HSD_PObjClearMtxMark(void* obj, u32 mark)
{
    int i;

    for (i = 0; i < 2; i++) {
        mtx_mark[i].obj = obj;
        mtx_mark[i].mark = mark;
    }
}

static void SetupSharedVtxModelMtx(HSD_PObj* pobj, Mtx vmtx, Mtx pmtx, u32 rendermode)
{
    HSD_JObj* jobj;
    Mtx n0, n1, m;
    s32 flags = SETUP_NONE;

    jobj = HSD_JObjGetCurrent();
    {
        void* obj;
        u32 mark;

        HSD_PObjGetMtxMark(0, &obj, &mark);
        if (obj != jobj && mark != 1) {
            flags |= SETUP_JOINT0;
        }

        HSD_PObjGetMtxMark(1, &obj, &mark);
        if (obj != pobj->u.jobj && mark != 1) {
            flags |= SETUP_JOINT1;
        }
    }

    if (flags == SETUP_NONE) {
        return;
    }

    flags |= GetSetupFlags(jobj, rendermode);

    if (flags | SETUP_JOINT0) {
        GXSetCurrentMtx(0);
        GXLoadPosMtxImm(pmtx, 0);
        HSD_PerfCountMtxLoad();

        if (flags & SETUP_NORMAL) {
            HSD_MtxInverseTranspose(pmtx, n0);
            if (jobj->flags & JOBJ_LIGHTING) {
                GXLoadNrmMtxImm(n0, 0);
                HSD_PerfCountMtxLoad();
            }
            if (flags & SETUP_NORMAL_PROJECTION) {
                GXLoadTexMtxImm(n0, 30, 0);
                HSD_PerfCountMtxLoad();
            }
        }
    }
    if (flags | SETUP_JOINT1) {
        HSD_JObjSetupMatrix(pobj->u.jobj);
        PSMTXConcat(vmtx, pobj->u.jobj->mtx, m);
        GXLoadPosMtxImm(m, 3);
        HSD_PerfCountMtxLoad();

        if (flags & SETUP_NORMAL) {
            HSD_MtxInverseTranspose(m, n1);
            if (jobj->flags & JOBJ_LIGHTING) {
                GXLoadNrmMtxImm(n1, 3);
                HSD_PerfCountMtxLoad();
            }
            if (flags & SETUP_NORMAL_PROJECTION) {
                GXLoadTexMtxImm(n1, 33, 0);
                HSD_PerfCountMtxLoad();
            }
        }
    }
}

static inline u32 Index2PosNrmMtx(u32 index)
{
    return HSD_Index2PosNrmMtx[index];
}

static void SetupEnvelopeModelMtx(HSD_PObj* pobj, Mtx vmtx, Mtx pmtx, u32 rendermode)
{
    HSD_JObj* jobj;
    HSD_SList* list;
    s32 MtxIdx;
    MtxPtr right;
    Mtx mtx;
    s32 flags;

    jobj = HSD_JObjGetCurrent();
    HSD_PObjClearMtxMark(NULL, 2);
    flags = GetSetupFlags(jobj, rendermode);
    right = _HSD_mkEnvelopeModelNodeMtx(jobj, mtx);
    for (MtxIdx = 0, list = pobj->u.envelope_list; MtxIdx < 10 && list != NULL;
         MtxIdx++, list = list->next)
    {
        Mtx tmp2;
        Mtx tmp;
        MtxPtr mtxp;
        HSD_Envelope* envelope = list->data;
        s32 mtx_no = Index2PosNrmMtx(MtxIdx);
        s32 perf = 0;

        HSD_ASSERT(0x71C, envelope);
        if (envelope->weight >= 1.0f) {
            HSD_JObjSetupMatrix(envelope->jobj);
            if (right) {
                PSMTXConcat(envelope->jobj->mtx, envelope->jobj->envelopemtx, tmp2);
                mtxp = tmp2;
            } else {
                mtxp = envelope->jobj->mtx;
            }
        } else {
            tmp2[0][0] = tmp2[0][1] = tmp2[0][2] = tmp2[0][3] = tmp2[1][0] =
                tmp2[1][1] = tmp2[1][2] = tmp2[1][3] = tmp2[2][0] = tmp2[2][1] =
                    tmp2[2][2] = tmp2[2][3] = 0.0f;
            while (envelope != NULL) {
                HSD_JObj* jp;

                HSD_ASSERT(0x730, envelope->jobj);
                jp = envelope->jobj;
                HSD_JObjSetupMatrix(jp);
                HSD_ASSERT(0x733, jp->mtx);
                HSD_ASSERT(0x734, jp->envelopemtx);
                PSMTXConcat(jp->mtx, jp->envelopemtx, tmp);
                HSD_MtxScaledAdd(tmp, tmp2, tmp2, envelope->weight);
                perf++;
                envelope = envelope->next;
            }
            mtxp = tmp2;
        }
        HSD_PerfCountEnvelopeBlending(perf);
        if (right) {
            PSMTXConcat(mtxp, right, tmp2);
        }
        PSMTXConcat(vmtx, mtxp, tmp);
        GXLoadPosMtxImm(tmp, mtx_no);
        HSD_PerfCountMtxLoad();
        if (flags & SETUP_NORMAL) {
            HSD_MtxInverseTranspose(tmp, tmp2);
            if (jobj->flags & JOBJ_LIGHTING) {
                GXLoadNrmMtxImm(tmp2, mtx_no);
                HSD_PerfCountMtxLoad();
            }
            if (flags & SETUP_NORMAL_PROJECTION) {
                GXLoadTexMtxImm(tmp2, HSD_Index2TexMtx(MtxIdx), 0);
                HSD_PerfCountMtxLoad();
            }
        }
    }
}

static void PObjSetupMtx(HSD_PObj* pobj, Mtx vmtx, Mtx pmtx, u32 rendermode)
{
    switch (pobj_type(pobj)) {
    case POBJ_SKIN:
        if (!pobj->u.jobj) {
            SetupRigidModelMtx(pobj, vmtx, pmtx, rendermode);
        } else {
            SetupSharedVtxModelMtx(pobj, vmtx, pmtx, rendermode);
        }
        break;
    case POBJ_SHAPEANIM:
        SetupRigidModelMtx(pobj, vmtx, pmtx, rendermode);
        break;
    case POBJ_ENVELOPE:
        SetupEnvelopeModelMtx(pobj, vmtx, pmtx, rendermode);
        break;
    }
}

static void setupArrayDesc(HSD_VtxDescList* desc_list)
{
    HSD_VtxDescList* desc;

    if (prev_vtxdesclist_array != desc_list) {
        for (desc = desc_list; desc->attr != GX_VA_NULL; desc++) {
            if (desc->attr_type != GX_DIRECT) {
                GXSetArray(desc->attr, desc->vertex, desc->stride);
            }
        }
        prev_vtxdesclist_array = desc_list;
    }
}

static void setupVtxDesc(HSD_PObj* pobj)
{
    HSD_VtxDescList* desc;

    if (prev_vtxdesc != pobj->verts) {
        GXClearVtxDesc();
        for (desc = pobj->verts; desc->attr != GX_VA_NULL; desc++) {
            GXSetVtxDesc(desc->attr, desc->attr_type);
            switch (desc->attr) {
            case GX_VA_PNMTXIDX:
            case GX_VA_TEX0MTXIDX:
            case GX_VA_TEX1MTXIDX:
            case GX_VA_TEX2MTXIDX:
            case GX_VA_TEX3MTXIDX:
            case GX_VA_TEX4MTXIDX:
            case GX_VA_TEX5MTXIDX:
            case GX_VA_TEX6MTXIDX:
            case GX_VA_TEX7MTXIDX:
                break;
            default:
                GXSetVtxAttrFmt(0, desc->attr, desc->comp_cnt,
                                   desc->comp_type, desc->frac);
            }
        }
        prev_vtxdesc = pobj->verts;
    }
}

static void setupShapeAnimArrayDesc(HSD_VtxDescList* desc_list)
{
    HSD_VtxDescList* desc;
    s32 attr;

    for (desc = desc_list; (attr = desc->attr) != GX_VA_NULL; desc++) {
        if (desc->attr_type != GX_DIRECT) {
            switch (attr) {
            case GX_VA_POS:
            case GX_VA_NRM:
            case GX_VA_NBT:
                break;
            default:
                GXSetArray(desc->attr, desc->vertex, desc->stride);
            }
        }
    }
    prev_vtxdesclist_array = NULL;
}

static void setupShapeAnimVtxDesc(HSD_PObj* pobj)
{
    HSD_VtxDescList* desc;
    s32 attr;

    GXClearVtxDesc();
    for (desc = pobj->verts; (attr = desc->attr) != GX_VA_NULL; desc++) {
        switch (attr) {
        case GX_VA_NRM:
        case GX_VA_POS:
        case GX_VA_NBT:
            GXSetVtxDesc(desc->attr, GX_DIRECT);
            GXSetVtxAttrFmt(0, desc->attr, desc->comp_cnt, 4, 0);
            break;

        case GX_VA_PNMTXIDX:
        case GX_VA_TEX0MTXIDX:
        case GX_VA_TEX1MTXIDX:
        case GX_VA_TEX2MTXIDX:
        case GX_VA_TEX3MTXIDX:
        case GX_VA_TEX4MTXIDX:
        case GX_VA_TEX5MTXIDX:
        case GX_VA_TEX6MTXIDX:
        case GX_VA_TEX7MTXIDX:
            GXSetVtxDesc(desc->attr, desc->attr_type);
            break;

        default:
            GXSetVtxDesc(desc->attr, desc->attr_type);
            GXSetVtxAttrFmt(0, desc->attr, desc->comp_cnt,
                               desc->comp_type, desc->frac);
        }
    }
    prev_vtxdesc = NULL;
}

static void PObjDispSimplePrimitive(HSD_PObj* pobj, u32 rendermode)
{
    setupArrayDesc(pobj->verts);
    setupVtxDesc(pobj);

    GXCallDisplayList(pobj->display, pobj->n_display << 5);
}

static void PObjDispShapeAnim(HSD_PObj* pobj, u32 rendermode)
{
    setupShapeAnimArrayDesc(pobj->verts);
    setupShapeAnimVtxDesc(pobj);

    HSD_ASSERT(0x77D, pobj->u.shape_set);
    drawShapeAnim(pobj);
}

void HSD_PObjDisp(HSD_PObj* pobj, Mtx vmtx, Mtx pmtx, u32 rendermode)
{
    if (pobj->flags & 0x800) {
        return;
    }
    switch (pobj->flags & 0xC000) {
    case 0x0:
        HSD_StateSetCullMode(0);
        break;
    case 0x4000:
        HSD_StateSetCullMode(1);
        break;
    case 0x8000:
        HSD_StateSetCullMode(2);
        break;
    case 0xC000:
        return;
    }

    HSD_POBJ_METHOD(pobj)->setup_mtx(pobj, vmtx, pmtx, rendermode);
    if (pobj_type(pobj) == POBJ_SHAPEANIM) {
        PObjDispShapeAnim(pobj, rendermode);
    } else {
        PObjDispSimplePrimitive(pobj, rendermode);
    }
}

static void HSD_EnvelopeFree(HSD_Envelope* env)
{
    if (env != NULL) {
        hsdFreeMemPiece(env, sizeof(HSD_Envelope));
    }
}

static void HSD_EnvelopeListFree(HSD_SList* list)
{
    while (list) {
        HSD_Envelope* env = list->data;
        while (env) {
            HSD_Envelope* next = env->next;
            HSD_JObjUnrefThis(env->jobj);
            HSD_EnvelopeFree(env);
            env = next;
        }
        list = HSD_SListRemove(list);
    }
}

static void HSD_ShapeSetFree(HSD_ShapeSet* shape_set)
{
    if (!shape_set) {
        return;
    }
    hsdFreeMemPiece(shape_set, 0x20);
}

static void HSD_ShapeSetRemove(HSD_ShapeSet* shape_set)
{
    if (shape_set == NULL) {
        return;
    }

    if (shape_set->flags & 2) {
        HSD_Free(shape_set->blend.bp);
    }

    HSD_ShapeSetFree(shape_set);
}

static void PObjRelease(HSD_Class* o)
{
    HSD_PObj* pobj = (HSD_PObj*) o;

    if (pobj->aobj) {
        HSD_AObjRemove(pobj->aobj);
    }
    switch (pobj_type(pobj)) {
    case POBJ_SHAPEANIM:
        HSD_ShapeSetRemove(pobj->u.shape_set);
        break;
    case POBJ_ENVELOPE:
        HSD_EnvelopeListFree(pobj->u.envelope_list);
        break;
    case POBJ_SKIN:
        HSD_JObjUnrefThis(pobj->u.jobj);
        break;
    default:
        break;
    }
    HSD_CLASS_INFO(&hsdPObj)->head.parent->release(o);
}

static void PObjAmnesia(HSD_ClassInfo* info)
{
    if (info == HSD_CLASS_INFO(default_class)) {
        default_class = NULL;
    }
    if (info == HSD_CLASS_INFO(&hsdPObj)) {
        if (_HSD_MemCheckOwn(vertex_buffer)) {
            vertex_buffer = NULL;
            vertex_buffer_size = 0;
        }
        if (_HSD_MemCheckOwn(normal_buffer)) {
            normal_buffer = NULL;
            normal_buffer_size = 0;
        }
        prev_vtxdesclist_array = NULL;
        prev_vtxdesc = NULL;
    }
    HSD_CLASS_INFO(&hsdPObj)->head.parent->amnesia(info);
}

static void PObjInfoInit(void)
{
    hsdInitClassInfo(&hsdPObj.parent, &hsdClass, "sysdolphin_base_library", "hsd_pobj", 0x4C, 0x1C);
    hsdPObj.parent.release = (void*) PObjRelease;
    hsdPObj.parent.amnesia = PObjAmnesia;
    hsdPObj.disp = HSD_PObjDisp;
    hsdPObj.setup_mtx = PObjSetupMtx;
    hsdPObj.load = PObjLoad;
    hsdPObj.update = (HSD_ObjUpdateFunc) PObjUpdateFunc;
}
