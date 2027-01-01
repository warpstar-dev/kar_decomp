#ifndef _GAME_GRZONECOVER_H_
#define _GAME_GRZONECOVER_H_

/*
 * grzonecover (0x800DD748-0x800DDFEC; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"

struct GrColl;
struct GrGlobal;
struct GrZoneCoverList;
struct GrGlobal;
BOOL fn_grzonecover_IsSecondaryCoverZoneType(struct GrColl* g, s32 i);
void grzonecover_AllocCoverRecords(struct GrGlobal* o);
void grzonecover_AllocCourseSplineCoverLists(struct GrGlobal* obj, s32 n);
struct Vec3;
void grzonecover_AppendCourseSplineCoverHits(struct GrGlobal* obj, s32 id, struct Vec3* a, struct Vec3* b);
void grzonecover_FinalizeCourseSplineCoverLists(struct GrGlobal* obj, s32 n);
struct GrZoneCoverList* grzonecover_GetCourseSplineCoverList(struct GrGlobal* obj, s32 i);
void grzonecover_AllocRangeSplineCoverLists(struct GrGlobal* obj, s32 n);
void grzonecover_AppendRangeSplineCoverHits(struct GrGlobal* obj, s32 id, struct Vec3* a, struct Vec3* b);
void grzonecover_FinalizeRangeSplineCoverLists(struct GrGlobal* obj, s32 n);
/* cb = grzonecover_GetCourseSplineCoverList / grzonecover_GetRangeSplineCoverList */
void grzonecover_PruneNestedCoverLists(struct GrGlobal* obj, s32 nbits, struct GrZoneCoverList* (*cb)(struct GrGlobal* obj, s32 i));

struct GrZoneCoverList* grzonecover_GetRangeSplineCoverList(struct GrGlobal* obj, s32 i);
s32 grzonecover_GetCoverListItem(struct GrZoneCoverList* l, s32 i);
s32 grzonecover_GetCoverListCount(struct GrZoneCoverList* l);
/* 0x800DE004, grFindZoneAtPosByKind(pos, &obj->coll, 0x1A): the kind-0x1A zone that holds pos (-1 = none);
 * grcoursespline / grrangespline look up its primary cover list (grzonecover_GetCourseSplineCoverList) */
struct Vec3;
s32 grzonecover_FindZoneAtPos(struct GrGlobal* obj, struct Vec3* pos);
void grzonecover_DestroyCoverRecords(struct GrGlobal* obj);

struct GrColl;
s32 grzone_FindZoneByType(struct GrColl* g, s32 id);

struct GrCollDesc;
struct GrPartsAll;
void grzone_BuildZoneFromZjoint(struct GrColl* gcp, struct GrColl* total, struct GrColl* dst, struct GrCollDesc* desc, struct GrPartsAll* partsAll, s32 idx);
void grzone_UpdateZoneWorldTransform(struct GrColl* obj, struct GrCollDesc* src, s32 idx);

struct GrColl;
struct Vec3;
void grzone_GetFaceEdgeVertices(struct GrColl* g, s32 b, s32 f, s32 i, struct Vec3* lo, struct Vec3* hi);
void grcoll_GetZoneFaceCenter(struct GrColl* g, s32 b, s32 f, struct Vec3* out);
void grzone_SetAllZonesEnabled(struct GrColl* g, s32 flag);

#endif
