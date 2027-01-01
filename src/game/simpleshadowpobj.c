#include "types.h"
#include "dolphin/gx.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/state.h"
#include "sysdolphin/baselib/class.h"
#include "sysdolphin/baselib/pobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/mobj.h"
#include "sysdolphin/baselib/objalloc.h"
#include "game/simpleshadow.h"
#include "game/cpdata.h"
#include "game/lbvector.h"

static HSD_VtxDescList* SimpleShadow_prev_vtxdesc;
static HSD_VtxDescList* SimpleShadow_prev_vtxdesclist_array;

void SimpleShadow_ResetVtxCache(void)
{
    SimpleShadow_prev_vtxdesclist_array = NULL;
    SimpleShadow_prev_vtxdesc = NULL;
}

/* the shadow PObj class's disp (SimpleShadow_PObjInfoInit): its class's setup_mtx (hsdPObj's), then the vertex arrays / descs (cached) and the
 * display list */
void SimpleShadow_PObjCallback(HSD_PObj* p, Mtx a, Mtx b, u32 c) {
    HSD_VtxDescList* v;
    HSD_VtxDescList* d;
    HSD_VtxDescList* w;
    if (SimpleShadow_IsPrimaryPass() == 1) {
        HSD_StateSetCullMode(2);
    } else {
        HSD_StateSetCullMode(1);
    }
    ((HSD_PObjInfo*)p->parent.class_info)->setup_mtx(p, a, b, c);
    d = p->verts;
    if (SimpleShadow_prev_vtxdesclist_array != d) {
        for (v = d; v->attr != 0xFF; v++) {
            if (v->attr_type != 1) {
                GXSetArray(v->attr, v->vertex, v->stride);
            }
        }
        SimpleShadow_prev_vtxdesclist_array = d;
    }
    if (SimpleShadow_prev_vtxdesc != p->verts) {
        GXClearVtxDesc();
        for (w = p->verts; w->attr != 0xFF; w++) {
            GXSetVtxDesc(w->attr, w->attr_type);
            if (w->attr >= 9 || w->attr < 0) {
                GXSetVtxAttrFmt(0, w->attr, w->comp_cnt, w->comp_type, w->frac);
            }
        }
        SimpleShadow_prev_vtxdesc = p->verts;
    }
    GXCallDisplayList(p->display, p->n_display << 5);
}

/* the simple shadow's PObj class: hsdPObj with its own disp (SimpleShadow_PObjCallback) */

HSD_PObjInfo SimpleShadow_PObjInfo = { SimpleShadow_PObjInfoInit };

void SimpleShadow_PObjInfoInit(void) {
    hsdInitClassInfo(&SimpleShadow_PObjInfo.parent, &hsdPObj.parent, "shadow pobj library", "shadow pobj", 0x4C, 0x1C);
    (&SimpleShadow_PObjInfo)->disp = SimpleShadow_PObjCallback;
}

void* SimpleShadow_CreateJoint(void* desc) {
    HSD_ClassInfo* jcls = HSD_MObjGetDefaultClass();
    struct HSD_PObjInfo* pcls = HSD_PObjGetCurrent();
    HSD_JObj* j;
    HSD_MObjSetDefaultClass(HSD_CLASS_INFO(&SimpleShadow_MObjInfo));
    HSD_PObjSetDefaultClass(&SimpleShadow_PObjInfo);
    j = HSD_JObjLoadJoint(desc);
    HSD_MObjSetDefaultClass(jcls);
    HSD_PObjSetDefaultClass(pcls);
    return j;
}

SimpleShadowPlanes simpleShadowPlanes;

void SimpleShadow_InitPlanes(void) {
    simpleShadowPlanes.n = 0;
    HSD_ObjAllocInit(&simpleShadowPlanes.pool, sizeof(SimpleShadowPlaneCache), 4);
}

static void normalize(Vec3* n) {
    if (PSVECMag(n) < 1e-05f) {
        n->z = n->y = n->x = 0.0f;
    } else {
        lbvector_NormalizeWithAxisFallback(n, n);
    }
}

static void addSeg(SimpleShadowPlane* s) {
    SimpleShadowPlanes* l = &simpleShadowPlanes;
    if (!(PSVECMag(&s->nrm) < 0.0001f)) {
        l->planes[l->n++] = *s;
    }
}

