#include "types.h"
#include "sysdolphin/baselib/debug.h"
#include "game/mpcoll.h"
#include "dolphin/mtx.h"
#include "game/lbkdcoll.h"
#include "msl/runtime.h"
#include "game/grfog.h"
#include "game/grglobal.h"
#include "game/lbkdtree.h"
#include "game/grcommon.h"
#include "game/lbvector.h"
#include "dolphin/mtxtypes.h"
#include "msl/math_inline.h"
#include "game/grrough.h"

void mpClearSphereRoughCheckHits(MpColl* mcp) {
    MpCollSphere* in = mpCollGetSphere(mcp);
    if (mpCollChkRoughChk(mcp, Mp_CollKind_All)) {
        in->rough[0].id = -1;
        in->rough[1].id = -1;
        in->rough[2].id = -1;
    }
}

static inline s32 boxOverlap(MpCollAabb* a, MpCollAabb* b) {
    f32 d;
    d = a->center.x - b->center.x;
    if (d < 0.0f) d = -d;
    if (d <= 0.01f + (a->extents.x + b->extents.x)) {
        d = a->center.y - b->center.y;
        if (d < 0.0f) d = -d;
        if (d <= 0.01f + (a->extents.y + b->extents.y)) {
            d = a->center.z - b->center.z;
            if (d < 0.0f) d = -d;
            if (d <= 0.01f + (a->extents.z + b->extents.z)) {
                return 1;
            }
        }
    }
    return 0;
}

/* One-expression inlines; kdOk keeps the search result in kdNext's own temporary. Both only affect the register use. */
static inline s32 faceKind(GrColl* c, GrCollRough* e) { return e->face - c->face; }
static inline s32 nearFace(GrColl* c, s32 j) { return c->moveRough[j] - c->rough; }
static inline s32 kdOk(s32* dst, s32 v) { *dst = v; return v != -1; }
static inline LbKdtree* getTree(void) { return grGlobalP->tree; }
static inline LbKdColl* getQuery(void) { return mpcollKdColl; }

static inline s32 testFace(GrColl* c, s32 idx, MpCollAabb* box, Vec3* p) {
    GrCollRough* e = &c->rough[idx];
    f32 r = var_grRoughHeights[grrough_GetGroundType(c, idx)];
    s32 k = faceKind(c, e);
    Vec3 ob;
    MpCollAabb b2;
    f32 oa;
    Vec3 end;
    if (!boxOverlap(&e->aabb, box)) {
        return 0;
    }
    end.x = var_grRoughDown.x * r + p->x;
    end.y = var_grRoughDown.y * r + p->y;
    end.z = var_grRoughDown.z * r + p->z;
    mpresponse_BuildSegmentAabbCenterExtents(p, &end, &b2);
    return grTestRayVsFace(p, &var_grRoughDown, &b2, c, k, 1, 0, &oa, &ob, r);
}

void mpUpdateSphereRoughCheckHits(MpColl* o, GrColl* c, Vec3* pos, Vec3* ofs, s32 flags) {
    MpCollSphere* in;
    LbKdtree* tree;
    LbKdColl* query;
    s32 i;
    Vec3 p0;
    Vec3 p;
    Vec3 sum;
    MpCollAabb box;
    Mtx mA;
    Mtx mB;
    s32 j;
    s32 id;

    in = mpCollGetSphere(o);
    tree = getTree();
    query = getQuery();
    if (mpCollChkRoughChk(o, flags)) {
        mpBuildBasisMtx(pos, &in->prev.a, &in->prev.b, mA);
        sum.x = pos->x + ofs->x;
        sum.y = pos->y + ofs->y;
        sum.z = pos->z + ofs->z;
        mpBuildBasisMtx(&sum, &in->cur.a, &in->cur.b, mB);
        for (i = 0; i < 3; i++) {
            if (in->rough[i].id != -1) {
                continue;
            }
            PSMTXMultVec(mA, &in->rough[i].pos, &p0);
            PSMTXMultVec(mB, &in->rough[i].pos, &p);
            mpresponse_BuildSegmentAabbCenterExtents(&p0, &p, &box);
            for (j = 0; j < c->move_rough_num; j++) {
                id = nearFace(c, j);
                if (testFace(c, id, &box, &p)) {
                    in->rough[i].id = id;
                }
            }
            lbKdCollReset(query, tree);
            while (kdOk(&id, lbKdCollGetNextObjId(query, tree, 2))) {
                if (testFace(c, id, &box, &p)) {
                    in->rough[i].id = id;
                }
            }
        }
    }
}

static inline f32 pdist(Vec3* n, Vec3* q, Vec3* o)
{
    return n->x * (q->x - o->x) + n->y * (q->y - o->y) + n->z * (q->z - o->z);
}
static inline f32 dot3(Vec3* n, f32 dx, f32 dy, f32 dz)
{
    return n->x * dx + n->y * dy + n->z * dz;
}

