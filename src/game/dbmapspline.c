#include "types.h"
#include "game/dbmap.h"
#include "game/grglobal.h"
#include "game/grrangespline.h"
#include "game/grcommon.h"
#include "dolphin/gxcolor.h"
#include "sysdolphin/baselib/debug.h"
#include "dolphin/gx.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/spline.h"
#include "game/lbdebug.h"
#include "game/grlib.h"
#include "dolphin/gx/GXVert.h"
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/memory.h"
#include "game/dbmapspline.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/gobjtypes.h"

/* reconstructed shared .data */
/* the spline viewer's colour per kind (dbMapSplineDrawPartial; dbMapSplineGetColor hands them out) */
GXColor dbMapSplineColors[9] = {
    { 0x00, 0x00, 0xFF, 0xFF },
    { 0x00, 0xFF, 0x00, 0xFF },
    { 0x00, 0x00, 0x00, 0x00 },
    { 0x00, 0x00, 0x00, 0x00 },
    { 0x00, 0xFF, 0x00, 0xFF },
    { 0xFF, 0x00, 0x00, 0xFF },
    { 0xFF, 0x00, 0xFF, 0xFF },
    { 0x50, 0x50, 0x00, 0xFF },
    { 0xFF, 0x80, 0x00, 0xFF },
};
/* the range spline colours, { the pair's two splines, the midline } per state (dbMapSplineDrawRangeByState, dbMapSplineDrawPartial kinds 4 / 5) */
GXColor dbMapSplineRangeColors[6][2] = {
    { { 0xFF, 0xFF, 0x00, 0xFF }, { 0x00, 0xFF, 0xFF, 0xFF } },
    { { 0xFF, 0x00, 0x00, 0xFF }, { 0xFF, 0x00, 0xFF, 0xFF } },
    { { 0xEC, 0x54, 0x1E, 0xFF }, { 0xEC, 0x54, 0x1E, 0xFF } },
    { { 0x00, 0x54, 0x1E, 0xFF }, { 0x00, 0x54, 0x1E, 0xFF } },
    { { 0xFF, 0x00, 0x00, 0xFF }, { 0xFF, 0x00, 0xFF, 0xFF } },
    { { 0x00, 0x54, 0x1E, 0xFF }, { 0x00, 0x54, 0x1E, 0xFF } },
};

void dbMapSplineInit(void) {
    DbMap* g = &dbMap;
    u32 i;
    g->splKind = 0;
    g->front = 1;
    g->var_ct_report = 0;
    g->splId = 0;
    g->ctPointId = 0;
    g->range_group = 0;
    g->var_ct_draw_all = 0;
    for (i = 0; i < 3000; i++) {
        g->splBuff[i] = NULL;
    }
}

static inline s32 getCount(GrGlobal* p, DbMapSplineKind kind) {
    switch (kind) {
    case DBMAP_SPLINE_CONNECT:
        if (p->connect_spl != NULL) {
            return p->connect_spl->spline->num;
        }
        return 0;
    case DBMAP_SPLINE_CAMERA: {
        GrConnectSpl* q = p->connect_spl;
        BOOL f = FALSE;
        if (q != NULL && q->camera_spl != NULL) {
            f = TRUE;
        }
        if (f) {
            return q->camera_spl->num;
        }
        return 0;
    }
    case DBMAP_SPLINE_RANGE:
        if (p->range.data != NULL) {
            return p->range.data->pairNum;
        }
        return 0;
    case DBMAP_SPLINE_GRAVITY:
        if (p->data->spline_data->gravity != NULL) {
            return p->data->spline_data->gravity->list->num;
        }
        return 0;
    case DBMAP_SPLINE_AIRFLOW:
        if (p->data->spline_data->airflow != NULL) {
            return p->data->spline_data->airflow->list->num;
        }
        return 0;
    case DBMAP_SPLINE_CONVEYER:
        if (p->data->spline_data->conveyer != NULL) {
            return p->data->spline_data->conveyer->list->num;
        }
        return 0;
    case DBMAP_SPLINE_RAIL:
        if (p->data->spline_data->rail != NULL) {
            return p->data->spline_data->rail->num;
        }
        return 0;
    case DBMAP_SPLINE_KIND10:
        if (p->data->spline_data->x18 != NULL) {
            return p->data->spline_data->x18->num;
        }
        return 0;
    }
    return 0;
}

