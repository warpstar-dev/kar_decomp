#include "types.h"
#include "game/lbkdtree.h"
#include "sysdolphin/baselib/debug.h"
#include "game/grglobal.h"
#include "game/grrangespline.h"
#include "game/grcommon.h"
#include "dolphin/mtxtypes.h"
#include "game/lbvector.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/memory.h"
#include "sysdolphin/baselib/objalloc.h"
#include "game/lbspline.h"
#include "sysdolphin/baselib/spline.h"
#include "game/grzonecover.h"
#include "game/lbkdcoll.h"
#include "game/mpcoll.h"
#include "dolphin/os/OSError.h"
#include "msl/math_ppc.h"

f32 grRangeSearchLevel[6] = { 10.0f, 30.0f, 50.0f, 100.0f, 150.0f, 200.0f };

u16* grrangespline_GetCtpointPairTableEntry(u16* p, s32 rangeCtPoint0, s32 rangeCtPoint1) {
    s32 h;
    s32 t;

    if (rangeCtPoint0 >= rangeCtPoint1) {
        __assert("grrangespline.c", 0x43, "rangeCtPoint0 < rangeCtPoint1");
    }
    if (rangeCtPoint1 != 1) {
        if (rangeCtPoint1 - 1 == 0) {
            t = 1;
        } else {
            h = (rangeCtPoint1 - 1) / 2;
            if ((rangeCtPoint1 - 1) % 2) {
                t = h + 1 + rangeCtPoint1 * h;
            } else {
                t = rangeCtPoint1 * h;
            }
        }
        return &p[rangeCtPoint0 + t];
    }
    return &p[rangeCtPoint0];
}

void grrangespline_BuildMidlines(GrGlobal* obj)
{
    GrRangeData* list = obj->range.data;
    s32 i;
    Vec3 p1;
    f32 t;
    Vec3 p0;
    Vec3 d;
    s32 j;
    HSD_Spline* first;
    GrRangeSpline* w;
    HSD_Spline* spl;

    obj->range.midlines = HSD_Alloc(list->pairNum * sizeof(GrRangeSpline));
    for (i = 0; i < list->pairNum; i++) {
        w = &obj->range.midlines[i];
        w->spline.type = 0;
        w->spline.tension = 0.0f;
        first = grInlGetLeftRangeSpline(obj, i);
        spl = first;
        w->spline.numcv = first->numcv;
        if (grInlGetRightRangeSpline(obj, i)->numcv > first->numcv) {
            first = grInlGetRightRangeSpline(obj, i);
            spl = first;
            w->spline.numcv = first->numcv;
        }
        w->spline.cv = HSD_Alloc(spl->numcv * sizeof(Vec3));
        for (j = 0; j < spl->numcv; j++) {
            t = spl->segLength[j];
            splArcLengthPoint(&p1, grInlGetRightRangeSpline(obj, i), t);
            splArcLengthPoint(&p0, grInlGetLeftRangeSpline(obj, i), t);
            lbvector_Lerp(&p1, &p0, &w->spline.cv[j], 0.5f);
        }
        w->spline.totalLength = 0.0f;
        w->spline.segLength = HSD_Alloc(spl->numcv * sizeof(f32));
        for (j = 0; j < spl->numcv - 1; j++) {
            Vec3* a = &w->spline.cv[j];
            Vec3* b = &w->spline.cv[j + 1];
            d.x = b->x - a->x;
            d.y = b->y - a->y;
            d.z = b->z - a->z;
            w->spline.segLength[j] = w->spline.totalLength;
            w->spline.totalLength += PSVECMag(&d);
        }
        w->spline.segLength[spl->numcv - 1] = w->spline.totalLength;
        for (j = 0; j < spl->numcv; j++) {
            w->spline.segLength[j] /= w->spline.totalLength;
        }
        w->spline.segPoly = 0;
        obj->range.midlines[i].enabled = 1;
    }
}

