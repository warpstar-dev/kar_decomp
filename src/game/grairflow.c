#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "game/lbvector.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/spline.h"
#include "game/grglobal.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/objalloc.h"
#include "game/grairflow.h"
#include "game/grcommon.h"
#include "game/lbspline.h"
#include "game/vecinline.h"

/* ground object list (stc_grObj) */

typedef f32 (*AirflowFunc)(HSD_GObj*, AirflowData*, Vec3*, Vec3*);

void grairflow_InitStageZones(GrGlobal* gp)
{
    GrColl* list = &grGlobalP->coll;
    s32 i;
    GrCollZone* o;
    GrAirZoneParam* d;

    for (i = 0; (u32)i < 10; i++) {
        gp->airflowAll.zone[i].timer = 0;
        gp->airflowAll.zone[i].cur = 0;
        gp->airflowAll.zone[i].next = 0;
    }
    i = 0;
    gp->airflowAll.zoneNum = 0;
    for (; i < list->zone_num; i++) {
        o = &list->zone[i];
        if (grGetKindCZK(o->face[0].kind) == 0xB) {
            d = o->airflow;
            gp->airflowAll.zone[d->idx].zoneId = i;
            if (d->num > 1) {
                gp->airflowAll.zone[i].next = 1;
            }
            gp->airflowAll.zoneNum++;
            if (gp->airflowAll.zoneNum >= 10) {
                __assert("grairflow.c", 0x37, "gp->airflowAll.zoneNum < GrAirZone_Num");
            }
        }
    }
}

void grairflow_StepZoneAnimation(GrGlobal* gp)
{
    GrColl* list = &grGlobalP->coll;
    s32 i;
    GrAirZone* e;
    GrAirZoneParam* d;

    for (i = 0; i < gp->airflowAll.zoneNum; i++) {
        e = &gp->airflowAll.zone[i];
        if (e->next != e->cur) {
            d = list->zone[e->zoneId].airflow;
            e->timer++;
            if (e->timer >= d->steps[e->cur].time) {
                e->timer = 0;
                e->cur++;
                if (e->cur >= d->num) {
                    e->cur = 0;
                }
                e->next++;
                if (e->next >= d->num) {
                    e->next = 0;
                }
            }
        }
    }
}

static inline GrData4* getPar(GrGlobal* o) { return o->data->stage_node; }

void grairflow_AddPosAirflow(GrGlobal* gp, Vec3* pos, Vec3* out)
{
    f32 d;
    GrDistRange* r;
    Vec3 v;
    GrData4* par;
    f32 s;
    Vec3* p;
    GrPosHdr* cnt = gp->data->postbl->airflow;
    s32 i;

    if (cnt != NULL) {
        par = getPar(gp);
        for (i = 0; i < cnt->count; i++) {
            d = PSVECDistance(pos, &gp->airflowpos[i].pos);
            r = &par->airflow_pos_range[i];
            if (d < r->dist) {
                p = &gp->airflowpos[i].pos;
                s = r->min + d * (r->max - r->min) / r->dist;
                v.x = pos->x - p->x;
                v.y = pos->y - p->y;
                v.z = pos->z - p->z;
                lbvector_NormalizeWithAxisFallback(&v, &v);
                v.x *= s;
                v.y *= s;
                v.z *= s;
                out->x = v.x + out->x;
                out->y = v.y + out->y;
                out->z = v.z + out->z;
            }
        }
    }
}