static void mpairflow_ApplyZoneAirflowRamp(GrGlobal* gp, GrColl* coll, Vec3* pos, s32 zoneId, Vec3* out)
{
    GrAirZoneParam* param = coll->zone[zoneId].airflow;
    GrAirZone* zone = &gp->airflowAll.zone[param->idx];
    Vec3* a = NULL;
    Vec3* b = NULL;
    Vec3 v = { 0.0f, 0.0f, 0.0f };
    s32 i;
    f32 sy;
    f32 d;
    f32 e;
    f32 sx;
    f32 t;
    f32 dx;
    f32 dy;
    f32 dz;

    if (zone->zoneId != zoneId) {
        __assert("mpairflow.c", 0x39, "zone->zoneId == zoneId");
    }
    for (i = 0; a == NULL || b == NULL; i++) {
        if (coll->zone[zoneId].face[i].kind == 0x0200000B) {
            lbvector_NormalizeWithAxisFallback(&coll->zone[zoneId].face[i].normal, &v);
            v.x *= -1.0f;
            v.y *= -1.0f;
            v.z *= -1.0f;
            a = coll->zone[zoneId].face[i].vtx[0];
        } else if (coll->zone[zoneId].face[i].kind == 0x0400000B) {
            b = coll->zone[zoneId].face[i].vtx[0];
        }
    }
    d = dot3(&v, dx = pos->x - a->x, dy = pos->y - a->y, dz = pos->z - a->z);
    e = pdist(&v, b, a);
    if (zone->next != zone->cur) {
        sx = (zone->timer * (param->steps[zone->next].a - param->steps[zone->cur].a)) / param->steps[zone->cur].time;
        sx += param->steps[zone->cur].a;
        sy = (zone->timer * (param->steps[zone->next].b - param->steps[zone->cur].b)) / param->steps[zone->cur].time;
        sy += param->steps[zone->cur].b;
    } else {
        sx = param->steps[zone->cur].a;
        sy = param->steps[zone->cur].b;
    }
    t = sx + (d * (sy - sx)) / e;
    v.x *= t;
    v.y *= t;
    v.z *= t;
    out->x = v.x + out->x;
    out->y = v.y + out->y;
    out->z = v.z + out->z;
}

static void mpairflow_ApplyZoneFaceAirflow(GrGlobal* gp, GrColl* coll, MpColl* mcp, MpCollFaceContact* zoneFaceResult, Vec3* out)
{
    Vec3 v;
    f32 sx;
    f32 sy;
    GrAirZoneParam* param;
    GrAirZone* zone;
#define FACE (coll->zone[zoneFaceResult->zoneId].face[zoneFaceResult->face])

    if (FACE.kind == 0x0200000B) {
        lbvector_NormalizeWithAxisFallback(&FACE.normal, &v);
        v.x *= -1.0f;
        v.y *= -1.0f;
        v.z *= -1.0f;
    } else if (FACE.kind == 0x0400000B) {
        lbvector_NormalizeWithAxisFallback(&FACE.normal, &v);
    } else {
        mpairflow_ApplyZoneAirflowRamp(gp, coll, &zoneFaceResult->pos, zoneFaceResult->zoneId, out);
        return;
    }

    param = coll->zone[zoneFaceResult->zoneId].airflow;
    zone = &gp->airflowAll.zone[param->idx];
    if (zone->zoneId != zoneFaceResult->zoneId) {
        __assert("mpairflow.c", 0x8C, "zone->zoneId == zoneFaceResult->zoneId");
    }
    if (zone->next != zone->cur) {
        sx = (zone->timer * (param->steps[zone->next].a - param->steps[zone->cur].a)) / param->steps[zone->cur].time;
        sx += param->steps[zone->cur].a;
        sy = (zone->timer * (param->steps[zone->next].b - param->steps[zone->cur].b)) / param->steps[zone->cur].time;
        sy += param->steps[zone->cur].b;
    }
    if (fabs(sx) > fabs(sy)) {
        v.x *= sx;
        v.y *= sx;
        v.z *= sx;
    } else {
        v.x *= sy;
        v.y *= sy;
        v.z *= sy;
    }
    out->x = v.x + out->x;
    out->y = v.y + out->y;
    out->z = v.z + out->z;
}

#define ZONE_KIND(gr, z, s) grGetKindCZK((gr)->zone[z].face[s].kind)

static inline s32 AddUsedZoneId(s32* list, s32 id)
{
    s32* p = list;
    s32 i = 0;
    s32 v;

    while ((v = *p) != -1) {
        if (id == v) {
            return 0;
        }
        p++;
        i++;
    }
    list[i] = id;
    return 1;
}

static inline MpCollContacts* getContacts(MpColl* w) { return &w->contacts; }

void mpairflow_AccumulateReportZoneAirflow(GrGlobal* gp, GrColl* gr, MpColl* w, Vec3* out)
{
    s32 usedZoneId[11];
    MpCollContacts* list = getContacts(w);
    s32 i;
    s32 j;
    s32* q;
    s32 usedZoneIdNum;
    int k;

    for (k = 0; k < 11; k++) {
        usedZoneId[k] = -1;
    }
    for (i = 0; i < list->zoneResultNum; i++) {
        if (ZONE_KIND(gr, list->zones[i], 0) == 0xB) {
            if (AddUsedZoneId(usedZoneId, list->zones[i])) {
                mpairflow_ApplyZoneAirflowRamp(gp, gr, &w->pos, list->zones[i], out);
            }
        }
    }
    for (j = 0; j < list->zoneFaceResultNum; j++) {
        if (ZONE_KIND(gr, list->faces[j].zoneId, list->faces[j].face) == 0xB) {
            if (AddUsedZoneId(usedZoneId, list->faces[j].zoneId)) {
                mpairflow_ApplyZoneFaceAirflow(gp, gr, w, &list->faces[j], out);
            }
        }
    }
    q = usedZoneId; usedZoneIdNum = 0; while (*q != -1) { usedZoneIdNum++; q++; }
    if (!(usedZoneIdNum < 11)) {
        __assert("mpairflow.c", 0xD8, "usedZoneIdNum < GrAirZone_Num + 1");
    }
}

