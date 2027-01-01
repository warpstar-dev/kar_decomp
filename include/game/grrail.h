#ifndef _GAME_GRRAIL_H_
#define _GAME_GRRAIL_H_

/*
 * grrail (0x800E895C-0x800E9A4C; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"

struct GrRailAll;

#define Gr_CollRail_NumMax 100

BOOL grChkRailSplineStartDrawSegId(s32 seg_id);
f32 grrail_ReverseParam(f32 x);

void grRailSetAnimRatio(struct GrRailAll* set, s32 i, f32 t);
BOOL grRailHasPart(struct GrRailAll* rail_all, s32 i);
void grUpdateRails(struct GrGlobal* gp);
void grInitRails(struct GrGlobal* gp);
void grFreeRails(struct GrGlobal* gp);
s32 grGetRailSplineNumCV(struct GrRailAll* rail_all, s32 i);
f32 grRailGetCollSegment(struct GrRailAll* set, s32 i, s32 j, struct Vec3* a, struct Vec3* b);
f32 grRailGetCollSplineLength(struct GrRailAll* rail_all, s32 i, s32 j, f32 t);
f32 grGetRailRadius(struct GrRailAll* rail_all, s32 i);
BOOL grIsReverseRail(struct GrRailAll* rail_all, s32 i);
s32 grGetRailReverseSegId(struct GrRailAll* rail_all, s32 i, s32 seg_id);

struct GrGlobal;
void grRailInsertIntoKdtree(struct GrGlobal* gp);

#endif