void SimpleShadow_BuildPlanes(u8* strip, Vec3* verts) {
    SimpleShadowPlane seg;
    u32 i;
    Vec3 tri[3];
    Vec3 n;
    s32 k;
    s32 flip;
    Vec3 t;
    u32 count = (strip[1] << 8) | strip[2];
    Vec3 a[2] = { { 0.5f, 0.0f, 0.0f }, { 0.46194f, -0.999999f, -0.191342f } }; /* the two seed planes' points ... */
    Vec3 b[2] = { { 0.0f, 1.0f, 0.0f }, { 0.0f, -1.0f, 0.0f } }; /* ... and normals */

    flip = 0;

    seg.pos = a[0];
    seg.nrm = b[0];
    addSeg(&seg);
    seg.pos = a[1];
    seg.nrm = b[1];
    addSeg(&seg);

    for (i = 0, k = 3; i < count - 2; k++, i++) {
        f32 e1x, e1y, e1z, e2x, e2y, e2z;
        tri[0].x = verts[strip[k]].x;
        tri[0].y = verts[strip[k]].y;
        tri[0].z = verts[strip[k]].z;
        tri[1].x = verts[strip[k + 1]].x;
        tri[1].y = verts[strip[k + 1]].y;
        tri[1].z = verts[strip[k + 1]].z;
        tri[2].x = verts[strip[k + 2]].x;
        tri[2].y = verts[strip[k + 2]].y;
        tri[2].z = verts[strip[k + 2]].z;
        e1x = tri[1].x - tri[0].x;
        e1y = tri[1].y - tri[0].y;
        e1z = tri[1].z - tri[0].z;
        e2x = tri[2].x - tri[0].x;
        e2y = tri[2].y - tri[0].y;
        e2z = tri[2].z - tri[0].z;
        t.x = e2y * e1z - e2z * e1y;
        t.y = e2z * e1x - e2x * e1z;
        t.z = e2x * e1y - e2y * e1x;
        n = t;
        normalize(&n);
        seg.nrm = n;
        seg.pos = tri[0];
        if (flip) {
            seg.nrm.x *= -1.0f;
            seg.nrm.y *= -1.0f;
            seg.nrm.z *= -1.0f;
        }
        flip = !flip;
        addSeg(&seg);
    }
}

SimpleShadowPlaneCache* SimpleShadow_AllocPlaneCache(void) {
    SimpleShadowPlanes* g = &simpleShadowPlanes;
    SimpleShadowPlaneCache* d = HSD_ObjAlloc(&g->pool);
    int i;
    d->valid = 0;
    d->n = simpleShadowPlanes.n;
    for (i = 0; i < g->n; i++) {
        d->planes[i] = simpleShadowPlanes.planes[i];
    }
    return d;
}

void SimpleShadow_FreePlaneCache(SimpleShadowPlaneCache* p) {
    SimpleShadowPlanes* base = &simpleShadowPlanes;
    if (p != NULL) {
        HSD_ObjFree(&base->pool, p);
    }
}

void SimpleShadow_RebuildPlaneCache(SimpleShadowPlaneCache* d, Mtx m) {
    SimpleShadowPlanes* g = &simpleShadowPlanes;
    int i;
    if (d->valid == 0) {
        d->n = g->n;
        for (i = 0; i < g->n; i++) {
            PSMTXMultVecSR(m, &simpleShadowPlanes.planes[i].nrm, &d->planes[i].nrm);
            lbvector_NormalizeWithAxisFallback(&d->planes[i].nrm, &d->planes[i].nrm);
            PSMTXMultVec(m, &simpleShadowPlanes.planes[i].pos, &d->planes[i].pos);
        }
    }
}

s32 SimpleShadow_IsPointInsidePlanes(SimpleShadowPlaneCache* h, Vec3* v)
{
    s32 i;
    s32 n = h->n;
    for (i = 0; i < n; i++) {
        f32 dx = v->x - h->planes[i].pos.x;
        f32 dy = v->y - h->planes[i].pos.y;
        f32 dz = v->z - h->planes[i].pos.z;
        if (dx * h->planes[i].nrm.x + dy * h->planes[i].nrm.y + dz * h->planes[i].nrm.z > 0.0f) {
            return 0;
        }
    }
    return 1;
}
