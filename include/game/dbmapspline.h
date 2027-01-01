#ifndef GAME_DBMAPSPLINE_H
#define GAME_DBMAPSPLINE_H

/*
 * dbmapspline.c: the debug map spline viewer.
 * + the five GObj display procs of 0x800A1BF8..0x800A2138 (struct HSD_GObj forward-declared here).
 */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/gxcolor.h"

struct HSD_GObj;
struct HSD_Spline;
struct GrGlobal;

/* the spline kinds of the viewer (DbMap.splKind), after the ground data each one reads (dbMapSplineGetNum); 3 to 5 have no count */
typedef enum DbMapSplineKind {
    DBMAP_SPLINE_CONNECT = 0,
    DBMAP_SPLINE_CAMERA = 1,
    DBMAP_SPLINE_RANGE = 2,
    DBMAP_SPLINE_GRAVITY = 6,
    DBMAP_SPLINE_AIRFLOW = 7,
    DBMAP_SPLINE_CONVEYER = 8,
    DBMAP_SPLINE_RAIL = 9,
    DBMAP_SPLINE_KIND10 = 10
} DbMapSplineKind;

#ifdef __cplusplus
extern "C" {
#endif

void dbMapSplineDraw(struct GrGlobal* a, s32 b, s32 c, s32 d);
void dbMapSplineDrawPartial(struct GrGlobal* p, u32 kind, s32 idx, s32 pass, f32 t0, f32 t1);
/* the spline display procs (GObj render callbacks, gobj->user_data = the ground; grGX calls them) */
void dbMapSplineDrawAll(struct HSD_GObj* gobj, s32 pass);
void dbMapSplineDrawSelected(struct HSD_GObj* gobj, s32 pass);
void dbMapSplineDrawRanges(struct HSD_GObj* gobj, s32 pass);
void dbMapSplineDrawCtPoint(struct HSD_GObj* gobj, s32 pass);
void dbMapSplineDrawRangeGroup(struct HSD_GObj* gobj, s32 pass);

void dbMapSplineInit(void);
s32 dbMapSplineGetNum(struct GrGlobal* p, u32 kind);
void dbMapSplineInput(s32 port);
void dbMapSetupLineRender(void);
GXColor* dbMapSplineGetColor(s32 kind);
void dbKdtreeDrawSplineSeg(struct HSD_GObj* gobj, s32 id, s32 pass);
void dbKdtreeDrawRangeSeg(struct HSD_GObj* gobj, s32 id, s32 pass);

s32 dbMapSplineGetBuffId(struct GrGlobal* p, u32 kind, s32 idx);
void dbMapSplineDrawSpline(struct HSD_Spline* spl, GXColor* color, s32 buffId, s32 pass, f32 start_param, f32 end_param);
void dbMapSplineDrawRange(struct GrGlobal* gp, s32 idx, GXColor* colors, s32 arg3, s32 pass, f32 f1, f32 f2);

#ifdef __cplusplus
}
#endif

#endif