s32 dbMapSplineGetNum(GrGlobal* p, u32 kind) {
    return getCount(p, kind);
}

s32 dbMapSplineGetBuffId(GrGlobal* p, u32 kind, s32 idx) {
    s32 a0 = getCount(p, DBMAP_SPLINE_CONNECT);
    s32 a1 = a0 + getCount(p, DBMAP_SPLINE_CAMERA);
    s32 a2 = a1 + getCount(p, DBMAP_SPLINE_RANGE) * 3;
    s32 a3 = a2 + getCount(p, DBMAP_SPLINE_GRAVITY);
    s32 a4 = a3 + getCount(p, DBMAP_SPLINE_AIRFLOW);
    s32 a5 = a4 + getCount(p, DBMAP_SPLINE_CONVEYER);
    s32 a6 = a5 + getCount(p, DBMAP_SPLINE_RAIL);
    s32 a7 = a6 + getCount(p, DBMAP_SPLINE_KIND10);
    switch (kind) {
    case DBMAP_SPLINE_CONNECT:
        return idx;
    case DBMAP_SPLINE_CAMERA:
        return a0 + idx;
    case DBMAP_SPLINE_RANGE:
        return a1 + idx * 3;
    case DBMAP_SPLINE_GRAVITY:
        return a2 + idx;
    case DBMAP_SPLINE_AIRFLOW:
        return a3 + idx;
    case DBMAP_SPLINE_CONVEYER:
        return a4 + idx;
    case DBMAP_SPLINE_RAIL:
        return a5 + idx;
    case DBMAP_SPLINE_KIND10:
        return a6 + idx;
    }
    return 0;
}

/* dbMap: declared above */

void dbMapSplineInput(s32 port) {
    GrGlobal* gr;
    GrRangeData* a;
    s32 i;

    gr = grGlobalP;
    a = gr->range.data;
    if (gr->disp_spline) {
        if (db_ButtonsPressed(port) & 0x40) {
            if (++dbMap.splKind >= 11) {
                dbMap.splKind = 0;
            }
            dbMap.splId = 0;
        }
        if (db_ButtonsPressed(port) & 0x20) {
            dbMap.splId++;
            if (dbMap.splId >= getCount(gr, dbMap.splKind)) {
                dbMap.splId = 0;
            }
        }
    }
    if (gr->disp_range_ct) {
        if (db_ButtonsPressed(port) & 0x40) {
            if (db_ButtonsDown(port) & 0x200) {
                dbMap.ctPointId--;
                dbMap.front = 1;
                if (dbMap.ctPointId < 0) {
                    dbMap.ctPointId = grGetRangeCtNum() - 1;
                }
            } else {
                dbMap.ctPointId++;
                dbMap.front = 1;
                if (dbMap.ctPointId >= grGetRangeCtNum()) {
                    dbMap.ctPointId = 0;
                }
            }
            dbMap.var_ct_report = 1;
        }
        if (db_ButtonsPressed(port) & 0x20) {
            dbMap.front ^= 1;
            dbMap.var_ct_report = 1;
        }
        if (db_ButtonsPressed(port) & 0x400) {
            dbMap.var_ct_draw_all ^= 1;
        }
    }
    if (gr->disp_range_group) {
        if ((db_ButtonsPressed(port) & 0x40) && a != NULL) {
            dbMap.range_group++;
            for (i = 0; i < a->pairNum; i++) {
                if (dbMap.range_group == grGetRangeGroup(i)) {
                    break;
                }
            }
            if (i == a->pairNum) {
                dbMap.range_group = 0;
            }
        }
    }
}

static inline f32 getT(HSD_Spline* spl, s32 i) {
    if (spl->type == 0) {
        return spl->segLength[i];
    }
    return (f32)i / 255.0f;
}

