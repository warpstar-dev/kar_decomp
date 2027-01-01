#ifndef _GAME_GRKDTREE_H_
#define _GAME_GRKDTREE_H_

/*
 * grkdtree (0x800DE0E8-0x800DE228; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"

struct GrGlobal;
void grkdtree_InitStaticCollisionTree(struct GrGlobal* gp);
void grkdtree_DestroyStaticCollisionTree(struct GrGlobal* gp);

struct GrGlobal;
void grkdtree_Init(void);
void grkdtree_InsertRailsAndSplines(struct GrGlobal* p);

/* the query object is an LbKdColl (lbKdCollCreate's; grkdtree_QuerySegmentAabb / grkdtree_ResetQueryIterator hand it to lbkdcoll.c) */
struct LbKdColl;
struct LbKdColl* fn_grkdtree_AllocQueryObject(void);
/* the f32 is the capsule radius, passed through untouched in f1 to mpresponse_BuildCapsuleAabbCenterExtents (cpu.c's
 * callers set it) */
struct Vec3;
void grkdtree_QuerySegmentAabb(struct LbKdColl* p, struct Vec3* a, struct Vec3* b, f32 r);
void grkdtree_ResetQueryIterator(struct LbKdColl* p);
s32 grkdtree_NextQueryObjectIdForKind(struct LbKdColl* kd_query, s32 obj_kind);

#endif
