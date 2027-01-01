#ifndef _GAME_GRROUGH_H_
#define _GAME_GRROUGH_H_

/* grrough (0x800DC7E4..; grrough.c and the files after it): the rough faces of a GrColl. */

#include "types.h"

struct GrColl;
struct Vec3;
struct GrCollDesc;
void grrough_Add(struct GrColl* gcp, struct GrColl* total, struct GrColl* g, struct GrCollDesc* desc, s32 idx);
void grrough_UpdateAabb(struct GrColl* g, struct GrCollDesc* desc, s32 idx);
s32 grrough_GetGroundType(struct GrColl* coll, s32 idx);
void grrough_GetVertices(struct GrColl* g, s32 idx, struct Vec3* out);

#endif
