#ifndef GAME_GRLIB2_H
#define GAME_GRLIB2_H

/* grlib2.c: the course spline queries of the cameras. The result type's name is the bound its assert gives
 * ("result->num < GrCameraSplineResult_Max"); the getters assert under "grlib2.h" at the lines given. */

#include "types.h"
#include "sysdolphin/baselib/debug.h"

struct HSD_Spline;

#define GrCameraSplineResult_Max 15

/* the splines a query found and the parameter on each */
typedef struct GrCameraSplineResult {
    struct {
        struct HSD_Spline* spl;
        f32 t;
    } e[GrCameraSplineResult_Max];
    s32 num;
} GrCameraSplineResult;

/* 0x2C */
static inline struct HSD_Spline* grGetCameraSplineResultSpl(GrCameraSplineResult* result, s32 index)
{
    if (index >= result->num) {
        __assert("grlib2.h", 0x2C, "index < result->num");
    }
    return result->e[index].spl;
}

/* 0x37 */
static inline f32 grGetCameraSplineResultT(GrCameraSplineResult* result, s32 index)
{
    if (index >= result->num) {
        __assert("grlib2.h", 0x37, "index < result->num");
    }
    return result->e[index].t;
}

void grGetCameraSplines(s32 id, GrCameraSplineResult* result, f32 t, f32 d);

#endif
