#include "types.h"
#include "dolphin/os/OSError.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/lbvector.h"
#include "game/grglobal.h"
#include "game/mpcoll.h"
#include "game/grairglider.h"
#include "game/grzonecover.h"
#include "game/grcolltypes.h"
#include "game/grcoll.h"

/* per zone kind (grGetKindCZK(face[0].kind)): build = called when the zone is built, update = after each world-transform
 * update */
typedef struct FnEnt {
    void (*build)(GrColl*, s32);
    void (*update)(GrColl*, s32);
} FnEnt;

FnEnt grZoneKindFuncTable[36] = {
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {grAreaLight_CreateZone, grAreaLight_UpdateZone},
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL}
};

void grzone_BuildZoneFromZjoint(GrColl* gcp, GrColl* total, GrColl* dst, GrCollDesc* desc, GrPartsAll* partsAll, s32 idx)
{
    s32 cnt[6];
    GrCollZone* z;
    Vec3* vtx;
    GrCollDescZoneFace* tris;
    GrCollDescZone* zjoint_data;
    s32 i;
    s32 polyIndex;
    s32 f;
    Vec3* other;
    void (*fn)(GrColl*, s32);

    zjoint_data = &desc->zone[idx];
    vtx = dst->zvtx;
    tris = desc->zoneFace;
    z = &dst->zone[idx];
    z->jobj = partsAll->parts[zjoint_data->part].jobj;
    if (zjoint_data->vtx_num != GrCollZone_VtxNum) {
        __assert("grzone.c", 0x56, "zjoint_data->vtx_num == GrCollZone_VtxNum");
    }
    z->vtx = &vtx[zjoint_data->vtxStart];
    if (zjoint_data->face_num != GrCollZone_TriNum) {
        __assert("grzone.c", 0x5A, "zjoint_data->face_num == GrCollZone_TriNum");
    }
    cnt[0] = 0;
    cnt[1] = 0;
    cnt[2] = 0;
    cnt[3] = 0;
    cnt[4] = 0;
    cnt[5] = 0;
    for (i = 0; i < 12; i++) {
        s32 ok;
        f = zjoint_data->faceStart + i;
        polyIndex = tris[f].face;
        ok = 0;
        if (polyIndex >= 0 && polyIndex < GrCollZone_FaceNum) {
            ok = 1;
        }
        if (!ok) {
            __assert("grzone.c", 0x70, "0 <= polyIndex && polyIndex < GrCollZone_FaceNum");
        }
        cnt[polyIndex]++;
        if (cnt[polyIndex] == 1) {
            z->face[polyIndex].vtx[0] = &vtx[tris[f].vtx[0]];
            z->face[polyIndex].vtx[1] = &vtx[tris[f].vtx[1]];
            z->face[polyIndex].vtx[2] = &vtx[tris[f].vtx[2]];
            z->face[polyIndex].kind = tris[f].kind;
            z->face[polyIndex].flags = tris[f].flags;
        } else if (cnt[polyIndex] == 2) {
            s32 found;
            s32 n = 0;
            s32 j;
            for (j = 0; j < 3; j++) {
                s32 m;
                found = 0;
                for (m = 0; m < 3; m++) {
                    if (z->face[polyIndex].vtx[m] == &vtx[tris[f].vtx[j]]) {
                        found = 1;
                        n += m;
                    }
                }
                if (!found) {
                    other = &vtx[tris[f].vtx[j]];
                }
            }
            if (n == 1) {
                z->face[polyIndex].vtx[3] = z->face[polyIndex].vtx[2];
                z->face[polyIndex].vtx[2] = z->face[polyIndex].vtx[1];
                z->face[polyIndex].vtx[1] = other;
            } else if (n == 2) {
                z->face[polyIndex].vtx[3] = z->face[polyIndex].vtx[2];
                z->face[polyIndex].vtx[2] = z->face[polyIndex].vtx[1];
                z->face[polyIndex].vtx[1] = z->face[polyIndex].vtx[0];
                z->face[polyIndex].vtx[0] = other;
            } else if (n == 3) {
                z->face[polyIndex].vtx[3] = z->face[polyIndex].vtx[2];
                z->face[polyIndex].vtx[2] = other;
            } else {
                __assert("grzone.c", 0xA2, "0");
            }
        } else {
            __assert("grzone.c", 0xA5, "0");
        }
    }
    if (zjoint_data->zone_idx == -1) {
        z->zone_idx = NULL;
    } else {
        z->zone_idx = &dst->zone[zjoint_data->zone_idx];
    }
    z->voidPtr = zjoint_data->voidPtr;
    dst->zone[idx].enabled = 1;
    if ((z->face[0].flags & 0x20) == 0x20) {
        if (gcp->move_zone_num > total->move_zone_num) {
            OSReport("gcp %d: total %d\n", gcp->move_zone_num, total->move_zone_num);
            __assert("grzone.c", 0xBA, "gcp->move_zone_num <= total->move_zone_num");
        }
        dst->moveZone[dst->move_zone_num] = &dst->zone[idx];
        dst->move_zone_num++;
        gcp->move_zone_num++;
    }
    fn = grZoneKindFuncTable[grGetKindCZK(dst->zone[idx].face[0].kind)].build;
    if (fn != NULL) {
        fn(dst, idx);
    }
}