void grrangespline_InitConnectionRecord(GrRangeConnect* p, s32 idx, GrRangeCtPoint* ct, f32 local_param, GrRangeConnect* next)
{
    p->spl_id = idx;
    p->local_param = local_param;
    p->other_ct = ct;
    p->other_end = next;
}

GrRangeConnect* grrangespline_AddCtpointConnection(GrRangeCtPoint* ctp, s32 idx, GrRangeCtPoint* ct, GrRangeConnect* next, f32 t)
{
    GrRangeConnect* p;

    if (ctp->connect_num >= Gr_RangeConnect_Max) {
        __assert("grrangespline.c", 0xB2, "ctp->connect_num < Gr_RangeConnect_Max");
    }
    p = HSD_ObjAlloc(&grrangespline_connection_objalloc_data);
    ctp->connect[ctp->connect_num] = p;
    grrangespline_InitConnectionRecord(p, idx, ct, t, next);
    ctp->connect_num++;
    return p;
}

/* ct and connect are not read; grlib.c's caller passes them (the other end and the connection being removed) */
void grrangespline_RemoveLastCtpointConnection(GrRangeCtPoint* ctPoint, GrRangeCtPoint* ct, GrRangeConnect* connect)
{
    if (ctPoint->connect_num <= 0) {
        __assert("grrangespline.c", 0xC1, "ctPoint->connect_num > 0");
    }
    HSD_ObjFree(&grrangespline_connection_objalloc_data, ctPoint->connect[--ctPoint->connect_num]);
}

void grrangespline_FindBestConnectedRangeFromCtpoint(GrGlobal* obj, GrRangeCtPoint* set, GrRangeCtPoint* kind, s32* outIdx, f32* outDist, u8* outDir)
{
    GrRangeConnect** pp;
    GrRangeConnect* best;
    GrRangeConnect* pt;
    GrRangeConnect* next;
    s32 i;
    f32 d;

    *outDist = 100000000.0f;
    *outIdx = -1;
    pp = set->connect;
    for (i = 0; i < set->connect_num; pp++, i++) {
        pt = *pp;
        if (pt->other_ct == kind) {
            next = pt->other_end;
            if (grrangespline_IsSplineEnabled(obj, pt->spl_id) != 0) {
                d = splArcLengthDistance(&grInlGetRangeSpline(&obj->range, pt->spl_id)->spline, 0, pt->local_param, next->local_param);
                if (d < *outDist) {
                    *outDist = d;
                    best = pt;
                    *outIdx = pt->spl_id;
                }
            }
        }
    }
    if (100000000.0f != *outDist) {
        *outDir = best->local_param < best->other_end->local_param;
    }
}

struct GrRangeCtPoint;

