#include "types.h"
#include "game/lbkdtree.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "game/grglobal.h"
#include "game/grcommon.h"
#include "game/lbkdcoll.h"
#include "game/grcoursespline.h"
#include "game/lbvector.h"
#include "sysdolphin/baselib/memory.h"
#include "sysdolphin/baselib/spline.h"
#include "game/grzonecover.h"
#include "game/lbspline.h"
#include "game/mpcoll.h"
#include "game/stage.h"
#include "dolphin/mtx.h"
#include "msl/math_ppc.h"
#include "dolphin/os/OSError.h"

#define Gr_CourseCtPoint_Max 100
#define Gr_CourseCtData_Max 100
#define Gr_CourseCt_Max 50

/* grcoursespline.c data */
f32 grCourseSearchLevel[6] = { 10.0f, 30.0f, 50.0f, 100.0f, 150.0f, 200.0f };

f32 grcoursespline_SumPathSegmentLengths(GrSplineData* pool, GrIdList* idx) {
    f32 sum = 0.0f;
    s32 i;
    for (i = 0; i < idx->num; i++) {
        sum += pool->data[idx->ids[i]]->totalLength;
    }
    return sum;
}

static inline f32 getChainRatio(GrConnectSpl* c, GrSplineData* spl, s32 id, f32 t) {
    f32 total;
    f32 part;
    f32 len;
    s32 found;
    s32 i;
    s32 j;
    GrIdList* lst;

    lst = &c->var_chain_spls[id];
    found = 0;
    total = 0.0f;
    part = t * spl->data[id]->totalLength;
    for (i = 0; i < lst->num; i++) {
        j = lst->ids[i];
        len = spl->data[j]->totalLength;
        if (id == j) {
            found = 1;
        }
        if (!found) {
            part += len;
        }
        total += len;
    }
    return part / total;
}

static inline f32 courseRate0(GrConnectSpl* c, s32 id, f32 t) {
    GrSplineData* spl = c->spline;
    f32 r;
    f32 ratio;
    s32 k;
    f32 pre;
    f32 base;
    f32 cur;
    if (spl->num == 1) {
        return t;
    } else {
        ratio = getChainRatio(c, spl, id, t);
        base = grcoursespline_SumPathSegmentLengths(spl, c->base_ct);
        cur = grcoursespline_SumPathSegmentLengths(spl, &c->base_spls[id]);
        pre = 0.0f;
        for (k = 0; c->base_ct->ids[k] != c->base_spls[id].ids[0]; k++) {
            if (k >= c->base_ct->num) {
                __assert("grcoursespline.c", 0x7A, "i < connect_spl->base_ct->num");
            }
            pre += spl->data[c->base_ct->ids[k]]->totalLength;
        }
        return (cur * ratio + pre) / base;
    }
}

f32 grcoursespline_NormalizeSplineParamToCourse(GrConnectSpl* c, s32 id, f32 t) {
    f32 r = courseRate0(c, id, t);
    f32 v;
    f32 lo;
    f32 hi;
    v = r;
    if (c->rate_range != NULL) {
        lo = c->rate_range[stGetCurrentStartposId()].lo;
        hi = c->rate_range[stGetCurrentStartposId()].hi;
    } else {
        lo = 0.0f;
        hi = 1.0f;
    }
    if (0.0f != lo || 1.0f != hi) {
        v = (r - lo) / (hi - lo);
        if (v < 0.0f) {
            v = 0.0f;
        } else if (v > 1.0f) {
            v = 1.0f;
        }
    }
    return v;
}