void grairflow_AddSplineAirflow(GrGlobal* gp, Vec3* pos, Vec3* out)
{
    Vec3 pt;
    f32 tmpParam;
    Vec3 v;
    f32 s;
    GrData* info = gp->data;
    GrData4* par;
    GrSplData* data = info->spline_data->airflow;
    s32 i;
    f32 d;
    HSD_Spline* spl;
    GrDistRange* r;

    if (data != NULL) {
        par = getPar(gp);
        for (i = 0; i < data->list->num; i++) {
            spl = data->list->data[i];
            tmpParam = splArcLengthNearestParameter(spl, pos, data->wrap);
            if (-1.0f == tmpParam) {
                __assert("grairflow.c", 0xAE, "tmpParam != -1.0F");
            }
            if (tmpParam > 0.0f && tmpParam < 1.0f) {
                splArcLengthPoint(&pt, spl, tmpParam);
                d = PSVECDistance(pos, &pt);
                r = &par->airflow_spline_range[i];
                if (d < r->dist) {
                    s = r->min + d * (r->max - r->min) / r->dist;
                    v.x = pos->x - pt.x;
                    v.y = pos->y - pt.y;
                    v.z = pos->z - pt.z;
                    lbvector_NormalizeWithAxisFallback(&v, &v);
                    v.x *= s;
                    v.y *= s;
                    v.z *= s;
                    out->x = v.x + out->x;
                    out->y = v.y + out->y;
                    out->z = v.z + out->z;
                }
            }
        }
    }
}

static AirflowFunc var_airflowFuncs[4] = {
    grairflow_CalcPointForce,
    grairflow_CalcLineSpreadForce,
    grairflow_CalcLineParallelForce,
    NULL,
};

HSD_GObj* grairflow_CreateExternalGobj(HSD_GObj* owner)
{
    HSD_GObj* gobj = GObj_Create(Gm_GObj_Id_Airflow, 6, 0);
    AirflowData* d;

    GObj_InitUserData(gobj, 0xD, grairflow_FreeExternalUserdata, HSD_ObjAlloc(&grairflow_external_objalloc_data));
    d = gobj->user_data;
    d->owner = owner;
    d->kind = -1;
    d->dist = 0.0f;
    d->min = 0.0f;
    d->max = 0.0f;
    return gobj;
}

#define ASSERT_AIRFLOW(line, gobj) \
    if (HSD_GObjGetId(gobj) != Gm_GObj_Id_Airflow) { \
        __assert("grairflow.c", line, "HSD_GObjGetId(gobj) == Gm_GObj_Id_Airflow"); \
    }

void grairflow_SetExternalPoint(HSD_GObj* gobj, Vec3* a)
{
    AirflowData* d;

    ASSERT_AIRFLOW(0x116, gobj);
    d = gobj->user_data;
    d->v0 = *a;
    d->kind = GrAirflowExKind_Point;
}

void grairflow_SetExternalLineSpread(HSD_GObj* gobj, Vec3* a, Vec3* b)
{
    AirflowData* d;

    ASSERT_AIRFLOW(0x13A, gobj);
    d = gobj->user_data;
    d->v0 = *a;
    d->v1 = *b;
    d->kind = GrAirflowExKind_LineSpread;
}

void grairflow_SetExternalLineParallel(HSD_GObj* gobj, Vec3* a, Vec3* b)
{
    AirflowData* d;

    ASSERT_AIRFLOW(0x145, gobj);
    d = gobj->user_data;
    d->v0 = *a;
    d->v1 = *b;
    d->kind = GrAirflowExKind_LineParallel;
}

void grairflow_SetExternalStarSlip(HSD_GObj* gobj, Vec3* a, Vec3* b)
{
    AirflowData* d;

    ASSERT_AIRFLOW(0x150, gobj);
    d = gobj->user_data;
    d->v0 = *a;
    d->v1 = *b;
    d->kind = GrAirflowExKind_StarSlip;
}

void grairflow_SetPointStrengthRange(HSD_GObj* gobj, f32 min, f32 max)
{
    AirflowData* airflowEx;

    ASSERT_AIRFLOW(0x167, gobj);
    airflowEx = gobj->user_data;
    if (airflowEx->kind != GrAirflowExKind_Point) {
        __assert("grairflow.c", 0x16B, "airflowEx->kind == GrAirflowExKind_Point");
    }
    airflowEx->min = min;
    airflowEx->max = max;
}

void grairflow_SetLineSpreadStrengthRange(HSD_GObj* gobj, f32 min, f32 max)
{
    AirflowData* airflowEx;

    ASSERT_AIRFLOW(0x179, gobj);
    airflowEx = gobj->user_data;
    if (airflowEx->kind != GrAirflowExKind_LineSpread) {
        __assert("grairflow.c", 0x17D, "airflowEx->kind == GrAirflowExKind_LineSpread");
    }
    airflowEx->min = min;
    airflowEx->max = max;
}

