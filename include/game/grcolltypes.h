#ifndef GAME_GRCOLLTYPES_H
#define GAME_GRCOLLTYPES_H

#include "types.h"
#include "dolphin/mtxtypes.h"

/* The ground collision tables ("gcp" in the grcoll.h asserts) as nine (array, count)
 * pairs. GrGlobal holds three (grglobal.h): `total` (+0x0C, the counts grcoll_CountTotals sums over every
 * collision description), `coll` (+0x54, the pools grcoll_Init allocates from those counts:
 * vtx 0x18 B, face 0x40, joint 0x98, zvtx 0xC, zone 0x140, rough 0x1C, then three pointer
 * lists) and GrGlobal.stage_coll (grcoll_Init hands it to grcoll_Setup with the two). &gp->coll is what
 * grcoll_FindJoint (finds a joint by jobj), grcoll_FindZone (finds a zone by jobj) and Raycast_Do
 * take; grcoll_UpdateMoving walks the move lists by index into joint/zone/rough. The count names
 * are the original ones: grcoll.c's pooled assert strings read
 * "gcp->vtx_num <= total->vtx_num", face_num, joint_num, zvtx_num, zone_num,
 * move_joint_num (refs/kar_wj src/kar/gr/grcoll.c). grwork.h can embed one (GroundYaku.coll) without including grglobal.h. */
/* One collision vertex (GrColl.vtx): grcoll_InitJoint seeds pos from the description, grcoll_UpdateJoint moves it with its
 * joint (PSMTXMultVec of the description vertex) after saving the old one in prevPos; face corners point here. */
typedef struct GrCollVtx {
    /* 0x00 */ Vec3 pos;
    /* 0x0C */ Vec3 prevPos;
} GrCollVtx; /* size 0x18 */

typedef struct GrColl {
    /* 0x00 */ GrCollVtx* vtx; /* face corners point into it (GrCollFace.vtx) */
    /* 0x04 */ s32 vtx_num;
    /* 0x08 */ struct GrCollFace* face; /* 0x40 each */
    /* 0x0C */ s32 face_num;
    /* 0x10 */ struct GrCollJoint* joint; /* 0x98 each */
    /* 0x14 */ s32 joint_num;
    /* 0x18 */ Vec3* zvtx;  /* zone vertices */
    /* 0x1C */ s32 zvtx_num;
    /* 0x20 */ struct GrCollZone* zone; /* 0x140 each */
    /* 0x24 */ s32 zone_num;
    /* 0x28 */ struct GrCollRough* rough; /* 0x1C each */
    /* 0x2C */ s32 roughNum;
    /* 0x30 */ struct GrCollJoint** moveJoint; /* the joints that move */
    /* 0x34 */ s32 move_joint_num;
    /* 0x38 */ struct GrCollZone** moveZone;
    /* 0x3C */ s32 move_zone_num;
    /* 0x40 */ struct GrCollRough** moveRough;
    /* 0x44 */ s32 move_rough_num;
} GrColl; /* size 0x48 */

/* The stage / yaku collision description (GrData.coll, GroundYakuData.coll): what grcoll_CountTotals counts into
 * GrGlobal.total and grcoll_Setup builds a GrColl from (refs/kar_wj GrCollSourceDescription). */
typedef struct GrCollDescFace {
    /* 0x00 */ s32 vtx[3];   /* indices into GrCollDesc.vtx; grcoll_InitJoint turns them into GrCollFace.vtx pointers */
    /* 0x0C */ u32 kind;      /* copied to GrCollFace.kind */
    /* 0x10 */ u32 flags;    /* copied to GrCollFace.flags: 0x20 = the face moves, & 3 = a rough face */
} GrCollDescFace; /* size 0x14 */

typedef struct GrCollDescJoint {
    /* 0x00 */ s32 part;     /* the model joint: (*parts)[part].jobj (GrGlobal.partsAll / GroundYaku.partsAll) */
    /* 0x04 */ s32 vtxStart; /* its slice of GrCollDesc.vtx */
    /* 0x08 */ s32 vtxNum;
    /* 0x0C */ s32 faceStart; /* its slice of GrCollDesc.face; every face of a joint has the same 0x20 (move) flag */
    /* 0x10 */ s32 faceNum;
    /* 0x14 */ s32 type;     /* GrCollJoint.type */
    /* 0x18 */ void* param;  /* copied to GrCollJoint.param (grcoll.c) */
} GrCollDescJoint; /* size 0x1C */

/* a zone description triangle: each of the 6 zone faces is two of the zone's 12 triangles (grzone_BuildZoneFromZjoint) */
typedef struct GrCollDescZoneFace {
    /* 0x00 */ s32 face;     /* 0..5: the zone face it is part of */
    /* 0x04 */ s32 vtx[3];   /* into the zone vertices */
    /* 0x10 */ s32 kind;     /* GrCollZoneFace.kind */
    /* 0x14 */ u32 flags;    /* GrCollZoneFace.flags; 0x20 = the zone moves (the same on all 12 faces of a zone) */
} GrCollDescZoneFace; /* size 0x18 */

typedef struct GrCollDescZone {
    /* 0x00 */ s32 part;      /* the model joint: partsAll->parts[part].jobj (grzone_BuildZoneFromZjoint) */
    /* 0x04 */ s32 vtxStart;  /* its 8 corners in GrCollDesc.zvtx (grzone_UpdateZoneWorldTransform) */
    /* 0x08 */ s32 vtx_num;    /* grzone_BuildZoneFromZjoint asserts 8 */
    /* 0x0C */ s32 faceStart; /* its 12 faces in GrCollDesc.zoneFace */
    /* 0x10 */ s32 face_num;   /* grzone_BuildZoneFromZjoint asserts 12 */
    /* 0x14 */ s32 zone_idx;       /* GrCollZone.zone_idx as a zone index (-1 = NULL) */
    /* 0x18 */ void* voidPtr; /* copied to GrCollZone.voidPtr (HAL "zone->voidPtr") */
    /* 0x1C */ Mtx mtx;       /* GrCollZone.mtx = jobj matrix * mtx (grzone_UpdateZoneWorldTransform) */
} GrCollDescZone; /* size 0x4C */

typedef struct GrCollDesc {
    /* 0x00 */ Vec3* vtx;
    /* 0x04 */ s32 vtxNum;
    /* 0x08 */ GrCollDescFace* face;
    /* 0x0C */ s32 faceNum;
    /* 0x10 */ GrCollDescJoint* joint;
    /* 0x14 */ s32 jointNum;
    /* 0x18 */ Vec3* zvtx;
    /* 0x1C */ s32 zvtxNum;
    /* 0x20 */ GrCollDescZoneFace* zoneFace;
    /* 0x24 */ s32 zoneFaceNum;
    /* 0x28 */ GrCollDescZone* zone;
    /* 0x2C */ s32 zoneNum;
} GrCollDesc;

#endif