void grcoursespline_BuildEndpointConnectionIds(GrGlobal* obj) {
    GrConnectSpl* connect_spl = obj->connect_spl;
    GrSplineData* in = connect_spl->spline;
    s32 i;
    s32 id0;
    s32 id1;
    s32 j;
    s32 start_connect;
    s32 end_connect;
    s32 ok;
    f32 eps;
    HSD_Spline* spl;
    Vec3 p0;
    Vec3 p1;
    Vec3 q0;
    Vec3 q1;

    connect_spl->spl_ends = HSD_Alloc(in->num * 8);
    for (i = 0; i < in->num; i++) {
        connect_spl->spl_ends[i].start = -1;
        connect_spl->spl_ends[i].end = -1;
    }
    i = 0;
    connect_spl->ctPointNum = 0;
    if (in->num == 1) {
        if (connect_spl->loop) {
            connect_spl->spl_ends[0].start = 0;
            connect_spl->spl_ends[0].end = 0;
            connect_spl->ctPointNum = 1;
        } else {
            connect_spl->spl_ends[0].start = 0;
            connect_spl->spl_ends[0].end = 1;
            connect_spl->ctPointNum = 2;
        }
        return;
    }
    eps = 1.0f;
    for (; i < in->num; i++) {
        start_connect = 0;
        end_connect = 0;
        spl = grInlGetSpline(in, i);
        splArcLengthPoint(&p0, spl, 0.0f);
        splArcLengthPoint(&p1, spl, 1.0f);
        id0 = connect_spl->spl_ends[i].start;
        if (id0 == -1) {
            id0 = connect_spl->ctPointNum;
            connect_spl->ctPointNum = id0 + 1;
            connect_spl->spl_ends[i].start = id0;
        } else {
            start_connect = 1;
        }
        id1 = connect_spl->spl_ends[i].end;
        if (id1 == -1) {
            id1 = connect_spl->ctPointNum;
            connect_spl->ctPointNum = id1 + 1;
            connect_spl->spl_ends[i].end = id1;
        } else {
            end_connect = 1;
        }
        for (j = i + 1; j < in->num; j++) {
            spl = grInlGetSpline(in, j);
            splArcLengthPoint(&q0, spl, 0.0f);
            splArcLengthPoint(&q1, spl, 1.0f);
            if (PSVECSquareDistance(&p0, &q0) < eps) {
                start_connect = 1;
                connect_spl->spl_ends[j].start = id0;
            }
            if (PSVECSquareDistance(&p1, &q0) < eps) {
                end_connect = 1;
                connect_spl->spl_ends[j].start = id1;
            }
            if (PSVECSquareDistance(&p0, &q1) < eps) {
                start_connect = 1;
                connect_spl->spl_ends[j].end = id0;
            }
            if (PSVECSquareDistance(&p1, &q1) < eps) {
                end_connect = 1;
                connect_spl->spl_ends[j].end = id1;
            }
        }
        ok = 0;
        if (!connect_spl->loop || start_connect) {
            ok = 1;
        }
        if (!ok) {
            OSReport("spl_id %d start is not connect!!\n", i);
            __assert("grcoursespline.c", 0x103, "!connect_spl->loop || start_connect");
        }
        ok = 0;
        if (!connect_spl->loop || end_connect) {
            ok = 1;
        }
        if (!ok) {
            OSReport("spl_id %d end is not connect!!\n", i);
            __assert("grcoursespline.c", 0x104, "!connect_spl->loop || end_connect");
        }
    }
}

/* Keeps the string pool in the original's order: the function with the asserts of lines 0x124 / 0x128 (buildNodes below) stood
 * here; the linker strips this one. */
static void grcoursespline_StrippedStrings(void)
{
    OSReport("ct_point_buff_num < Gr_CourseCtPoint_Max");
}

inline s32 grcoursespline_GetEndpointMemberCount(GrConnectSpl* c, s32 i) {
    return c->ct_spls[i].num;
}
inline s32 grcoursespline_GetStartEndpointId(GrConnectSpl* c, s32 i) {
    return c->spl_ends[i].start;
}
inline s32 grcoursespline_GetEndpointMemberSpline(GrConnectSpl* c, s32 i, s32 j) {
    return c->ct_spls[i].ids[j];
}
inline s32 grcoursespline_GetEndEndpointId(GrConnectSpl* c, s32 i) {
    return c->spl_ends[i].end;
}