void grrangespline_BuildCtpointConnectionGraph(GrGlobal* obj)
{
    GrRangeData* list = obj->range.data;
    GrRangeCtPoint* startPoint;
    GrRangeCtPoint* endPoint;
    GrRangeConnect* p;
    s32 a;
    s32 b;
    s32 i;
    f32 k1;

    obj->range.ctNumAdd = 0;
    obj->range.ctNum = 0;
    for (i = 0; i < list->pairNum; i++) {
        if (obj->range.ctNum < grInlGetRangeStartCtPointId(&obj->range, i)) {
            obj->range.ctNum = grInlGetRangeStartCtPointId(&obj->range, i);
        }
        if (obj->range.ctNum < grInlGetRangeEndCtPointId(&obj->range, i)) {
            obj->range.ctNum = grInlGetRangeEndCtPointId(&obj->range, i);
        }
    }
    obj->range.ctNum++;
    obj->range.ct = HSD_Alloc((obj->range.ctNum + 2) * sizeof(GrRangeCtPoint));
    for (i = 0; i < obj->range.ctNum; i++) {
        obj->range.ct[i].connect_num = 0;
    }
    k1 = 0.0f;   /* loaded once ahead of the loop, as the original does */
    for (i = 0; i < list->pairNum; i++) {
        a = grInlGetRangeStartCtPointId(&obj->range, i);
        b = grInlGetRangeEndCtPointId(&obj->range, i);
        startPoint = grInlGetRangeCtPoint(&obj->range, a);
        endPoint = grInlGetRangeCtPoint(&obj->range, b);
        if (startPoint->connect_num >= Gr_RangeConnect_Max) {
            __assert("grrangespline.c", 0x124, "startPoint->connect_num < Gr_RangeConnect_Max");
        }
        startPoint->connect[startPoint->connect_num] = HSD_ObjAlloc(&grrangespline_connection_objalloc_data);
        if (endPoint->connect_num >= Gr_RangeConnect_Max) {
            __assert("grrangespline.c", 0x127, "endPoint->connect_num < Gr_RangeConnect_Max");
        }
        endPoint->connect[endPoint->connect_num] = HSD_ObjAlloc(&grrangespline_connection_objalloc_data);
        grrangespline_InitConnectionRecord(startPoint->connect[startPoint->connect_num], i, endPoint, k1, endPoint->connect[endPoint->connect_num]);
        grrangespline_InitConnectionRecord(endPoint->connect[endPoint->connect_num], i, startPoint, 1.0f, startPoint->connect[startPoint->connect_num]);
        if (startPoint == endPoint) {
            __assert("grrangespline.c", 0x12E, "startPoint != endPoint");
        }
        startPoint->connect_num++;
        endPoint->connect_num++;
    }
}

void grrangespline_AssignCtpointIdsByEndpointDistance(GrGlobal* obj)
{
    GrRangeData* list = obj->range.data;
    Vec3 as, ae, bs, be, cs, ce;
    HSD_Spline* spl;
    s32 n;
    s32 i;
    s32 j;
    s32 va;
    s32 vb;
    s32 t;

    n = 0;
    for (i = 0; i < list->pairNum; i++) {
        spl = grInlGetLeftRangeSpline(obj, i);
        splArcLengthPoint(&as, spl, 0.0f);
        splArcLengthPoint(&ae, spl, 1.0f);
        spl = grInlGetRightRangeSpline(obj, i);
        splArcLengthPoint(&bs, spl, 0.0f);
        splArcLengthPoint(&be, spl, 1.0f);
        t = grInlGetRangeStartCtPointId(&obj->range, i);
        va = t;
        if (t == -1) {
            va = n;
            grInlSetRangeStartCtPointId(&obj->range, i, n++);
        }
        t = grInlGetRangeEndCtPointId(&obj->range, i);
        vb = t;
        if (t == -1) {
            vb = n;
            grInlSetRangeEndCtPointId(&obj->range, i, n++);
        }
        for (j = i + 1; j < list->pairNum; j++) {
            spl = grInlGetLeftRangeSpline(obj, j);
            splArcLengthPoint(&cs, spl, 0.0f);
            splArcLengthPoint(&ce, spl, 1.0f);
            if (PSVECSquareDistance(&as, &cs) < 1.0f) {
                grInlSetRangeStartCtPointId(&obj->range, j, va);
            }
            if (PSVECSquareDistance(&ae, &cs) < 1.0f) {
                grInlSetRangeStartCtPointId(&obj->range, j, vb);
            }
            if (PSVECSquareDistance(&as, &ce) < 1.0f) {
                grInlSetRangeEndCtPointId(&obj->range, j, va);
            }
            if (PSVECSquareDistance(&ae, &ce) < 1.0f) {
                grInlSetRangeEndCtPointId(&obj->range, j, vb);
            }
            if (PSVECSquareDistance(&bs, &cs) < 1.0f) {
                grInlSetRangeStartCtPointId(&obj->range, j, va);
            }
            if (PSVECSquareDistance(&be, &cs) < 1.0f) {
                grInlSetRangeStartCtPointId(&obj->range, j, vb);
            }
            if (PSVECSquareDistance(&bs, &ce) < 1.0f) {
                grInlSetRangeEndCtPointId(&obj->range, j, va);
            }
            if (PSVECSquareDistance(&be, &ce) < 1.0f) {
                grInlSetRangeEndCtPointId(&obj->range, j, vb);
            }
        }
    }
}

