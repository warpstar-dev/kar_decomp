#ifndef _GAME_GRAIRFLOW_H_
#define _GAME_GRAIRFLOW_H_

/*
 * grairflow (0x800E6BCC-0x800E8000; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"

#define Gm_GObj_Id_Airflow 0xD
/* The user data of an external airflow GObj (Gm_GObj_Id_Airflow, grairflow_external_objalloc_data): the
 * grairflow_SetExternal* setters fill it, grairflow_Calc*Force read it by `kind`, and the debug viewer
 * (dbmapgravity.c dbMapGravityDrawAirflow) draws it. HAL calls it airflowEx (grairflow.c asserts "airflowEx->kind ==
 * GrAirflowExKind_Point" ..). */
/* AirflowData.kind (the enum words of grairflow.c's setter asserts; grairflow_CreateExternalGobj starts at -1) */
enum {
    GrAirflowExKind_Point = 0,        /* grairflow_SetExternalPoint: a sphere around v0 */
    GrAirflowExKind_LineSpread = 1,   /* grairflow_SetExternalLineSpread: away from the segment v0..v1 */
    GrAirflowExKind_LineParallel = 2, /* grairflow_SetExternalLineParallel: along the segment */
    GrAirflowExKind_StarSlip = 3      /* grairflow_SetExternalStarSlip: grairflow_GetBestStarSlipForce only */
};
typedef struct AirflowData {
    /* 0x00 */ struct HSD_GObj* owner; /* the creator's GObj (grairflow_CreateExternalGobj); grairflow_CalcStarSlipForce skips it */
    /* 0x04 */ s32 kind;  /* GrAirflowExKind_* (HAL "airflowEx->kind") */
    /* 0x08 */ f32 dist;  /* the radius */
    /* 0x0C */ f32 min;   /* the strength at the center (Point, LineSpread) or at v0 (LineParallel, StarSlip); the debug viewer colours Point and LineSpread by it: >= 0 blue, < 0 red */
    /* 0x10 */ f32 max;   /* the strength at dist, or at v1 (LineParallel, StarSlip) */
    /* 0x14 */ Vec3 v0;
    /* 0x20 */ Vec3 v1;   /* the segment's other end */
    /* The rest of the 0x40 pool entry (grInit: HSD_ObjAllocInit(.., 0x40, 4)) is the creator's; a machine's
     * trail segments (vcairflowtrail.c vcSpawnAirflowTrail / vcAirflowTrailThink) fade with it: */
    /* 0x2C */ s32 fade_timer;  /* frames left; the GObj goes when it reaches 0 */
    /* 0x30 */ f32 dist_step;   /* added to dist every frame */
    /* 0x34 */ f32 min_end;     /* min and max ease towards these */
    /* 0x38 */ f32 max_end;
    /* 0x3C */ s32 in_trail;    /* still in the owner's VcWork.airflow_trail (vcAddAirflowTrailRow clears it) */
} AirflowData;

struct GrGlobal;
struct HSD_GObj;
struct GrGlobal;
void grairflow_InitStageZones(struct GrGlobal* gp);
void grairflow_StepZoneAnimation(struct GrGlobal* gp);
void grairflow_AddPosAirflow(struct GrGlobal* gp, Vec3* pos, Vec3* out);
void grairflow_AddSplineAirflow(struct GrGlobal* gp, Vec3* pos, Vec3* out);
struct HSD_GObj* grairflow_CreateExternalGobj(struct HSD_GObj* owner);
void grairflow_SetExternalPoint(struct HSD_GObj* gobj, Vec3* a);
void grairflow_SetExternalLineSpread(struct HSD_GObj* gobj, Vec3* a, Vec3* b);
void grairflow_SetExternalLineParallel(struct HSD_GObj* gobj, Vec3* a, Vec3* b);
void grairflow_SetExternalStarSlip(struct HSD_GObj* gobj, Vec3* a, Vec3* b);
void grairflow_SetPointStrengthRange(struct HSD_GObj* gobj, f32 min, f32 max);
void grairflow_SetLineSpreadStrengthRange(struct HSD_GObj* gobj, f32 min, f32 max);
void grairflow_SetLineParallelStrengthRange(struct HSD_GObj* gobj, f32 min, f32 max);
void grairflow_SetStarSlipStrengthRange(struct HSD_GObj* gobj, f32 min, f32 max);
void grairflow_SetPointRadius(struct HSD_GObj* gobj, f32 dist);
void grairflow_SetLineSpreadRadius(struct HSD_GObj* gobj, f32 dist);
void grairflow_SetLineParallelRadius(struct HSD_GObj* gobj, f32 dist);
void grairflow_SetStarSlipRadius(struct HSD_GObj* gobj, f32 dist);
void grairflow_ApplyExternalAirflow(struct HSD_GObj* gobj, Vec3* pos, Vec3* out);
f32 grairflow_GetBestStarSlipForce(struct HSD_GObj* gobj, Vec3* pos, Vec3* out);
s32 grairflow_CountExternalGobjs(void);

void grairflow_FreeExternalUserdata(void* data);

struct GrGlobal;
f32 grgravity_CalcNearestSplineGravity(struct GrGlobal* ground, struct Vec3* pos, struct Vec3* out);
f32 grairflow_CalcStarSlipForce(struct HSD_GObj* gobj, AirflowData* d, Vec3* pos, Vec3* out);
f32 grairflow_CalcPointForce(struct HSD_GObj* gobj, AirflowData* d, Vec3* pos, Vec3* out);
f32 grairflow_CalcLineParallelForce(struct HSD_GObj* gobj, AirflowData* d, Vec3* pos, Vec3* out);
f32 grairflow_CalcLineSpreadForce(struct HSD_GObj* gobj, AirflowData* d, Vec3* pos, Vec3* out);
/* the external airflow user data pool (grInit: 0x40-byte entries) */
extern struct HSD_ObjAllocData grairflow_external_objalloc_data;

#endif