void grcoursespline_CollectConnectedCoursePaths(GrConnectSpl* g, s32 node, s32 goal, s32* path, s32* course_ct_num, GrIdList* out, s32* course_ct_data_num) {
    s32 i;
    s32 e;
    if (*course_ct_num > 0 && node == goal) {
        if (!(*course_ct_data_num < Gr_CourseCtData_Max)) {
            __assert("grcoursespline.c", 0x14C, "*course_ct_data_num < Gr_CourseCtData_Max");
        }
        out[*course_ct_data_num].ids = HSD_Alloc(*course_ct_num * 4);
        out[*course_ct_data_num].num = *course_ct_num;
        for (i = 0; i < *course_ct_num; i++) {
            out[*course_ct_data_num].ids[i] = path[i];
        }
        (*course_ct_data_num)++;
    } else {
        for (i = 0; i < grcoursespline_GetEndpointMemberCount(g, node); i++) {
            e = grcoursespline_GetEndpointMemberSpline(g, node, i);
            if (node == grcoursespline_GetStartEndpointId(g, e)) {
                if (!(*course_ct_num < Gr_CourseCt_Max)) {
                    __assert("grcoursespline.c", 0x15D, "*course_ct_num < Gr_CourseCt_Max");
                }
                path[(*course_ct_num)++] = e;
                grcoursespline_CollectConnectedCoursePaths(g, grcoursespline_GetEndEndpointId(g, e), goal, path, course_ct_num, out, course_ct_data_num);
            }
        }
    }
    if (*course_ct_num != 0) {
        (*course_ct_num)--;
    }
}

void grcoursespline_BuildCoursePathList(GrGlobal* obj) {
    GrConnectSpl* connect_spl = obj->connect_spl;
    GrIdList* out = HSD_Alloc(0x320);
    s32* path = HSD_Alloc(0xC8);
    s32 depth;
    s32 i;
    s32 j;

    connect_spl->course_num = 0;
    depth = 0;
    grcoursespline_CollectConnectedCoursePaths(connect_spl, connect_spl->spl_ends[connect_spl->base_ct->ids[0]].start, connect_spl->spl_ends[connect_spl->base_ct->ids[connect_spl->base_ct->num - 1]].end,
                path, &depth, out, &connect_spl->course_num);
    connect_spl->course_paths = HSD_Alloc(connect_spl->course_num * 8);
    for (i = 0; i < connect_spl->course_num; i++) {
        connect_spl->course_paths[i] = out[i];
    }
    for (i = 0; i < connect_spl->course_num; i++) {
        for (j = 0; j < connect_spl->course_paths[i].num; j++) {
            if (connect_spl->base_ct->ids[j] != connect_spl->course_paths[i].ids[j]) {
                break;
            }
        }
        if (j == connect_spl->course_paths[i].num) {
            break;
        }
    }
    if (i == connect_spl->course_num) {
        __assert("grcoursespline.c", 0x190, "i != connect_spl->course_num");
    }
    HSD_Free(out);
    HSD_Free(path);
}

static inline void buildNodes(GrGlobal* obj) {
    GrConnectSpl* g = obj->connect_spl;
    GrSplineData* in = g->spline;
    s32* tmp = HSD_Alloc(0x190);
    s32 ct_point_buff_num;
    s32 j;
    s32 i;
    s32 k;

    g->ct_spls = HSD_Alloc(g->ctPointNum * 8);
    for (i = 0; i < g->ctPointNum; i++) {
        ct_point_buff_num = 0;
        for (j = 0; j < in->num; j++) {
            if (i == g->spl_ends[j].start) {
                if (ct_point_buff_num >= Gr_CourseCtPoint_Max) {
                    __assert("grcoursespline.c", 0x124, "ct_point_buff_num < Gr_CourseCtPoint_Max");
                }
                tmp[ct_point_buff_num++] = j;
            } else if (i == g->spl_ends[j].end) {
                if (ct_point_buff_num >= Gr_CourseCtPoint_Max) {
                    __assert("grcoursespline.c", 0x128, "ct_point_buff_num < Gr_CourseCtPoint_Max");
                }
                tmp[ct_point_buff_num++] = j;
            }
        }
        g->ct_spls[i].ids = HSD_Alloc(ct_point_buff_num * 4);
        g->ct_spls[i].num = ct_point_buff_num;
        for (j = 0; j < ct_point_buff_num; j++) {
            g->ct_spls[i].ids[j] = tmp[j];
        }
    }
    HSD_Free(tmp);
}