static inline void GXPosVec(Vec3* v) {
    GXWGFifo.f32 = v->x;
    GXWGFifo.f32 = v->y;
    GXWGFifo.f32 = v->z;
}

static inline void fillKnotPoints(Vec3* pts, HSD_Spline* s) {
    s32 i;
    for (i = 0; i < s->numcv; i++) {
        splArcLengthPoint(&pts[i], s, s->segLength[i]);
    }
}
static inline void fillUniformPoints(Vec3* pts, HSD_Spline* s) {
    s32 i;
    for (i = 0; i < 256; i++) {
        splArcLengthPoint(&pts[i], s, (f32)i / 255.0f);
    }
}
void dbMapSplineDrawSpline(HSD_Spline* spl, GXColor* color, s32 buffId, s32 pass, f32 start_param, f32 end_param) {
    s32 ok;
    Vec3* pts;
    s32 i;
    s32 n;
    s32 i0;
    s32 i1;
    Vec3 p0;
    Vec3 p1;

    ok = buffId >= 0 && buffId < DbMap_SplBuff_NumMax;
    if (!ok) {
        __assert("dbmapspline.c", 0x116, "0 <= buffId && buffId < DbMap_SplBuff_NumMax");
    }
    ok = 0.0f <= start_param && end_param <= 1.0f && start_param <= end_param;
    if (!ok) {
        OSReport("start_param = %f, end_param = %f\n", start_param, end_param);
        __assert("dbmapspline.c", 0x117, "0.0F <= start_param && end_param <= 1.0F && start_param <= end_param");
    }
    if (dbMapIsColorPass(color, pass) == 0) {
        return;
    }
    GXSetChanMatColor(4, *color);
    GXSetLineWidth(0x10, 0);
    if (dbMap.splBuff[buffId] == NULL) {
        if (spl->type == 0) {
            pts = HSD_Alloc(spl->numcv * sizeof(Vec3));
            dbMap.splBuff[buffId] = pts;
            fillKnotPoints(pts, spl);
        } else {
            fillUniformPoints(dbMap.splBuff[buffId] = HSD_Alloc(256 * sizeof(Vec3)), spl);
        }
    }
    pts = dbMap.splBuff[buffId];
    if (spl->type == 0) {
        n = spl->numcv;
    } else {
        n = 256;
    }
    if (0.0f == start_param) {
        i0 = 0;
        p0 = pts[0];
    } else {
        splArcLengthPoint(&p0, spl, start_param);
        for (i = 0;; i++) {
            if (getT(spl, i) >= start_param) {
                break;
            }
        }
        i0 = i;
    }
    if (1.0f == end_param) {
        i1 = n - 1;
        p1 = pts[n - 1];
    } else {
        splArcLengthPoint(&p1, spl, end_param);
        for (i = n - 1;; i--) {
            if (getT(spl, i) <= end_param) {
                break;
            }
        }
        i1 = i;
    }
    GXSetPointSize(0x40, 0);
    GXBegin(0xB8, 0, 1);
    GXPosVec(&p0);
    GXSetPointSize(0x80, 0);
    GXBegin(0xB8, 0, 1);
    GXPosVec(&p1);
    if (i0 > i1) {
        GXBegin(0xA8, 0, 2);
        GXPosVec(&p0);
        GXPosVec(&p1);
    } else {
        GXBegin(0xA8, 0, 2);
        GXPosVec(&p0);
        GXPosition3f32(pts[i0].x, pts[i0].y, pts[i0].z);
        for (i = i0; i < i1; i++) {
            GXBegin(0xA8, 0, 2);
            GXPosition3f32(pts[i].x, pts[i].y, pts[i].z);
            GXPosition3f32(pts[i + 1].x, pts[i + 1].y, pts[i + 1].z);
        }
        GXBegin(0xA8, 0, 2);
        GXPosition3f32(pts[i1].x, pts[i1].y, pts[i1].z);
        GXPosVec(&p1);
    }
}

