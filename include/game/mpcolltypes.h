#ifndef GAME_MPCOLLTYPES_H
#define GAME_MPCOLLTYPES_H

/* mpcoll.h's plain types, for headers that embed them (grglobal.h: GrCollFace / GrCollJoint / GrCollZone boxes) without
 * pulling in mpcoll.h's prototypes. */

#include "types.h"
#include "dolphin/mtxtypes.h"

/* GrCollFace.flags: the reflect and forced reflect kinds (3 bits each: 8 values) and the conveyer directions (4 bits from
 * bit 6); the names are the assert texts of grlib.c and grconveyer.c. Right and Back turn the direction round. */
#define GrCFF_ReflectNumMax 8
#define GrCFF_ForcedReflectNumMax 8
enum {
    GrCFF_ConveyerDirFront = 1,
    GrCFF_ConveyerDirBack = 2,
    GrCFF_ConveyerDirLeft = 4,
    GrCFF_ConveyerDirRight = 8
};

/* What a ground face is (GrCollFace.kind, GrCollDescFace.kind) and which kinds a touched face has hits of
 * (MpCollFace.coll_info): the names are mplib.h's assert texts. */
enum {
    GrCFK_Under = 1,
    GrCFK_Wall = 2,
    GrCFK_Top = 4
};

/* An axis-aligned box as centre + half extents (mpresponse_BuildAabbCenterExtents: extents = (max - min) * k,
 * center = min + extents). */
typedef struct MpCollAabb {
    Vec3 center;
    Vec3 extents;
} MpCollAabb; /* 0x18 */

#endif