static inline void buildSegs(GrGlobal* obj) {
    s32 buf[100];
    GrConnectSpl* g = obj->connect_spl;
    s32 j;
    GrSplineData* in = g->spline;
    s32 k;
    s32 course_ix_buff_num;
    s32 i;

    g->spl_paths = HSD_Alloc(in->num * 8);
    for (i = 0; i < in->num; i++) {
        course_ix_buff_num = 0;
        for (j = 0; j < g->course_num; j++) {
            GrIdList* pp = &g->course_paths[j];
            for (k = 0; k < pp->num; k++) {
                if (i == pp->ids[k]) {
                    buf[course_ix_buff_num++] = j;
                    break;
                }
            }
        }
        if (course_ix_buff_num == 0) {
            __assert("grcoursespline.c", 0x1B6, "course_ix_buff_num");
        }
        g->spl_paths[i].ids = HSD_Alloc(course_ix_buff_num * 4);
        g->spl_paths[i].num = course_ix_buff_num;
        for (j = 0; j < course_ix_buff_num; j++) {
            g->spl_paths[i].ids[j] = buf[j];
        }
    }
}

void grcoursespline_BuildCourseGraph(GrGlobal* obj) {
    grcoursespline_BuildEndpointConnectionIds(obj);
    buildNodes(obj);
    grcoursespline_BuildCoursePathList(obj);
    buildSegs(obj);
}

void grcoursespline_Init(GrGlobal* obj) {
    GrConnectSpl* connect_spl;
    GrSplineData* spl_data;
    s32 i;

    connect_spl = obj->connect_spl = obj->data->spline_data->connect_spl;
    if (connect_spl == NULL) {
        return;
    }
    grcoursespline_BuildCourseGraph(obj);
    spl_data = connect_spl->spline;
    if (connect_spl->ctPointNum >= Gr_CourseCtPoint_Max) {
        __assert("grcoursespline.c", 0x20B, "connect_spl->ctPointNum < Gr_CourseCtPoint_Max");
    }
    for (i = 0; i < spl_data->num; i++) {
        if (spl_data->data[i]->type != SPLINE_LINEAR) {
            __assert("grcoursespline.c", 0x20F, "spl_data->data[i]->type == SPLINE_LINEAR");
        }
    }
    obj->spl_flags = HSD_Alloc(spl_data->num);
    for (i = 0; i < spl_data->num; i++) {
        obj->spl_flags[i].enabled = 1;
    }
}

static inline HSD_Spline* bcSplA(GrGlobal* obj, s32 id) {
    GrConnectSpl* connect_spl = obj->connect_spl;
    if (connect_spl == NULL) {
        __assert("grcoursespline.c", 0x225, "connect_spl");
    }
    return grInlGetSpline(connect_spl->spline, id);
}

static inline HSD_Spline* getSpline(GrGlobal* obj, s32 id) {
    GrConnectSpl* c = obj->connect_spl;
    if (c == NULL) {
        __assert("grcoursespline.c", 0x233, "connect_spl");
    }
    return grInlGetSpline(c->spline, id);
}