void grzone_UpdateZoneWorldTransform(GrColl* obj, GrCollDesc* src, s32 idx)
{
    Vec3 v;
    f32 scale[3];
    Vec3 min;
    Vec3 max;
    GrCollZone* e;
    Vec3* dverts;
    Vec3* sverts;
    GrCollDescZone* m;
    f32 (*mtx)[4];
    f32* s;
    int i;
    s32 ok;
    void (*fn)(GrColl*, s32);

    dverts = obj->zvtx;
    e = &obj->zone[idx];
    sverts = src->zvtx;
    m = &src->zone[idx];
    mtx = HSD_JObjGetMtxPtr(e->jobj);
    i = 0;
    while (i < 8)  {
        PSMTXMultVec ( mtx , & sverts [ m -> vtxStart + i ] , & dverts [ i + m -> vtxStart ] ) ;
    i++;
    }
    for (i = 0; i < 6; i++) {
        if (mpCalcTriangleNormal(e->face[i].vtx[0], e->face[i].vtx[1], e->face[i].vtx[2], &e->face[i].normal) == 0) {
            __assert("grzone.c", 0xEC, "bool");
        }
    }
    PSMTXConcat(mtx, m->mtx, e->mtx);
    for (i = 0; i < 3; i++) {
        v.x = e->mtx[0][i];
        v.y = e->mtx[1][i];
        v.z = e->mtx[2][i];
        if (v.x >= 1e-05f || v.x <= -1e-05f ||
            v.y >= 1e-05f || v.y <= -1e-05f ||
            v.z >= 1e-05f || v.z <= -1e-05f) {
            ok = 0;
        } else {
            ok = 1;
        }
        if ( ok == 0 )   {
            scale[i] = lbvector_NormalizeWithAxisFallback(&v, &v);
        } else {
            scale[i] = 0.0f;
        }
        e->mtx[0][i] = v.x;
        e->mtx[1][i] = v.y;
        e->mtx[2][i] = v.z;
    }
    e->scale.x = scale[0];
    e->scale.y = scale[1];
    e->scale.z = scale[2];
    max = min = e->vtx[0];
    i = 1;
    while ( 8 > i )   {
        mpresponse_ExpandAabbWithPoint(&min, &max, &e->vtx[i]);
    i++;
    src = src;
    }
    mpresponse_BuildAabbCenterExtents(&e->aabb, &min, &max);
    fn = grZoneKindFuncTable[grGetKindCZK(obj->zone[idx].face[0].kind)].update;
    if (fn != NULL) fn(obj, idx);
}

static inline Vec3* getPt(GrColl* g, s32 b, s32 f, s32 k)
{
    return g->zone[b].face[f].vtx[k];
}

void grzone_GetFaceEdgeVertices(GrColl* g, s32 b, s32 f, s32 i, Vec3* lo, Vec3* hi)
{
    Vec3* p0 = getPt(g, b, f, i);
    Vec3* p1 = getPt(g, b, f, i == 3 ? 0 : i + 1);
    Vec3* a;
    Vec3* c;

    a = p0;
    c = p1;
    if (p0 > p1) {
        a = p1;
        c = p0;
    }
    *lo = *a;
    *hi = *c;
}

void grcoll_GetZoneFaceCenter(GrColl* g, s32 b, s32 f, Vec3* out) {
    Vec3* n;
    f32 d;
    grcoll_GetZoneTranslate(g, b, out);
    n = &g->zone[b].face[f].normal;
    d = -mpcollreport_SignedPlaneDistance(out, g->zone[b].face[f].vtx[0], n);
    out->x = n->x * d + out->x;
    out->y = n->y * d + out->y;
    out->z = n->z * d + out->z;
}

s32 grzone_FindZoneByType(GrColl* g, s32 id) {
    s32 i;
    for (i = 0; i < g->zone_num; i++) {
        if (id == grGetKindCZK(g->zone[i].face[0].kind)) {
            return i;
        }
    }
    return -1;
}

void grzone_SetAllZonesEnabled(GrColl* g, s32 flag) {
    s32 i;
    for (i = 0; i < g->zone_num; i++) {
        g->zone[i].enabled = (u8)flag;
    }
}