static inline GrRangeData* grRange_SetList(GrGlobal* obj)
{
    GrRangeData* l = obj->data->spline_data->range_data;
    obj->range.data = l;
    return l;
}

void grrangespline_Init(GrGlobal* gp)
{
    s32 i;
    GrRangeData* rangeData;

    rangeData = grRange_SetList(gp);
    if (rangeData != NULL) {
        if (rangeData->pairNum <= 2) {
            __assert("grrangespline.c", 0x189, "rangeData->pairNum > 2");
        }
        for (i = 0; i < rangeData->pairNum; i++) {
            if (grInlGetLeftRangeSpline(gp, i)->type != SPLINE_LINEAR) {
                __assert("grrangespline.c", 0x18D, "grInlGetLeftRangeSpline(gp, i)->type == SPLINE_LINEAR");
            }
            if (grInlGetRightRangeSpline(gp, i)->type != SPLINE_LINEAR) {
                __assert("grrangespline.c", 0x18E, "grInlGetRightRangeSpline(gp, i)->type == SPLINE_LINEAR");
            }
        }
        grrangespline_BuildMidlines(gp);
        grrangespline_AssignCtpointIdsByEndpointDistance(gp);
        grrangespline_BuildCtpointConnectionGraph(gp);
    }
}

static inline void RangeSet_Pop(GrRangeCtPoint* set)
{
    if (set->connect_num <= 0) {
        __assert("grrangespline.c", 0xC1, "ctPoint->connect_num > 0");
    }
    HSD_ObjFree(&grrangespline_connection_objalloc_data, set->connect[--set->connect_num]);
}

static inline void RangeObj_FreeWork(GrGlobal* obj, GrRangeData* list)
{
    s32 i;
    GrRangeSpline* w;
    for (i = 0; i < list->pairNum; i++) {
        w = &obj->range.midlines[i];
        HSD_Free(w->spline.segLength);
        HSD_Free(w->spline.cv);
    }
    HSD_Free(obj->range.midlines);
}

static inline void RangeObj_FreeSets(GrGlobal* obj)
{
    s32 i;
    GrRangeCtPoint* set;
    for (i = 0; i < obj->range.ctNum; i++) {
        set = &obj->range.ct[i];
        while (set->connect_num > 0) {
            RangeSet_Pop(set);
        }
    }
    HSD_Free(obj->range.ct);
}

void grrangespline_Destroy(GrGlobal* obj)
{
    GrRangeData* list = obj->range.data;

    if (list != NULL) {
        RangeObj_FreeWork(obj, list);
        RangeObj_FreeSets(obj);
        HSD_Free(obj->range_segs);
    }
}

void grrangespline_SetSplineEnabled(GrGlobal* obj, s32 i, s32 flag)
{
    grInlCheckRangeSplId(obj->range.data, i);
    if (flag != obj->range.midlines[i].enabled) {
        obj->range.midlines[i].enabled = flag;
    }
}

s32 grrangespline_IsSplineEnabled(GrGlobal* obj, s32 i)
{
    grInlCheckRangeSplId(obj->range.data, i);
    return obj->range.midlines[i].enabled;
}

/* build the range-spline kd-tree segment table (cf. grcoursespline grcoursespline_InsertSegmentsIntoKdtree). */

static inline GrRangeSpline* getMidline(GrGlobal* gp, s32 range_spl_id) { return grInlGetRangeSpline(&gp->range, range_spl_id); }