void grcoursespline_InsertSegmentsIntoKdtree(GrGlobal* obj) {
    s32 i;
    LbKdtree* kd = grGetKdtree();
    GrSplineData* spl;
    Vec3 a;
    s32 j;
    s32 total = 0;
    Vec3 b;
    HSD_Spline* sp;
    s32 cnt = 0;
    MpCollAabb mid;

    if (obj->connect_spl != NULL) {
        spl = obj->connect_spl->spline;
        for (i = 0; i < spl->num; i++) {
            total += bcSplA(obj, i)->numcv - 1;
        }
        obj->spl_segs = HSD_Alloc(total * 4);
        grzonecover_AllocCourseSplineCoverLists(obj, total);
        for (i = 0; i < spl->num; i++) {
            for (j = 0; j < bcSplA(obj, i)->numcv - 1; j++) {
                sp = getSpline(obj, i);
                splGetCtPoint(sp, j, &a);
                splGetCtPoint(sp, j + 1, &b);
                mpresponse_BuildSegmentAabbCenterExtents(&a, &b, &mid);
                lbkdtree_InsertObj(kd, 4, cnt, 1, &mid);
                obj->spl_segs[cnt][0] = i;
                obj->spl_segs[cnt][1] = j;
                grzonecover_AppendCourseSplineCoverHits(obj, cnt, &a, &b);
                cnt++;
            }
        }
        grzonecover_FinalizeCourseSplineCoverLists(obj, total);
    }
}

static inline void freeCtSplines(GrConnectSpl* o) {
    s32 cnt = o->ctPointNum;
    GrIdList* a = o->ct_spls;
    s32 i;
    for (i = 0; i < cnt; i++) {
        HSD_Free(a[i].ids);
    }
    HSD_Free(a);
}

static inline void freeCoursePaths(GrConnectSpl* o) {
    s32 cnt = o->course_num;
    GrIdList* a = o->course_paths;
    s32 i;
    for (i = 0; i < cnt; i++) {
        HSD_Free(a[i].ids);
    }
    HSD_Free(a);
}

static inline void freeSplinePaths(GrConnectSpl* o) {
    s32 cnt = o->spline->num;
    GrIdList* a = o->spl_paths;
    s32 i;
    for (i = 0; i < cnt; i++) {
        HSD_Free(a[i].ids);
    }
    HSD_Free(a);
}

void grcoursespline_Destroy(GrGlobal* obj) {
    if (obj->connect_spl == NULL) {
        return;
    }
    HSD_Free(obj->spl_segs);
    HSD_Free(obj->spl_flags);
    HSD_Free(obj->connect_spl->spl_ends);
    freeCtSplines(obj->connect_spl);
    freeCoursePaths(obj->connect_spl);
    freeSplinePaths(obj->connect_spl);
}

static inline f32 gcKnot(GrGlobal* obj, s32 id, s32 seg, f32 t) {
    GrConnectSpl* c = obj->connect_spl;
    f32* k;
    if (c == NULL) {
        __assert("grcoursespline.c", 0x243, "connect_spl");
    }
    k = grInlGetSpline(c->spline, id)->segLength + seg;
    return t * (k[1] - k[0]) + k[0];
}

/* the nearest enabled spline among the segments the zone covers: its squared distance, -1 when there is none */
static inline f32 nearestInZone(GrGlobal* obj, s32 kd, Vec3* pos, s32* best, f32* out) {
    Vec3 a;
    Vec3 b;
    Vec3 p;
    f32 d;
    GrZoneCoverList* list;
    s32 i;
    HSD_Spline* sp;
    s32 id;
    s32 n;
    f32 t;
    f32 u;
    f32 min = -1.0F;
    u16* e;
    s32 seg;

    list = grzonecover_GetCourseSplineCoverList(obj, kd);
    for (i = 0; i < grzonecover_GetCoverListCount(list); i++) {
        n = grzonecover_GetCoverListItem(list, i);
        e = obj->spl_segs[n];
        id = e[0];
        seg = e[1];
        if (grcoursespline_IsSplineEnabled(obj, id)) {
            sp = getSpline(obj, id);
            splGetCtPoint(sp, seg, &a);
            splGetCtPoint(sp, seg + 1, &b);
            t = mpClampPointSegmentParam(&a, &b, pos);
            u = gcKnot(obj, id, seg, t);
            lbvector_Lerp(&a, &b, &p, t);
            d = PSVECSquareDistance(&p, pos);
            if (-1.0F == min || d < min) {
                min = d;
                *out = u;
                *best = id;
            }
        }
    }
    return min;
}