void dbMapSplineDrawRange(GrGlobal* gp, s32 idx, GXColor* colors, s32 arg3, s32 pass, f32 f1, f32 f2) {
    s32 base = dbMapSplineGetBuffId(gp, DBMAP_SPLINE_RANGE, idx);
    if (arg3 != 0) {
        dbMapSplineDrawSpline(grInlGetLeftRangeSpline(gp, idx), colors, base, pass, f1, f2);
        dbMapSplineDrawSpline(grInlGetRightRangeSpline(gp, idx), colors, base + 1, pass, f1, f2);
    }
    dbMapSplineDrawSpline(&grInlGetRangeSpline(&gp->range, idx)->spline, &colors[1], base + 2, pass, f1, f2);
}

static void dbMapSplineDrawRangeByState(GrGlobal* gp, s32 idx, s32 arg2, GXColor* colors, s32 pass, f32 f1, f32 f2) {
    if (colors != NULL) {
        dbMapSplineDrawRange(gp, idx, colors, arg2, pass, f1, f2);
    } else if (grrangespline_IsSplineEnabled(gp, idx) == 0) {
        dbMapSplineDrawRange(gp, idx, dbMapSplineRangeColors[1], arg2, pass, f1, f2);
    } else if (fn_800CF600(idx) != 0) {
        dbMapSplineDrawRange(gp, idx, dbMapSplineRangeColors[2], arg2, pass, f1, f2);
    } else if (fn_800CF66C(idx) != 0) {
        dbMapSplineDrawRange(gp, idx, dbMapSplineRangeColors[3], arg2, pass, f1, f2);
    } else {
        dbMapSplineDrawRange(gp, idx, dbMapSplineRangeColors[0], arg2, pass, f1, f2);
    }
}

void dbMapSetupLineRender(void) {
    f32 mtx[3][4];
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), mtx);
    GXLoadPosMtxImm(mtx, 0);
    GXSetCurrentMtx(0);
    dbMapSetupRenderUnlit(0);
}

void dbMapSplineDraw(struct GrGlobal* a, s32 b, s32 c, s32 d) {
    dbMapSplineDrawPartial(a, b, c, d, 0.0f, 1.0f);
}

/* the course spline idx (GrConnectSpl.spline) */
static inline HSD_Spline* getCourseSpline(GrConnectSpl* connect_spl, s32 idx)
{
    GrSplineData* list = connect_spl->spline;
    HSD_Spline* spl = grInlGetSpline(list, idx);

    return spl;
}