void grairflow_SetLineParallelStrengthRange(HSD_GObj* gobj, f32 min, f32 max)
{
    AirflowData* airflowEx;

    ASSERT_AIRFLOW(0x18B, gobj);
    airflowEx = gobj->user_data;
    if (airflowEx->kind != GrAirflowExKind_LineParallel) {
        __assert("grairflow.c", 0x18F, "airflowEx->kind == GrAirflowExKind_LineParallel");
    }
    airflowEx->min = min;
    airflowEx->max = max;
}

void grairflow_SetStarSlipStrengthRange(HSD_GObj* gobj, f32 min, f32 max)
{
    AirflowData* airflowEx;

    ASSERT_AIRFLOW(0x19D, gobj);
    airflowEx = gobj->user_data;
    if (airflowEx->kind != GrAirflowExKind_StarSlip) {
        __assert("grairflow.c", 0x1A1, "airflowEx->kind == GrAirflowExKind_StarSlip");
    }
    airflowEx->min = min;
    airflowEx->max = max;
}

void grairflow_SetPointRadius(HSD_GObj* gobj, f32 dist)
{
    AirflowData* airflowEx;

    ASSERT_AIRFLOW(0x1B9, gobj);
    airflowEx = gobj->user_data;
    if (airflowEx->kind != GrAirflowExKind_Point) {
        __assert("grairflow.c", 0x1BD, "airflowEx->kind == GrAirflowExKind_Point");
    }
    airflowEx->dist = dist;
}

void grairflow_SetLineSpreadRadius(HSD_GObj* gobj, f32 dist)
{
    AirflowData* airflowEx;

    ASSERT_AIRFLOW(0x1CB, gobj);
    airflowEx = gobj->user_data;
    if (airflowEx->kind != GrAirflowExKind_LineSpread) {
        __assert("grairflow.c", 0x1CF, "airflowEx->kind == GrAirflowExKind_LineSpread");
    }
    airflowEx->dist = dist;
}

void grairflow_SetLineParallelRadius(HSD_GObj* gobj, f32 dist)
{
    AirflowData* airflowEx;

    ASSERT_AIRFLOW(0x1DD, gobj);
    airflowEx = gobj->user_data;
    if (airflowEx->kind != GrAirflowExKind_LineParallel) {
        __assert("grairflow.c", 0x1E1, "airflowEx->kind == GrAirflowExKind_LineParallel");
    }
    airflowEx->dist = dist;
}

void grairflow_SetStarSlipRadius(HSD_GObj* gobj, f32 dist)
{
    AirflowData* airflowEx;

    ASSERT_AIRFLOW(0x1EF, gobj);
    airflowEx = gobj->user_data;
    if (airflowEx->kind != GrAirflowExKind_StarSlip) {
        __assert("grairflow.c", 0x1F3, "airflowEx->kind == GrAirflowExKind_StarSlip");
    }
    airflowEx->dist = dist;
}

void grairflow_FreeExternalUserdata(void* data)
{
    HSD_ObjFree(&grairflow_external_objalloc_data, data);
}

void grairflow_ApplyExternalAirflow(HSD_GObj* gobj, Vec3* pos, Vec3* out)
{
    Vec3 best = { 0.0f, 0.0f, 0.0f };
    f32 max = 0.0f;
    HSD_GObj* airflow;
    AirflowFunc fn;
    Vec3 v;
    f32 f;
    AirflowData* d;

    for (airflow = HSD_GObjPLinkHead[6]; airflow != NULL; airflow = airflow->next) {
        ASSERT_AIRFLOW(0x218, airflow);
        d = airflow->user_data;
        fn = var_airflowFuncs[d->kind];
        if (fn != NULL) {
            f = fn(gobj, d, pos, &v);
            if (__fabs(f) > __fabs(max)) {
                max = f;
                best = v;
            }
        }
    }
    if (!lbEqZero(max)) {
        best.x *= max;
        best.y *= max;
        best.z *= max;
        out->x += best.x;
        out->y += best.y;
        out->z += best.z;
    }
}

