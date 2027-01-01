#ifndef GAME_GRANIM_H
#define GAME_GRANIM_H

/*
 * granim.c: the ground's animation requests by joint index.
 * the whole file (granim_Remove..granim_StartLoopAnims) on GrGlobal / GrPart / GrAnimSet; the joint argument of
 * granim_StartParts / granim_StartPart is "parts_num" (its assert: "parts_num != 0").
 */

#include "types.h"
#include "dolphin/mtxtypes.h"

#ifdef __cplusplus
extern "C" {
#endif

struct HSD_GObj;
struct HSD_JObj;
struct HSD_Joint;
struct GrPart;
struct GrAnimSet;
struct GrGlobal;
struct GrLoopAnimAll;

void granim_Remove(struct HSD_JObj* jobj, struct HSD_Joint* joint, s32 kind);
struct HSD_AnimJoint;
struct HSD_MatAnimJoint;
struct HSD_ShapeAnimJoint;
void granim_StartJObj(struct HSD_JObj* jobj, struct HSD_AnimJoint* anim, struct HSD_MatAnimJoint* matanim, struct HSD_ShapeAnimJoint* shapeanim, s32 loop, f32 rate, f32 frame);
void granim_StartRoot(struct HSD_GObj* gobj, s32 animIdx);
struct GrPartsAll;
void granim_StartParts(struct GrPartsAll* partsAll, struct GrAnimSet* set, s32 unused, s32 parts_num, s32 loop, s32 flag, f32 rate, f32 frame);
void granim_StartPart(struct HSD_GObj* gobj, s32 animIdx, s32 parts_num, s32 loop, s32 flag, f32 rate, f32 frame);
void granim_StartAnimModel(struct HSD_GObj* gobj, s32 animIdx);
void granim_StepRoot(struct HSD_GObj* gobj);
void granim_StepPart(struct HSD_GObj* gobj, s32 idx);
void granim_StartPartTexAnim(s32 idx, s32 animIdx, s32 loop, f32 frame, f32 rate);
void granim_StepPartTexAnim(s32 idx);
void granim_StartLoopAnims(struct GrGlobal* gp, struct GrLoopAnimAll* all);

void grHidePart(struct GrGlobal* gp, s32 idx);

#ifdef __cplusplus
}
#endif

#endif