void dbMapSplineDrawPartial(GrGlobal* p, u32 kind, s32 idx, s32 pass, f32 t0, f32 t1) {
    Mtx mtx;
    GrConnectSpl* c;
    GrSplData* o;
    GrSplineData* a;
    struct HSD_Spline* spl;

    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), mtx);
    GXLoadPosMtxImm(mtx, 0);
    GXSetCurrentMtx(0);
    dbMapSetupRenderUnlit(0);
    switch (kind) {
    case DBMAP_SPLINE_CONNECT:
        c = p->connect_spl;
        if (c != NULL) {
            spl = getCourseSpline(c, idx);
            dbMapSplineDrawSpline(spl, &dbMapSplineColors[0], dbMapSplineGetBuffId(p, DBMAP_SPLINE_CONNECT, idx), pass, t0, t1);
        }
        break;
    case DBMAP_SPLINE_CAMERA:
        c = p->connect_spl;
        if (c != NULL) {
            a = c->camera_spl;
            if (a != NULL) {
                spl = grInlGetSpline(a, idx);
                dbMapSplineDrawSpline(spl, &dbMapSplineColors[1], dbMapSplineGetBuffId(p, DBMAP_SPLINE_CAMERA, idx), pass, t0, t1);
            }
        }
        break;
    case DBMAP_SPLINE_RANGE:
        if (p->range.data != NULL) {
            dbMapSplineDrawRangeByState(p, idx, 1, 0, pass, t0, t1);
        }
        break;
    case 3:
        if (p->range.data != NULL) {
            dbMapSplineDrawRangeByState(p, idx, 0, 0, pass, t0, t1);
        }
        break;
    case 4:
        if (p->range.data != NULL) {
            dbMapSplineDrawRangeByState(p, idx, 1, dbMapSplineRangeColors[4], pass, t0, t1);
        }
        break;
    case 5:
        if (p->range.data != NULL) {
            dbMapSplineDrawRangeByState(p, idx, 1, dbMapSplineRangeColors[5], pass, t0, t1);
        }
        break;
    case DBMAP_SPLINE_GRAVITY:
        o = p->data->spline_data->gravity;
        if (o != NULL) {
            spl = grInlGetSpline(o->list, idx);
            dbMapSplineDrawSpline(spl, &dbMapSplineColors[4], dbMapSplineGetBuffId(p, DBMAP_SPLINE_GRAVITY, idx), pass, t0, t1);
        }
        break;
    case DBMAP_SPLINE_AIRFLOW:
        o = p->data->spline_data->airflow;
        if (o != NULL) {
            spl = grInlGetSpline(o->list, idx);
            dbMapSplineDrawSpline(spl, &dbMapSplineColors[5], dbMapSplineGetBuffId(p, DBMAP_SPLINE_AIRFLOW, idx), pass, t0, t1);
        }
        break;
    case DBMAP_SPLINE_CONVEYER:
        o = p->data->spline_data->conveyer;
        if (o != NULL) {
            spl = grInlGetSpline(o->list, idx);
            dbMapSplineDrawSpline(spl, &dbMapSplineColors[6], dbMapSplineGetBuffId(p, DBMAP_SPLINE_CONVEYER, idx), pass, t0, t1);
        }
        break;
    case DBMAP_SPLINE_RAIL:
        a = p->data->spline_data->rail;
        if (a != NULL) {
            spl = grInlGetSpline(a, idx);
            dbMapSplineDrawSpline(spl, &dbMapSplineColors[7], dbMapSplineGetBuffId(p, DBMAP_SPLINE_RAIL, idx), pass, t0, t1);
        }
        break;
    case DBMAP_SPLINE_KIND10:
        a = p->data->spline_data->x18;
        if (a != NULL) {
            spl = grInlGetSpline(a, idx);
            dbMapSplineDrawSpline(spl, &dbMapSplineColors[8], dbMapSplineGetBuffId(p, DBMAP_SPLINE_KIND10, idx), pass, t0, t1);
        }
        break;
    }
}

void dbMapSplineDrawAll(HSD_GObj* gobj, s32 pass) {
    GrGlobal* p = gobj->user_data;
    s32 i3;
    s32 i7;
    s32 i4;
    s32 i6;
    GrRangeData* q;
    s32 i5;
    s32 i2;
    s32 i1;
    s32 i0;

    if (p->connect_spl != NULL) {
        for (i0 = 0; i0 < p->connect_spl->spline->num; i0++) {
            dbMapSplineDraw(p, 0, i0, pass);
        }
    }
    if (p->connect_spl != NULL && p->connect_spl->camera_spl != NULL) {
        for (i1 = 0; i1 < p->connect_spl->camera_spl->num; i1++) {
            dbMapSplineDraw(p, 1, i1, pass);
        }
    }
    q = p->range.data;
    if (q != NULL) {
        for (i2 = 0; i2 < q->pairNum; i2++) {
            dbMapSplineDraw(p, 2, i2, pass);
        }
    }
    if (p->data->spline_data->gravity != NULL) {
        for (i3 = 0; i3 < p->data->spline_data->gravity->list->num; i3++) {
            dbMapSplineDraw(p, 6, i3, pass);
        }
    }
    if (p->data->spline_data->airflow != NULL) {
        for (i4 = 0; i4 < p->data->spline_data->airflow->list->num; i4++) {
            dbMapSplineDraw(p, 7, i4, pass);
        }
    }
    if (p->data->spline_data->conveyer != NULL) {
        for (i5 = 0; i5 < p->data->spline_data->conveyer->list->num; i5++) {
            dbMapSplineDraw(p, 8, i5, pass);
        }
    }
    if (p->data->spline_data->rail != NULL) {
        for (i6 = 0; i6 < p->data->spline_data->rail->num; i6++) {
            dbMapSplineDraw(p, 9, i6, pass);
        }
    }
    if (p->data->spline_data->x18 != NULL) {
        for (i7 = 0; i7 < p->data->spline_data->x18->num; i7++) {
            dbMapSplineDraw(p, 10, i7, pass);
        }
    }
}