f32 grairflow_GetBestStarSlipForce(HSD_GObj* gobj, Vec3* pos, Vec3* out)
{
    Vec3 best = { 0.0f, 0.0f, 0.0f };
    f32 max = 0.0f;
    HSD_GObj* airflow;
    AirflowData* d;
    Vec3 v;
    f32 f;

    for (airflow = HSD_GObjPLinkHead[6]; airflow != NULL; airflow = airflow->next) {
        ASSERT_AIRFLOW(0x24F, airflow);
        d = airflow->user_data;
        if (d->kind == GrAirflowExKind_StarSlip) {
            f = grairflow_CalcStarSlipForce(gobj, d, pos, &v);
            if (__fabs(f) > __fabs(max)) {
                max = f;
                best = v;
            }
        }
    }
    if (!lbEqZero(max)) {
        *out = best;
        return max;
    }
    return 0.0f;
}

f32 grairflow_CalcPointForce(HSD_GObj* gobj, AirflowData* d, Vec3* pos, Vec3* out)
{
    f32 dist;
    f32 s;
    Vec3 v;

    dist = PSVECDistance(pos, &d->v0);
    if (dist <= d->dist) {
        s = d->min + dist * (d->max - d->min) / d->dist;
        v.x = pos->x - d->v0.x;
        v.y = pos->y - d->v0.y;
        v.z = pos->z - d->v0.z;
        lbvector_NormalizeWithAxisFallback(&v, out);
        if (!lbEqZero(s)) {
            return s;
        }
        return 0.0f;
    }
    return 0.0f;
}

f32 grairflow_CalcLineSpreadForce(HSD_GObj* gobj, AirflowData* d, Vec3* pos, Vec3* out)
{
    f32 t;
    f32 m;
    f32 s;
    Vec3 v;

    t = grProjectPointOnLine(&d->v0, &d->v1, pos, &v);
    if (t >= 0.0f && t <= 1.0f) {
        m = PSVECMag(&v);
        if (m < d->dist) {
            s = d->min + m * (d->max - d->min) / d->dist;
            lbvector_NormalizeWithAxisFallback(&v, out);
            if (!lbEqZero(s)) {
                return s;
            }
            return 0.0f;
        }
    }
    return 0.0f;
}

f32 grairflow_CalcLineParallelForce(HSD_GObj* gobj, AirflowData* d, Vec3* pos, Vec3* out)
{
    f32 t;
    f32 s;
    Vec3 v;

    t = grProjectPointOnLine(&d->v0, &d->v1, pos, &v);
    if (t >= 0.0f && t <= 1.0f) {
        if (PSVECMag(&v) < d->dist) {
            s = d->min + t * (d->max - d->min);
            v.x = d->v1.x - d->v0.x;
            v.y = d->v1.y - d->v0.y;
            v.z = d->v1.z - d->v0.z;
            lbvector_NormalizeWithAxisFallback(&v, out);
            if (!lbEqZero(s)) {
                return s;
            }
            return 0.0f;
        }
    }
    return 0.0f;
}

f32 grairflow_CalcStarSlipForce(HSD_GObj* gobj, AirflowData* d, Vec3* pos, Vec3* out)
{
    f32 t;
    f32 s;
    Vec3 v;

    if (gobj != d->owner) {
        t = grProjectPointOnLine(&d->v0, &d->v1, pos, &v);
        if (t >= 0.0f && t <= 1.0f) {
            if (PSVECMag(&v) < d->dist) {
                s = d->min + t * (d->max - d->min);
                v.x = d->v1.x - d->v0.x;
                v.y = d->v1.y - d->v0.y;
                v.z = d->v1.z - d->v0.z;
                lbvector_NormalizeWithAxisFallback(&v, out);
                if (!lbEqZero(s)) {
                    return s;
                }
                return 0.0f;
            }
        }
    }
    return 0.0f;
}

s32 grairflow_CountExternalGobjs(void)
{
    HSD_GObj* gobj;
    s32 n = 0;

    for (gobj = HSD_GObjPLinkHead[6]; gobj != NULL; gobj = gobj->next) {
        ASSERT_AIRFLOW(0x327, gobj);
        n++;
    }
    return n;
}
