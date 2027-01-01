#ifndef GAME_GRRANGESPLINE_H
#define GAME_GRRANGESPLINE_H

/* grrangespline.c's per-pair spline (GrGlobal.range.midlines[range_spl_id], 0x1C bytes): grrangespline_BuildMidlines
 * samples the midline of the pair's two splines into an HSD_Spline; `enabled`
 * (grrangespline_IsSplineEnabled / grrangespline_SetSplineEnabled). */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/spline.h"
#include "game/grcoursespline.h"

typedef struct GrRangeSpline {
    /* 0x00 */ HSD_Spline spline; /* the sampled midline */
    /* 0x18 */ u8 enabled : 1; /* grrangespline_SetSplineEnabled / IsSplineEnabled; the nearest-segment searches skip the others */
    u8 x18_rest : 7;
    u8 pad19[3];
} GrRangeSpline; /* size 0x1C */

extern f32 grRangeSearchLevel[6];

struct GrGlobal;
struct GrRangeCtPoint;
void grrangespline_BuildMidlines(struct GrGlobal* obj);
void grrangespline_FindBestConnectedRangeFromCtpoint(struct GrGlobal* obj, struct GrRangeCtPoint* set, struct GrRangeCtPoint* kind, s32* outIdx, f32* outDist, u8* outDir);
void grrangespline_BuildCtpointConnectionGraph(struct GrGlobal* obj);
void grrangespline_AssignCtpointIdsByEndpointDistance(struct GrGlobal* obj);
void grrangespline_Init(struct GrGlobal* gp);
void grrangespline_Destroy(struct GrGlobal* obj);
void grrangespline_InsertSegmentsIntoKdtree(struct GrGlobal* g);

s32 grrangespline_QueryNearestEnabledSegment(f32 lv, struct GrGlobal* obj, Vec3* pos, s32* outId, f32* outT, f32* dist);

struct GrRangeConnect;
struct GrRangeConnect* grrangespline_AddCtpointConnection(struct GrRangeCtPoint* ctp, s32 idx, struct GrRangeCtPoint* ct, struct GrRangeConnect* next, f32 t);

void grrangespline_SetSplineEnabled(struct GrGlobal* obj, s32 i, s32 flag);
s32 grrangespline_IsSplineEnabled(struct GrGlobal* obj, s32 i);
u16* grrangespline_GetCtpointPairTableEntry(u16* p, s32 rangeCtPoint0, s32 rangeCtPoint1);
void grrangespline_InitConnectionRecord(struct GrRangeConnect* p, s32 idx, struct GrRangeCtPoint* ct, f32 local_param, struct GrRangeConnect* next);

struct GrGlobal;
struct GrRangeCtPoint;
void grrangespline_RemoveLastCtpointConnection(struct GrRangeCtPoint* ctPoint, struct GrRangeCtPoint* ct, struct GrRangeConnect* connect);
void grrangespline_GetCtpointWorldPosition(struct GrGlobal* obj, s32 i, struct Vec3* out);
struct GrGlobal;
s32 grrangespline_FindNearestRangePositionWithFallback(struct GrGlobal* obj, Vec3* pos, s32* outId, f32* outT);
/* the GrRangeConnect pool (grInit: 0x10-byte entries) */
extern struct HSD_ObjAllocData grrangespline_connection_objalloc_data;

#endif
