#ifndef _KAR_GAME_GH_H_
#define _KAR_GAME_GH_H_

/*
 * the "gh" object (GhCommon.dat / ghDataCommon, loaded by ghLoadCommon; created by ghCreate as a class 0x12
 * GObj whose user data comes from the gh_alloc_data ObjAlloc pool).  One struct for the 9 local RObj views
 * (ghCreate .. ghCopyAttr, ghlib.c) and the 2 RDesc views of the archive root.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/flagbits.h"

struct HSD_GObj;

typedef struct GhPair {
    s32 a;
    f32 cam_sphere_radius;              /* 0x4: lbcamera_IsSphereVisible's radius (ghIsInView), as RdWork.cam_sphere_radius */
} GhPair;

typedef struct GhAnim {
    struct HSD_AnimJoint* animjoint;    /* 0x0: HSD_JObjAddAnimAll's animjoint (ghStartAnim) */
    struct HSD_MatAnimJoint* matanim_joint; /* matanim joint; NULL selects the non-looping flags */
    u8 b80 : 1;
    u8 var_loop : 1; /* loop the AOBJs */
    u8 rest : 6;
} GhAnim; /* size 0xC */

/* GhData.model: the model, copied whole into GhWork.model by ghCreate */
typedef struct GhModelDesc {
    struct HSD_Joint* joint;            /* 0x0: HSD_JObjLoadJoint (ghCreate); ghStartAnim restores the SRTs from its child */
    s32 x4;
} GhModelDesc;

typedef struct GhData {
    GhModelDesc* model;                 /* 0x0: NULL: no model (ghCreate) */
    GhAnim* anims;                      /* 0x4: indexed by GhWork.anim_index */
    GhPair* var_attr;
} GhData; /* ghDataCommon */

typedef struct GhWork {
    /* 0x00 */ struct HSD_GObj* gobj;
    /* 0x04 */ struct HSD_Joint* joint_desc; /* model.joint, loaded by HSD_JObjLoadJoint (ghCreate) */
    /* 0x08 */ GhPair var_attr;
    /* 0x10 */ GhModelDesc model;
    /* 0x18 */ GhAnim* anim;      /* &ghDataCommon->anims[anim_index] (ghCreate); ghStartAnim plays it */
    /* 0x1C */ s32 anim_index;    /* -1: none (ghAdvanceAnim / ghAnimJObj) */
    /* 0x20 */ Vec3 pos;
    /* 0x2C */ Vec3 prev_pos; /* pos as of the end of the last frame (ghUpdatePrevPos copies pos after the move; create: = pos) */
    /* 0x38 */ Vec3 world_pos; /* the model's world position (JObj_GetWorldPosition, ghUpdatePrevPos); the visibility sphere's centre (ghIsInView) */
    /* 0x44 */ Vec3 vel;
    /* 0x50 */ Vec3 forward; /* JObj_SetOrientationMtx's forward axis (ghApplyModelMatrix); ghSetOrientation builds it from up and side */
    /* 0x5C */ Vec3 up; /* JObj_SetOrientationMtx's up axis: the create definition's up normalized (ghSetOrientation) */
    /* 0x68 */ Vec3 side;               /* up x forward */
    /* 0x74 */ u8 visible : 1; /* lbcamera_IsSphereVisible(world_pos, var_attr.cam_sphere_radius) (ghIsInView); drawn only while set */
    u8 b40 : 1;
    u8 b20 : 1;
    u8 var_no_path : 1;     /* the best lap has no position for this frame: not drawn */
    u8 var_hidden : 1;      /* not drawn while set (ghGX) */
    u8 rest : 3;
    /* 0x75 */ union {
        u8 dbg_draw_u8;         /* cleared as a byte by ghCreate, as the item's / weapon's */
        DrawSwitch draw_switch; /* ghGX's draw switches (model: set by ghCreate) */
    };
} GhWork; /* size 0x78 */

extern GhData* ghDataCommon;

/* ghCreate's argument: gmracenormal.c fills it with the first human player's start point (grGetStartpos's position,
 * forward and up vectors), the stage kind and that player */
typedef struct GhSpawnDesc {
    /* 0x00 */ Vec3 pos;      /* -> GhWork.pos */
    /* 0x0C */ Vec3 forward;  /* ghSetOrientation's first vector */
    /* 0x18 */ Vec3 up;       /* ghSetOrientation's second vector */
    /* 0x24 */ s8 stage;      /* gmGetCurrentStageKind() (fn_ghStartRecord keeps it in the recorder's stage) */
    u8 pad25[3];
    /* 0x28 */ s32 player;    /* the first human player (fn_ghStartRecord keeps it in the recorder's player) */
} GhSpawnDesc; /* size 0x2C */

struct HSD_GObj* ghCreate(GhSpawnDesc* d);
void ghFreeUserData(void* user_data); /* the ghost GObj's user-data free callback (GObj_InitUserData): back to the GhWork pool */

struct HSD_ObjAllocData;
extern struct HSD_ObjAllocData gh_alloc_data; /* the GhWork pool (ghFreeUserData frees to it) */

#endif