void dbMapSplineDrawSelected(HSD_GObj* gobj, s32 pass) {
    dbMapSplineDrawPartial(gobj->user_data, dbMap.splKind, dbMap.splId, pass,
                0.0f, 1.0f);
}

void dbMapSplineDrawRanges(HSD_GObj* gobj, s32 pass) {
    GrGlobal* p = gobj->user_data;
    GrRangeData* q = p->range.data;
    s32 i;
    if (q != NULL) {
        for (i = 0; i < q->pairNum; i++) {
            dbMapSplineDrawPartial(p, 2, i, pass, 0.0f, 1.0f);
        }
    }
}

void dbMapSplineDrawCtPoint(HSD_GObj* gobj, s32 pass)
{
    GrGlobal* o = gobj->user_data;
    s32 i;
    GrRangeData* arr = o->range.data;

    if (arr != NULL) {
        if (dbMap.var_ct_draw_all) {
            for (i = 0; i < arr->pairNum; i++) {
                dbMapSplineDrawPartial(o, 2, i, pass, 0.0f, 1.0f);
            }
        } else {
            GrRangeCtPoint* g = grInlGetRangeCtPoint(&o->range, dbMap.ctPointId);
            GrRangeConnect* it;
            if (dbMap.var_ct_report) {
                OSReport("ct_point_id = %d, front = %d\n", dbMap.ctPointId, dbMap.front);
            }
            for (i = 0; i < g->connect_num; i++) {
                it = g->connect[i];
                if (dbMap.front == (it->local_param < it->other_end->local_param)) {
                    dbMapSplineDrawPartial(o, 2, it->spl_id, pass, 0.0f, 1.0f);
                    if (dbMap.var_ct_report) {
                        OSReport("spl_id = %d\n", it->spl_id);
                    }
                }
            }
        }
    }
    dbMap.var_ct_report = 0;
}

void dbMapSplineDrawRangeGroup(HSD_GObj* gobj, s32 pass) {
    GrGlobal* p = gobj->user_data;
    GrRangeData* q = p->range.data;
    s32 i;
    if (q != NULL) {
        for (i = 0; i < q->pairNum; i++) {
            if (dbMap.range_group == grGetRangeGroup(i)) {
                dbMapSplineDrawPartial(p, 2, i, pass, 0.0f, 1.0f);
            }
        }
    }
}

GXColor* dbMapSplineGetColor(s32 kind) {
    return &dbMapSplineColors[kind];
}

void dbKdtreeDrawSplineSeg(HSD_GObj* gobj, s32 id, s32 pass) {
    GrGlobal* p = gobj->user_data;
    GrConnectSpl* connect_spl = p->connect_spl;
    HSD_Spline* e;
    u16 b;
    f32* data;
    if (connect_spl == NULL) {
        __assert("dbmapspline.c", 0x2E4, "connect_spl");
    }
    e = grInlGetSpline(connect_spl->spline, p->spl_segs[id][0]);
    b = p->spl_segs[id][1];
    data = e->segLength;
    dbMapSplineDrawPartial(p, 0, p->spl_segs[id][0], pass, data[b], (&data[b])[1]);
}

void dbKdtreeDrawRangeSeg(HSD_GObj* gobj, s32 id, s32 pass) {
    GrGlobal* p = gobj->user_data;
    GrRangeSpline* e = grInlGetRangeSpline(&p->range, p->range_segs[id][0]);
    u16 b = p->range_segs[id][1];
    f32* data = e->spline.segLength;
    dbMapSplineDrawPartial(p, 2, p->range_segs[id][0], pass, data[b], (&data[b])[1]);
}

