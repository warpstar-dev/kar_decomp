#ifndef GAME_GRPARTS_H
#define GAME_GRPARTS_H

#include "types.h"

/*
 * One model-joint entry of a ground joint table (refs/kar_wj GroundJObjEntry {jobj, pad[4]}, 8 bytes).
 * Two tables use it: the stage's GrGlobal.partsAll.parts (+0x104, indexed by the joint ids in the yaku
 * descriptions: `gp->partsAll.parts[desc->id].jobj` is handed to the jobj setters, grcoll_FindJoint/grcoll_FindZone
 * look the joint's collision up by it) and a yaku object's GroundYaku.partsAll.parts (+0x64).
 * joint: the HSD_Joint the jobj was loaded from; granim.c's granim_Remove walks it with the jobj tree
 * (lbCopyJointSRTAll(jobj->child, joint->child)) when it removes an animation.
 */
typedef struct GrPart {
    /* 0x0 */ struct HSD_JObj* jobj;
    /* 0x4 */ struct HSD_Joint* joint;  /* the HSD_Joint the jobj was loaded from; removing an animation restores the jobj tree's SRT from it */
} GrPart; /* size 0x8 */

/* A model's joint / DObj / PObj tables (grparts.c "partsAll->parts"): grAllocParts allocates them and fills them from
 * the model's jobj tree (grCollectParts: jobjs, their DObjs and PObjs; grCollectPartJoints: the HSD_Joint of each), grFreeParts
 * frees them, grClearParts clears them.  GrGlobal.partsAll is the stage's, GroundYaku.partsAll a yaku object's. */
typedef struct GrPartsAll {
    /* 0x0 */ GrPart* parts;            /* by joint id */
    /* 0x4 */ struct HSD_DObj** dobjs;
    /* 0x8 */ struct HSD_PObj** pobjs;
} GrPartsAll;

/* grAllocParts's HSD_JObjWalkTree argument: the tables and the jobj / DObj / PObj fill counts (grCollectParts). */
typedef struct GrPartsWalk {
    /* 0x0 */ GrPartsAll* partsAll;
    /* 0x4 */ s32* parts_n;
    /* 0x8 */ s32* dobj_n;
    /* 0xC */ s32* pobj_n;
} GrPartsWalk;

struct HSD_JObj;
struct HSD_Joint;
struct GrGlobal;
/* grparts.c */
void grCollectParts(struct HSD_JObj* jobj, struct GrPartsWalk* walk);
void grCollectPartJoints(GrPartsAll* partsAll, struct HSD_Joint* joint, s32* n);
void grClearParts(GrPartsAll* partsAll);
void grAllocParts(GrPartsAll* partsAll, struct HSD_JObj* jobj, struct HSD_Joint* joint, s32 parts_num, s32 dobj_num, s32 pobj_num);
void grFreeParts(GrPartsAll* partsAll);
void grFreeGroundParts(struct GrGlobal* gp);

struct GrGlobal;
void grInitGroundParts(struct GrGlobal* gp);
BOOL grIsMultiView(void);

#endif
