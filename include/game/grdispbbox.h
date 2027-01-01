#ifndef GAME_GRDISPBBOX_H
#define GAME_GRDISPBBOX_H

/* grdispbbox.c's display bounding boxes (0x800E5558..0x800E6834): the stage's / a yaku's model description
 * ("dispBBoxData": grdispbbox_InitRuntimeRecords asserts it) and the runtime records built from it
 * (GrGlobal.dispBBox at 0xE4: grdispbbox_InitGroundState / DestroyGroundState / UpdateVisiblePartsForCamera;
 * GroundYaku.dispBBox at 0xC: gryakuanim_InitDisplayBboxRecords). The debug map viewers (dbMapDispBBoxPrintSelected,
 * dbMapDispBBoxUpdate, dbMapDispBBoxDrawCull, dbMapDispBBoxDrawEntry) read both through these types. */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/lbcamera.h"

struct HSD_JObj;
struct HSD_DObj;

/* dispBBoxData->groups[]: a box over a set of the model's DObjs (dbMapDispBBoxDrawEntry shows groups[i]'s DObjs; the
 * box is in model space, grdispbbox_ScaleBoundingBoxes scales it). */
typedef struct GrDispBBoxGroup {
    /* 0x00 */ u16* dobjs; /* DObj indices (also boxes[] indices: one box per DObj; grdispbbox_EnableVisibleModelParts) */
    /* 0x04 */ u16 dobjNum; /* their count */
    /* 0x08 */ Vec3 min;
    /* 0x14 */ Vec3 max;
} GrDispBBoxGroup; /* size 0x20 */

/* dispBBoxData->parts[]: a box attached to a model joint (jointIndex); dobjs are the DObj
 * indices (= dispBBoxData->boxes) it covers. */
typedef struct GrDispBBoxPart {
    /* 0x00 */ u16* dobjs; /* the DObj indices it shows (grdispbbox_EnableVisibleModelParts; InitRuntimeRecords marks their boxes in_part) */
    /* 0x04 */ u16 dobjNum; /* their count */
    /* 0x08 */ Vec3 min;
    /* 0x14 */ Vec3 max;
    /* 0x20 */ s32 jointIndex; /* GrPartsAll.parts[jointIndex].jobj is the part's joint (grdispbbox_InitRuntimeRecords) */
} GrDispBBoxPart; /* size 0x24 */

/* dispBBoxData->boxes[]: one per DObj. */
typedef struct GrDispBBoxBox {
    /* 0x00 */ Vec3 min;
    /* 0x0C */ Vec3 max;
} GrDispBBoxBox; /* size 0x18 */

typedef struct GrDispBBoxData {
    /* 0x00 */ GrDispBBoxGroup* groups; /* [groupNum] (the debug viewers' mode 0, beside parts / boxes) */
    /* 0x04 */ u16 groupNum; /* as partNum / boxNum */
    /* 0x08 */ GrDispBBoxPart* parts;
    /* 0x0C */ u16 partNum;
    /* 0x10 */ GrDispBBoxBox* boxes;
    /* 0x14 */ u16 boxNum;
    /* 0x18 */ u16* alwaysDobjs; /* DObjs shown unconditionally (grdispbbox_EnableVisibleModelParts clears their hidden flag; their boxes get always) */
    /* 0x1C */ u16 alwaysNum; /* their count */
} GrDispBBoxData;

/* A model's display description: GrData.root_model->disp for the stage (granim.c granim_StartRoot, grInitGroundParts), *GroundYakuData.disp
 * for a yaku (gryakuanim.c): the root joint, its animation entries (granim_StartAnimModel), the DObj count (grdispbbox_UpdateVisiblePartsForCamera,
 * gryakuanim_UpdateVisibleModelParts -> grdispbbox_HideDisplayHandles) and the dispBBoxData (grdispbbox_InitGroundState,
 * gryakuanim_InitDisplayBboxRecords -> grdispbbox_InitRuntimeRecords). */
