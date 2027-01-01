#include "types.h"
#include "game/grglobal.h"
#include "sysdolphin/baselib/spline.h"
#include "sysdolphin/baselib/debug.h"
#include "game/lbspline.h"
#include "game/grcommon.h"
#include "game/grlib2.h"

static inline void WList_Add(GrCameraSplineResult* result, HSD_Spline* obj, f32 w)
{
    if (result->num >= GrCameraSplineResult_Max) {
        __assert("grlib2.c", 0x1D, "result->num < GrCameraSplineResult_Max");
    }
    result->e[result->num].spl = obj;
    result->e[result->num].t = w;
    result->num++;
}
static inline s32 __ir32(s32 v) { return v; }

static inline GrSplineData* __ir4(GrSplineData* v) { return v; }
static void grCollectCameraSplines(GrConnectSpl* m, s32 idx, HSD_Spline* obj, GrCameraSplineResult* list, s32 flag, f32 f1, f32 f2)
{
    GrSplineData* arr = m->spline;
    s32 i;
    s32 seg;
    f32 w;

    if (flag == 0 && grInlGetCameraSplNum(m, idx) != 0) {
        for (i = 0; i < grInlGetCameraSplNum(m, idx); i++) {
            GrSplineData* a14;
            if (m->cameraSplCt == NULL) {
                __assert("grcommon.h", 0xA0, "connect_spl->cameraSplCt");
            }
            a14 = __ir4(m->camera_spl);
            grCollectCameraSplines(m, idx, grInlGetSpline(a14, m->cameraSplCt[idx].ids[i]), list, 1, f1, f2);
        }
        return;
    }
    f1 = splArcLengthAdvance(obj, 0, 0, f1, f2);
    if (f1 < 0.0f) {
        w = obj->totalLength * -f1;
        seg = m->spl_ends[idx].start;
    } else if (f1 > 1.0f) {
        w = obj->totalLength * (f1 - 1.0f);
        seg = m->spl_ends[idx].end;
    } else {
        WList_Add(list, obj, f1);
        return;
    }
    if (m->ct_spls[seg].num == 1) {
        if (seg == m->spl_ends[idx].start) {
            WList_Add(list, obj, 0.0f);
        } else {
            WList_Add(list, obj, 1.0f);
        }
        return;
    }
    f1 = (-w);
    for (i = 0; i < m->ct_spls[seg].num; i++) {
        s32 k = __ir32(m->ct_spls[seg].ids[i]);
        HSD_Spline* o = grInlGetSpline(arr, k);
        if (idx != k) {
            if (seg == m->spl_ends[k].start) {
                grCollectCameraSplines(m, k, o, list, 0, 0.0f, w);
            } else {
                grCollectCameraSplines(m, k, o, list, 0, 1.0f, f1);
            }
        }
    }
}

void grGetCameraSplines(s32 id, GrCameraSplineResult* result, f32 t, f32 d)
{
    GrConnectSpl* connect_spl = grGlobalP->connect_spl;
    GrSplineData* arr;
    HSD_Spline* obj;

    if (connect_spl == NULL) {
        __assert("grlib2.c", 0x82, "connect_spl");
    }
    arr = connect_spl->spline;
    obj = arr->data[id];
    result->num = 0;
    if (arr->num == 1) {
        WList_Add(result, obj, splArcLengthAdvance(obj, connect_spl->loop, 1, t, d));
        return;
    }
    grCollectCameraSplines(connect_spl, id, obj, result, 0, t, d);
    if (result->num == 0) {
        __assert("grlib2.c", 0x90, "result->num != 0");
    }
}
