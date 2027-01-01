#include "types.h"
#include "game/grdispbbox.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "dolphin/mtx.h"
#include "game/mpcoll.h"
#include "game/grparts.h"
#include "sysdolphin/baselib/memory.h"
#include "sysdolphin/baselib/cobj.h"
#include "game/lbcamera.h"
#include "game/cmlib.h"
#include "sysdolphin/baselib/dobj.h"
#include <sysdolphin/baselib/jobj.h>
#include "game/grnullpos.h"

typedef struct GrNullPosCornerSelect {
    s32 x, y, z;
} GrNullPosCornerSelect;

extern GrNullPosCornerSelect grnullpos_bounds_corner_select_table[8];

static inline void getCorner(Vec3* v, GrDispBBoxPart* src, GrNullPosCornerSelect* sel)
{
    v->x = sel->x == 0 ? src->min.x : src->max.x;
    v->y = sel->y == 0 ? src->min.y : src->max.y;
    v->z = sel->z == 0 ? src->min.z : src->max.z;
}

void grdispbbox_UpdateJobjBoundsRecord(GrDispBBoxPartRec* box, GrDispBBoxPart* src)
{
    f32 (*m)[4];
    Vec3 v;
    Vec3 d;
    s32 i;

    m = HSD_JObjGetMtxPtr(box->jobj);
    getCorner(&v, src, &grnullpos_bounds_corner_select_table[0]);
    PSMTXMultVec(m, &v, &box->min);
    box->max = box->min;
    for (i = 1; i < 8; i++) {
        getCorner(&v, src, &grnullpos_bounds_corner_select_table[i]);
        PSMTXMultVec(m, &v, &v);
        mpresponse_ExpandAabbWithPoint(&box->min, &box->max, &v);
    }
    d.x = box->max.x - box->min.x;
    d.y = box->max.y - box->min.y;
    d.z = box->max.z - box->min.z;
    d.x *= 0.5f;
    d.y *= 0.5f;
    d.z *= 0.5f;
    box->center.x = box->min.x + d.x;
    box->center.y = box->min.y + d.y;
    box->center.z = box->min.z + d.z;
    box->radius = PSVECMag(&d);
}

static inline void updateBox(GrDispBBoxPartRec* box, GrDispBBoxPart* src)
{
    f32 (*m)[4];
    Vec3 d;
    Vec3 v;
    s32 i;

    m = HSD_JObjGetMtxPtr(box->jobj);
    getCorner(&v, src, &grnullpos_bounds_corner_select_table[0]);
    PSMTXMultVec(m, &v, &box->min);
    box->max = box->min;
    for (i = 1; i < 8; i++) {
        getCorner(&v, src, (GrNullPosCornerSelect*)((u8*)grnullpos_bounds_corner_select_table + i * sizeof(GrNullPosCornerSelect)));
        PSMTXMultVec(m, &v, &v);
        mpresponse_ExpandAabbWithPoint(&box->min, &box->max, &v);
    }
    d.x = box->max.x - box->min.x;
    d.y = box->max.y - box->min.y;
    d.z = box->max.z - box->min.z;
    d.x *= 0.5f;
    d.y *= 0.5f;
    d.z *= 0.5f;
    box->center.x = box->min.x + d.x;
    box->center.y = box->min.y + d.y;
    box->center.z = box->min.z + d.z;
    box->radius = PSVECMag(&d);
}

void grdispbbox_UpdateJobjBoundsRecordArray(GrDispBBox* obj)
{
    GrDispBBoxData* hdr;
    s32 i;
    GrDispBBoxPart* src;
    GrDispBBoxPartRec* box;
    hdr = obj->data;
    if (hdr == NULL || !obj->var_update_on) {
        return;
    }
    for (i = 0; i < hdr->partNum; i++) {
        src = &hdr->parts[i];
        box = &obj->parts[i];
        updateBox(box, src);
    }
}

/* scale a GrDispBBoxData's group and box bounds (the parts keep theirs) */
void grdispbbox_ScaleBoundingBoxes(GrDispBBoxData* s, f32 scale) {
    s32 i;
    for (i = 0; i < s->groupNum; i++) {
        GrDispBBoxGroup* p = &s->groups[i];
        p->min.x *= scale;
        p->min.y *= scale;
        p->min.z *= scale;
        p->max.x *= scale;
        p->max.y *= scale;
        p->max.z *= scale;
    }
    for (i = 0; i < s->boxNum; i++) {
        GrDispBBoxBox* p = &s->boxes[i];
        p->min.x *= scale;
        p->min.y *= scale;
        p->min.z *= scale;
        p->max.x *= scale;
        p->max.y *= scale;
        p->max.z *= scale;
    }
}

void grdispbbox_Clear(GrDispBBox* p) {
    p->data = NULL;
    p->parts = NULL;
    p->boxes = NULL;
}

GrNullPosCornerSelect grnullpos_bounds_corner_select_table[8] = { {0, 0, 1}, {1, 0, 1}, {0, 0, 0}, {1, 0, 0}, {0, 1, 1}, {1, 1, 1}, {0, 1, 0}, {1, 1, 0} };

static inline void initBox(GrDispBBoxBoxRec* ob, GrDispBBoxBox* ib)
{
    Vec3 d;

    d.x = ib->max.x - ib->min.x;
    d.y = ib->max.y - ib->min.y;
    d.z = ib->max.z - ib->min.z;
    d.x *= 0.5f;
    d.y *= 0.5f;
    d.z *= 0.5f;
    ob->center.x = ib->min.x + d.x;
    ob->center.y = ib->min.y + d.y;
    ob->center.z = ib->min.z + d.z;
    ob->radius = PSVECMag(&d);
    ob->always = ob->in_part = 0;
}