s32 grcoursespline_FindNearestEnabledSpline(GrGlobal* obj, Vec3* pos, s32 loop, f32* out) {
    GrSplineData* spl;
    s32 best;
    HSD_Spline* s;
    GrConnectSpl* connect_spl = obj->connect_spl;
    f32 d;
    f32 q;
    f32 min2;
    s32 j;
    s32 kd;
    if (connect_spl == NULL) {
        __assert("grcoursespline.c", 0x2FE, "connect_spl");
    }
    spl = connect_spl->spline;
    min2 = -1.0F;
    kd = grzonecover_FindZoneAtPos(obj, pos);
    if (kd != -1) {
        if (-1.0F != nearestInZone(obj, kd, pos, &best, out)) {
            return best;
        }
    }
    for (j = 0; j < spl->num; j++) {
        if (grcoursespline_IsSplineEnabled(obj, j)) {
            s = spl->data[j];
            q = splArcLengthNearestParameter(s, pos, loop);
            if (-1.0F == q) {
                __assert("grcoursespline.c", 0x30F, "p != -1.0F");
            }
            d = splArcLengthSquareDistance(s, pos, q);
            if (-1.0F == min2 || d < min2) {
                min2 = d;
                *out = q;
                best = j;
            }
        }
    }
    if (-1.0F == min2) {
        __assert("grcoursespline.c", 0x31C, "min != -1.0F");
    }
    return best;
}

void grcoursespline_SetSplineEnabled(GrGlobal* obj, s32 i, s32 val) {
    grInlCheckCourseSplId(obj->connect_spl, i);
    obj->spl_flags[i].enabled = val;
}

s32 grcoursespline_IsSplineEnabled(GrGlobal* obj, s32 i) {
    GrConnectSpl* connect_spl = obj->connect_spl;
    grInlCheckCourseSplId(connect_spl, i);
    return obj->spl_flags[i].enabled;
}