typedef struct GrDataCEnt {
    /* 0x00 */ struct HSD_Joint* joint; /* the root joint */
    /* 0x04 */ s32 joint_num;           /* the model's joint count (grInitGroundParts / grYakuAllocParts ->
                                         * grAllocParts: GrPartsAll.parts) */
    /* 0x08 */ s32 dobj_num;                  /* the model's DObj count (GrPartsAll.dobjs) */
    /* 0x0C */ s32 pobj_num;                  /* the model's PObj count (GrPartsAll.pobjs) */
    /* 0x10 */ GrDispBBoxData* dispBBoxData; /* grdispbbox_InitRuntimeRecords asserts "dispBBoxData" */
} GrDataCEnt;

/* The runtime record of one dispBBoxData->parts[] entry: the joint and the part's box in world space. */
typedef struct GrDispBBoxPartRec {
    /* 0x00 */ struct HSD_JObj* jobj;
    /* 0x04 */ Vec3 min;
    /* 0x10 */ Vec3 max;
    /* 0x1C */ Vec3 center;
    /* 0x28 */ f32 radius;
} GrDispBBoxPartRec; /* size 0x2C */

/* The runtime record of one dispBBoxData->boxes[] entry: its bounding sphere. */
typedef struct GrDispBBoxBoxRec {
    /* 0x00 */ Vec3 center;
    /* 0x0C */ f32 radius;
    /* 0x10 */ u8 always : 1;  /* one of data->alwaysDobjs */
    /* 0x10 */ u8 in_part : 1; /* covered by a part (grdispbbox_InitRuntimeRecords) */
} GrDispBBoxBoxRec; /* size 0x14 */

typedef struct GrDispBBox {
    /* 0x00 */ GrDispBBoxData* data;
    /* 0x04 */ GrDispBBoxPartRec* parts; /* [data->partNum] (grdispbbox_FreeParts frees it) */
    /* 0x08 */ GrDispBBoxBoxRec* boxes;  /* [data->boxNum] */
    /* 0x0C */ u8 var_update_on : 1;               /* grdispbbox_SetUpdateEnabled; grdispbbox_UpdateJobjBoundsRecordArray
                                          * updates the parts only while it is set */
} GrDispBBox; /* size 0x10 */

/* The course visibility table (GrGlobal.course_vis, built from GrDataC.course_vis by grdispbbox_InitCourseVisibilityTable):
 * per connect spline id the DObjs to hide (grdispbbox_ApplyCourseVisibility: the last key whose time <= the
 * player's course parameter, plGetCoursePos). */
typedef struct GrCourseVisKey {
    /* 0x0 */ f32 time;
    /* 0x4 */ u16* dobjs; /* [n] indices into the model's DObjs */
    /* 0x8 */ u16 n;
} GrCourseVisKey; /* size 0xC */

typedef struct GrCourseVisAnim {
    /* 0x0 */ u16 id;
    /* 0x4 */ GrCourseVisKey* keys;
    /* 0x8 */ u16 nkeys;
} GrCourseVisAnim; /* size 0xC */

typedef struct GrCourseVisAnimSet {
    /* 0x0 */ GrCourseVisAnim* anims;
    /* 0x4 */ u16 n;
} GrCourseVisAnimSet;

/* GrDataC.pos_group_vis / GrGlobal.pos_group_vis (grdispbbox_SetPositionGroupVisibilityTable copies the one into the
 * other): the position-group visibility table. grdispbbox_ApplyPositionGroupVisibility takes groups[zone priority of the
 * player's position (grGetZonePriorityAtPos)] and hides every DObj of its index lists. Its unit's types, address-named. */
typedef struct T_800E6758_List {
    u16* dobjs; /* [n] indices into the model's DObjs */
    u16 n;
} T_800E6758_List;
typedef struct T_800E6758_Group {
    T_800E6758_List* lists;
    u16 n;
} T_800E6758_Group;
typedef struct T_800E6758 {
    T_800E6758_Group* groups; /* by zone priority */
} T_800E6758;