void grdispbbox_InitRuntimeRecords(GrDispBBox* ctx, GrDispBBoxData* dispBBoxData, GrPartsAll* partsAll, f32 scale)
{
    GrDispBBoxBox* ib;
    s32 m;
    s32 i;
    GrDispBBoxBoxRec* ob;
    GrDispBBoxPart* ip;
    GrDispBBoxPartRec* op;

    ctx->data = dispBBoxData;
    if (dispBBoxData == NULL) {
        __assert("grdispbbox.c", 0xAB, "dispBBoxData");
    }
    ctx->boxes = HSD_Alloc(dispBBoxData->boxNum * sizeof(GrDispBBoxBoxRec));
    for (i = 0; i < dispBBoxData->boxNum; i++) {
        ib = &dispBBoxData->boxes[i];
        ob = &ctx->boxes[i];
        initBox(ob, ib);
    }
    ctx->parts = HSD_Alloc(dispBBoxData->partNum * sizeof(GrDispBBoxPartRec));
    for (i = 0; i < dispBBoxData->partNum; i++) {
        ip = &dispBBoxData->parts[i];
        op = &ctx->parts[i];
        op->jobj = partsAll->parts[ip->jointIndex].jobj;
        updateBox(op, ip);
        for (m = 0; m < ip->dobjNum; m++) {
            ctx->boxes[ip->dobjs[m]].in_part = 1;
        }
    }
    ctx->var_update_on = 1;
    for (m = 0; m < dispBBoxData->alwaysNum; m++) {
        ctx->boxes[dispBBoxData->alwaysDobjs[m]].always = 1;
    }
}

void grdispbbox_SetUpdateEnabled(GrDispBBox* p, s32 v) {
    p->var_update_on = v;
}

void grdispbbox_FreeParts(GrDispBBox* p) {
    if (p->data != NULL && p->parts != NULL) {
        HSD_Free(p->parts);
    }
}

void grdispbbox_CaptureCameraState(HSD_CObj* cobj, GrDispBBoxCameraState* out) {
    if (HSD_CObjGetProjectionType(cobj) == 1) {
        lbcamera_GetFrustum(cobj, &out->frustum);
        HSD_CObjGetEyeVector(cobj, &out->eye_vec);
        HSD_CObjGetEyePosition(cobj, &out->eye_pos);
        out->focal_length = camCalcFocalLength(cobj);
    }
}

void grdispbbox_HideDisplayHandles(struct HSD_DObj** arr, s32 n) {
    s32 i;
    for (i = 0; i < n; i++) {
        HSD_DObjSetFlags(arr[i], 1);
    }
}

/* True when the bounding sphere (c, r) is big enough on screen to draw; force skips the test. */
static inline s32 isVis(HSD_CObj* cobj, Vec3* c, GrDispBBoxCameraState* view, f32 r, u8 force)
{
    s32 vis;
    f32 sc = view->focal_length;
    vis = 0;
    if (force || camCalcProjectedHeight(cobj, c, &view->eye_vec, &view->eye_pos, r, sc) >= 10.0f) {
        vis = 1;
    }
    return vis;
}

/* The same test returned as a value: the || result is a backend temp, numbered after the loop IVs. */
static inline s32 isVisPart(HSD_CObj* cobj, Vec3* c, GrDispBBoxCameraState* view, f32 r, u8 force)
{
    f32 sc = view->focal_length;
    return force || camCalcProjectedHeight(cobj, c, &view->eye_vec, &view->eye_pos, r, sc) >= 10.0f;
}

static inline void showBox(HSD_CObj* cobj, GrDispBBoxCameraState* view, HSD_DObj** dobjs, u8 force, s32 j, GrDispBBoxGroup* g, GrDispBBoxBoxRec* e)
{
    if (isVis(cobj, &e->center, view, e->radius, force)) {
        HSD_DObjClearFlags(dobjs[g->dobjs[j]], 1);
    }
}

void grdispbbox_EnableVisibleModelParts(GrDispBBox* ctx, HSD_CObj* cobj, GrDispBBoxCameraState* view, HSD_DObj** dobjs, u8 force)
{
    GrDispBBoxData* m = ctx->data;
    s32 i;
    s32 j;
    s32 vis;

    if (m == NULL) {
        return;
    }
    if (HSD_CObjGetProjectionType(cobj) != 1) {
        __assert("grdispbbox.c", 0x170, "HSD_CObjGetProjectionType(cobj) == COBJ_PROJECTION_PERSPECTIVE");
    }
    for (i = 0; i < m->groupNum; i++) {
        GrDispBBoxGroup* g = &m->groups[i];
        if (lbcamera_IsBoxVisible(&view->frustum, &g->min, &g->max) != 0) {
            for (j = 0; j < g->dobjNum; j++) {
                showBox(cobj, view, dobjs, force, j, g, &ctx->boxes[g->dobjs[j]]);
            }
        }
    }
    for (i = 0; i < m->partNum; i++) {
        GrDispBBoxPart* l = &m->parts[i];
        GrDispBBoxPartRec* q = &ctx->parts[i];
        vis = isVisPart(cobj, &q->center, view, q->radius, force);
        if (vis && lbcamera_IsBoxVisible(&view->frustum, &q->min, &q->max) != 0) {
            for (j = 0; j < l->dobjNum; j++) {
                HSD_DObjClearFlags(dobjs[l->dobjs[j]], 1);
            }
        }
    }
    for (i = 0; i < m->alwaysNum; i++) {
        HSD_DObjClearFlags(dobjs[m->alwaysDobjs[i]], 1);
    }
}