void grrangespline_InsertSegmentsIntoKdtree(GrGlobal* g)
{
    s32 i;
    LbKdtree* kdtree;
    GrRangeData* rd;
    Vec3 start;
    s32 j;
    s32 count = 0;
    Vec3 end;
    GrRangeSpline* cache;
    s32 id = 0;
    MpCollAabb aabb;

    kdtree = grGetKdtree();
    rd = g->range.data;
    if (rd != NULL) {
        for (i = 0; i < rd->pairNum; i++) {
            count += getMidline(g, i)->spline.numcv - 1;
        }
        g->range_segs = HSD_Alloc(count * 4);
        grzonecover_AllocRangeSplineCoverLists(g, count);
        for (i = 0; i < rd->pairNum; i++) {
            for (j = 0; j < getMidline(g, i)->spline.numcv - 1; j++) {
                cache = getMidline(g, i);
                splGetCtPoint(&cache->spline, j, &start);
                splGetCtPoint(&cache->spline, j + 1, &end);
                mpresponse_BuildSegmentAabbCenterExtents(&start, &end, &aabb);
                lbkdtree_InsertObj(kdtree, 5, id, 1, &aabb);
                g->range_segs[id][0] = i;
                g->range_segs[id][1] = j;
                grzonecover_AppendRangeSplineCoverHits(g, id, &start, &end);
                id++;
            }
        }
        grzonecover_FinalizeRangeSplineCoverLists(g, count);
    }
}

/* Stand-in for a function the linker stripped (the range counterpart of grcoursespline_FindNearestEnabledSpline):
 * its strings still occupy this place in the file's .data; the linker strips this one again. */
static void grrangespline_StrippedStrings(void)
{
    OSReport("p != -1.0F");
    OSReport("min != -1.0F");
}

s32 grrangespline_QueryNearestEnabledSegment(f32 lv, GrGlobal* obj, Vec3* pos, s32* outId, f32* outT, f32* dist)
{
    LbKdtree* tree;
    LbKdColl* query;
    s32 fail;
    s32 kid;
    s32 id;
    s32 seg;
    u16* e;
    GrRangeSpline* sp;
    f32* k;
    f32 t;
    f32 u;
    f32 d;
    Vec3 p;
    Vec3 b;
    Vec3 a;
    MpCollAabb box;

    tree = grGlobalP->tree;
    query = grGlobalP->kdcoll;
    *dist = -1.0F;
    fail = 0;
    mpresponse_BuildSphereAabbCenterExtents(pos, &box, lv);
    if (lbKdCollCollectKindNodes(query, tree, 5, &box) == 0) {
        fail = 1;
    }
    lbKdCollReset(query, tree);
    while ((kid = lbKdCollGetNextObjId(query, tree, 5)) != -1) {
        e = obj->range_segs[kid];
        id = e[0];
        seg = e[1];
        if (grInlGetRangeSpline(&obj->range, id)->enabled) {
            sp = grInlGetRangeSpline(&obj->range, id);
            splGetCtPoint(&sp->spline, seg, &a);
            splGetCtPoint(&sp->spline, seg + 1, &b);
            t = mpClampPointSegmentParam(&a, &b, pos);
            k = grInlGetRangeSpline(&obj->range, id)->spline.segLength + seg;
            u = t * (k[1] - k[0]) + k[0];
            lbvector_Lerp(&a, &b, &p, t);
            d = PSVECSquareDistance(&p, pos);
            if (-1.0F == *dist || d < *dist) {
                *outId = id;
                *outT = u;
                *dist = d;
            }
        }
    }
    if (-1.0F == (d = *dist)) {
        return (fail != 0) + 1;
    }
    *dist = sqrtf(d);
    if (fail) {
        return 2;
    }
    return !(*dist < lv);
}