s32 grcoursespline_QueryNearestEnabledSegment(f32 lv, GrGlobal* obj, Vec3* pos, s32* outId, f32* outT, f32* dist)
{
    LbKdtree* tree;
    LbKdColl* query;
    s32 fail;
    s32 kid;
    s32 id;
    s32 seg;
    u16* e;
    HSD_Spline* sp;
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
    if (lbKdCollCollectKindNodes(query, tree, 4, &box) == 0) {
        fail = 1;
    }
    lbKdCollReset(query, tree);
    while ((kid = lbKdCollGetNextObjId(query, tree, 4)) != -1) {
        e = obj->spl_segs[kid];
        id = e[0];
        seg = e[1];
        if (grcoursespline_IsSplineEnabled(obj, id)) {
            sp = getSpline(obj, id);
            splGetCtPoint(sp, seg, &a);
            splGetCtPoint(sp, seg + 1, &b);
            t = mpClampPointSegmentParam(&a, &b, pos);
            u = gcKnot(obj, id, seg, t);
            lbvector_Lerp(&a, &b, &p, t);
            d = PSVECSquareDistance((void*)&p, (void*)pos);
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

s32 grcoursespline_ExpandNearestSegmentSearch(GrGlobal* obj, Vec3* pos, CoursePos* out, s32 from, s32 to, f32 range) {
    GrConnectSpl* c = obj->connect_spl;
    s32 level;
    f32 search_range;
    s32 ret;
    s32 ok;

    for (level = from; level <= to; level++) {
        if (-1.0F != range && 1.0f + range < grCourseSearchLevel[level]) {
            search_range = 1.0f + range;
        } else {
            search_range = grCourseSearchLevel[level];
        }
        ret = grcoursespline_QueryNearestEnabledSegment(search_range, obj, pos, &out->id, &out->t, &range);
        ok = 0;
        if (search_range == grCourseSearchLevel[level] || ret == GrSearchSpline_Found) {
            ok = 1;
        }
        if (!ok) {
            __assert("grcoursespline.c", 0x39E, "search_range == grCourseSearchLevel[level] || ret == GrSearchSpline_Found");
        }
        switch (ret) {
        case 0:
            out->rate = grcoursespline_NormalizeSplineParamToCourse(c, out->id, out->t);
            return 1;
        case 1:
            break;
        case 2:
            __assert("grcoursespline.c", 0x3AE, "0");
            break;
        }
    }
    return 0;
}

static inline void gcKnotO(GrGlobal* obj, s32 id, s32 seg, f32 t, f32* pu) {
    GrConnectSpl* c = obj->connect_spl;
    f32* k;
    if (c == NULL) {
        __assert("grcoursespline.c", 0x243, "connect_spl");
    }
    k = grInlGetSpline(c->spline, id)->segLength + seg;
    *pu = t * (k[1] - k[0]) + k[0];
}
static inline f32 gcSearchNearCover(GrGlobal* obj, s32 kd, Vec3* pos, CoursePos* out, f32* pu) {
    GrZoneCoverList* list;
    s32 i;
    Vec3 a;
    HSD_Spline* sp;
    Vec3 b;
    f32 t;
    f32 min;
    Vec3 p;
    s32 id;
    f32 d;
    s32 seg;
    u16* e;

    min = -1.0F;
    list = grzonecover_GetCourseSplineCoverList(obj, kd);
    for (i = 0; i < grzonecover_GetCoverListCount(list); i++) {
        { s32 k = grzonecover_GetCoverListItem(list, i); e = obj->spl_segs[k]; }
        id = e[0];
        seg = e[1];
        if (grcoursespline_IsSplineEnabled(obj, id)) {
            sp = getSpline(obj, id);
            splGetCtPoint(sp, seg, &a);
            splGetCtPoint(sp, seg + 1, &b);
            t = mpClampPointSegmentParam(&a, &b, pos);
            gcKnotO(obj, id, seg, t, pu);
            lbvector_Lerp(&a, &b, &p, t);
            d = PSVECSquareDistance(&p, pos);
            if (-1.0F == min || d < min) {
                out->id = id;
                min = d;
                out->t = *pu;
            }
        }
    }
    return min;
}
s32 grcoursespline_FindCoursePositionWithFallback(GrGlobal* obj, Vec3* pos, CoursePos* out) {
    GrConnectSpl* c = obj->connect_spl;
    f32 range;
    s32 kd;
    f32 u;

    if (c == NULL) {
        return 0;
    }
    kd = grzonecover_FindZoneAtPos(obj, pos);
    if (kd != -1 && -1.0F != gcSearchNearCover(obj, kd, pos, out, &u)) {
        out->rate = grcoursespline_NormalizeSplineParamToCourse(c, out->id, out->t);
        return 1;
    }
    switch (grcoursespline_QueryNearestEnabledSegment(grCourseSearchLevel[2], obj, pos, &out->id, &out->t, &range)) {
    case 0:
        out->rate = grcoursespline_NormalizeSplineParamToCourse(c, out->id, out->t);
        return 1;
    case 1:
        return grcoursespline_ExpandNearestSegmentSearch(obj, pos, out, 3, 5, range);
    case 2:
        if (grcoursespline_ExpandNearestSegmentSearch(obj, pos, out, 0, 1, range) == 0) {
            __assert("grcoursespline.c", 0x3E8, "0");
        } else {
            return 1;
        }
    default:
        __assert("grcoursespline.c", 0x3EE, "0");
        return 0;
    }
}