typedef struct GrCourseVis {
    /* 0x0 */ GrCourseVisAnimSet* src;
    /* 0x4 */ GrCourseVisAnim** tbl; /* [grGetConnectSplineNum()] by id */
} GrCourseVis; /* size 0x8 */

struct GrPartsAll;
/* both callers pass a scale in f1 (the yaku 1.0f, the stage its stage scale); the body does not read it */
void grdispbbox_InitRuntimeRecords(GrDispBBox* ctx, GrDispBBoxData* dispBBoxData, struct GrPartsAll* partsAll, f32 scale);
void grdispbbox_Clear(GrDispBBox* p); /* no dispBBoxData: the empty runtime records */
void grdispbbox_FreeParts(GrDispBBox* p);
void grdispbbox_HideDisplayHandles(struct HSD_DObj** arr, s32 n);
void grdispbbox_InitCourseVisibilityTable(GrCourseVis* s, GrCourseVisAnimSet* src);
void grdispbbox_DestroyCourseVisibilityTable(GrCourseVis* p);
void grdispbbox_ApplyCourseVisibility(GrCourseVis* s, s32 a, struct HSD_DObj** dobjs);
void grdispbbox_SetUpdateEnabled(GrDispBBox* p, s32 v);

struct GrGlobal;
void grdispbbox_DestroyGroundState(struct GrGlobal* gp);
void grdispbbox_SetPositionGroupVisibilityTable(T_800E6758** p, T_800E6758* v);

void grdispbbox_UpdateJobjBoundsRecords(struct GrGlobal* p);
void fn_grdispbbox_DestroyPositionGroupVisibilityTable(void* p);

struct GrDispBBoxPart;
struct GrDispBBoxPartRec;
struct GrGlobal;
void grdispbbox_UpdateJobjBoundsRecord(struct GrDispBBoxPartRec* box, struct GrDispBBoxPart* src);
void grdispbbox_InitGroundState(struct GrGlobal* gp);
f32 grgravity_CalcNearestNullposGravity(struct GrGlobal* g, struct Vec3* p, struct Vec3* out);
void grdispbbox_ScaleBoundingBoxes(GrDispBBoxData* s, f32 scale);

/* The camera as grdispbbox_CaptureCameraState records it for the culling tests of grdispbbox_EnableVisibleModelParts
 * (lbcamera_IsBoxVisible on the frustum, camCalcProjectedHeight's on-screen size from the eye and the focal length); filled for perspective
 * cameras only. Address-named by its use: no name in the binary or the refs. */
typedef struct GrDispBBoxCameraState {
    /* 0x00 */ LbFrustum frustum;  /* lbcamera_GetFrustum */
    /* 0x7C */ Vec3 eye_pos;       /* HSD_CObjGetEyePosition */
    /* 0x88 */ Vec3 eye_vec;       /* HSD_CObjGetEyeVector */
    /* 0x94 */ f32 focal_length;   /* camCalcFocalLength */
} GrDispBBoxCameraState; /* size 0x98 */

/* the camera-state chain (grGX / the yaku render callbacks / dbMapDispBBox capture the state with
 * grdispbbox_CaptureCameraState, then hand the current CObj and the state down to the culling test) */
void grdispbbox_CaptureCameraState(struct HSD_CObj* cobj, GrDispBBoxCameraState* out);
void grdispbbox_EnableVisibleModelParts(GrDispBBox* ctx, struct HSD_CObj* cobj, GrDispBBoxCameraState* view,
                                           struct HSD_DObj** dobjs, u8 force);
void grdispbbox_UpdateVisiblePartsForCamera(struct GrGlobal* gp, struct HSD_CObj* cobj, s32 player, GrDispBBoxCameraState* view);

#ifdef __cplusplus
extern "C" {
#endif
void grdispbbox_ApplyPositionGroupVisibility(T_800E6758** s, s32 a, struct HSD_DObj** dobjs);

void grdispbbox_UpdateJobjBoundsRecordArray(struct GrDispBBox* obj);
#ifdef __cplusplus
}
#endif

#endif
