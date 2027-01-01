#ifndef GAME_GRYAKUANIM_H
#define GAME_GRYAKUANIM_H

/*
 * Prototypes of the gryakuanim functions.  The fn_gryakuanim_* names rest on weaker evidence than the plain ones (most come
 * from refs/kar_wj).
 */

#include "types.h"

struct GrDispBBoxCameraState;

s32 gryakuanim_GetTexAnimFrame(struct HSD_JObj* jobj, f32* out); /* 0x800F6090 */

void gryakuanim_StepJobjSlotAnim(struct HSD_GObj* gobj, s32 idx);

struct HSD_GObj;
struct GroundYaku;
void gryakuanim_StartLocalAnim(struct HSD_GObj* gobj, f32 fa, f32 fb);
void gryakuanim_StepLocalAnimFrame(struct HSD_GObj* gobj);
void gryakuanim_RemoveLocalAnim(struct HSD_GObj* gobj);
void gryakuanim_StartGlobalAnim(struct HSD_GObj* gobj, s32 idx, f32 fa, f32 fb);
void gryakuanim_StepGlobalAnimFrame(struct HSD_GObj* gobj, s32 idx);
void gryakuanim_RemoveGlobalAnim(struct HSD_GObj* gobj, s32 idx);
void gryakuanim_StepPartTexAnim(struct GroundYaku* gyp, s32 idx);
void gryakuanim_UpdateCollisionTransforms(struct GroundYaku* gyp);
void gryakuanim_SetCollEnabled(struct GroundYaku* gyp, s32 x);
void gryakuanim_ApplyZoneEnabledState(struct GroundYaku* gyp, s32 x);

void gryakuanim_UpdateCurrentAnimFrame(struct HSD_GObj* gobj);
void gryakuanim_UpdateDisplayBboxRecords(struct GroundYaku* gyp);
void gryakuanim_UpdateVisibleModelParts(struct GroundYaku* gyp, struct HSD_CObj* cobj, struct GrDispBBoxCameraState* view);
void gryakuanim_AllocEfGroup(struct HSD_GObj* gobj);
void gryakuanim_FreeDisplayBboxRecords(struct GroundYaku* gyp);
void gryakuanim_FreeEfGroup(struct HSD_GObj* gobj);
void gryakuanim_SetPartAnimRate(struct GroundYaku* gyp, s32 idx, f32 rate);
void gryakuanim_UpdateAllCollisionTransforms(struct GroundYaku* gyp);
f32 gryakuanim_GetPartCurrFrame(struct GroundYaku* gyp, s32 i);    /* the current frame of parts[i]'s first animated joint */
void gryakuanim_StartDobjAnimForEntry(struct GroundYaku* gyp, s32 idx, s32 anim, s32 flag, f32 frame, f32 rate);
f32 gryakuanim_GetJobjAobjValue(struct HSD_JObj* jobj, f32 (*cb)(struct HSD_AObj* aobj));

struct GroundYaku;
struct HSD_GObj;
void gryakuanim_SetDisplayBboxUpdate(struct GroundYaku* gyp, s32 v); /* GrDispBBox.var_update_on = v (grYakuSetupFixed passes 0) */
void fn_gryakuanim_RenderForDebugBbox(struct HSD_GObj* gobj, struct HSD_CObj* cobj, struct GrDispBBoxCameraState* view, u32 pass);
void grYakuGX(struct HSD_GObj* gobj, struct HSD_CObj* cobj, struct GrDispBBoxCameraState* view, u32 pass);

void gryakuanim_InitDisplayBboxRecords(struct GroundYaku* gyp);
void gryakuanim_InitCollisionRecords(struct GroundYaku* gyp);

#endif