/* GrSearchSpline_Found (0) at the first level whose radius finds a segment: search grRangeSearchLevel[level..last] */
static inline s32 __ir3(s32 v) { return v; }
static inline s32 grRange_SearchLevels(f32* len, GrGlobal* obj, Vec3* pos, s32* outId, f32* outT, f32 dist, s32 level, s32 last)
{
    f32 search_range;
    s32 ret;
    s32 ok;

    len += level;
    for (; level <= last; level++, len++) {
        if (-1.0F != dist && 1.0f + dist < *len) {
            search_range = 1.0f + dist;
        } else {
            search_range = *len;
        }
        ret = __ir3(grrangespline_QueryNearestEnabledSegment(search_range, obj, pos, outId, outT, &dist));
        ok = 0;
        if (search_range == *len || ret == GrSearchSpline_Found) {
            ok = 1;
        }
        if (!ok) {
            OSReport("pos = %f, %f, %f, search_range = %f, level = %d, ret = %d\n", pos->x, pos->y, pos->z, search_range, level, ret);
            __assert("grrangespline.c", 0x349, "search_range == grRangeSearchLevel[level] || ret == GrSearchSpline_Found");
        }
        switch (ret) {
        case 0:
            return 1;
        case 1:
            break;
        case 2:
            __assert("grrangespline.c", 0x356, "0");
            break;
        }
    }
    return 0;
}

static inline s32 grRange_SearchLevelsW(f32* len, GrGlobal* obj, Vec3* pos, s32* outId, f32* outT, f32 dist, s32 level, s32 last)
{
    return grRange_SearchLevels(len, obj, pos, outId, outT, dist, level, last);
}

static inline f32 coverSearch(GrGlobal* obj, Vec3* pos, s32* outId, f32* outT, s32 zone)
{
    struct GrZoneCoverList* list;
    s32 i;
    s32 id;
    s32 seg;
    f32 t;
    u16* e;
    GrRangeSpline* sp;
    f32* k;
    f32 u;
    f32 best;
    f32 d;
    Vec3 a;
    Vec3 b;
    Vec3 p;

    best = -1.0F;
    list = grzonecover_GetRangeSplineCoverList(obj, zone);
    for (i = 0; i < grzonecover_GetCoverListCount(list); i++) {
        { s32 n = grzonecover_GetCoverListItem(list, i); e = obj->range_segs[n]; }
        id = e[0];
        seg = e[1];
        if (grInlGetRangeSpline(&obj->range, id)->enabled) {
            sp = grInlGetRangeSpline(&obj->range, id);
            splGetCtPoint(&sp->spline, seg, &a);
            splGetCtPoint(&sp->spline, seg + 1, &b);
            t = mpClampPointSegmentParam(&a, &b, pos);
            k = grInlGetRangeSpline(&obj->range, id)->spline.segLength + seg;
            u = t * (k[1] - k[0]) + k[0];
            lbvector_Lerp(&a, &b, &p, t);
            d = PSVECSquareDistance(&p, pos);
            if (-1.0F == best || d < best) {
                *outId = id;
                best = d;
                *outT = u;
            }
        }
    }
    return best;
}

s32 grrangespline_FindNearestRangePositionWithFallback(GrGlobal* obj, Vec3* pos, s32* outId, f32* outT)
{
    s32 zone;
    f32 dist;

    zone = grzonecover_FindZoneAtPos(obj, pos);
    if (zone != -1) {
        if (-1.0F != coverSearch(obj, pos, outId, outT, zone)) {
            return 1;
        }
    }
    switch (grrangespline_QueryNearestEnabledSegment(grRangeSearchLevel[2], obj, pos, outId, outT, &dist)) {
    case 0:
        return 1;
    case 1:
        return grRange_SearchLevelsW(grRangeSearchLevel, obj, pos, outId, outT, dist, 3, 5);
    case 2:
        if (!grRange_SearchLevelsW(grRangeSearchLevel, obj, pos, outId, outT, dist, 0, 1)) {
            __assert("grrangespline.c", 0x384, "0");
        } else {
            return 1;
        }
    default:
        __assert("grrangespline.c", 0x38A, "0");
        return 0;
    }
}

void grrangespline_GetCtpointWorldPosition(GrGlobal* obj, s32 i, Vec3* out)
{
    GrRangeCtPoint* set = grInlGetRangeCtPoint(&obj->range, i);
    s32 elem = set->connect[0]->spl_id;

    splArcLengthPoint(out, &grInlGetRangeSpline(&obj->range, elem)->spline, set->connect[0]->local_param);
}
