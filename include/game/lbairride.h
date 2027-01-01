#ifndef _KAR_LBAIRRIDE_H_
#define _KAR_LBAIRRIDE_H_

/*
 * lbairride (0x80054904-0x80056A7C, "lbairride.c" in the assert strings):
 * shared Air Ride library helpers. Light prototypes only: struct tags,
 * no layouts; include sysdolphin/baselib/hsdtypes.h / gobjtypes.h for those.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/sctypes.h"

struct HSD_TevDesc;
union HSD_TExp;
struct HSD_MObj;

#ifdef __cplusplus
extern "C" {
#endif
/* definer form (lbairride.c): adds the idx-th entry of each of the desc's anim joint lists to jobj */
void JObj_AddAnimSet(void* jobj, s32 idx, DynamicModelDesc* set);
/* the anim set of `desc` whose anim joint is named `name` (FL_GlobMatch), NULL joints when there is none */
struct HSD_AnimJoint;
struct HSD_MatAnimJoint;
struct HSD_ShapeAnimJoint;
void FL_FindModelAnims(const DynamicModelDesc* desc, const char* name, struct HSD_AnimJoint** ajoint, struct HSD_MatAnimJoint** mjoint,
                          struct HSD_ShapeAnimJoint** sjoint);

typedef struct HSD_JObj HSD_JObj;
typedef struct HSD_GObj HSD_GObj;
typedef struct HSD_DObj HSD_DObj;


/* Depth-first walk of the GObj's JObj tree (child, else next, else the
 * parents' next): returns the idx-th JObj, idx 0 being the root, or NULL past the end. */
HSD_JObj* GObj_GetJObjAtIndex(HSD_GObj* gobj, s32 idx);
/* lbairride.c: loads a joint (lbGetDummyJoint's) as a child of parent; returns it */
HSD_JObj* JObj_AddDummyChild(HSD_JObj* parent);
/* lbairride.c: resets jobj's rotate/scale/translate from its joint desc src (no-op if either is NULL) */
void lbCopyJointSRT(HSD_JObj* jobj, struct HSD_Joint* src);
void lbCopyJointSRTAll(HSD_JObj* jobj, struct HSD_Joint* src);
/* one step of a depth-first walk of a joint desc tree (*pn; stack depth *pd) */
void lbNextJoint(struct HSD_Joint** pn, s32* pd);
void Sboard_UpdateRecords(void);
void Sboard_UpdateScrollArrows(void);
void Sboard_InputThink(void);
void SboardStadium_InitScroll(void);
void SboardAirRide_UpdateRecords(void);
void SboardTopRide_UpdateRecords(void);
void SboardStadium_UpdateRecords(void);

/* AObj helpers over a JObj tree (JObj_IsAnimPlaying .. JObj_ReqAnimAllTOBJ). The flag-walk helpers take the object as void*
 * (their definitions do). */
s32 JObj_IsAnimPlaying(HSD_JObj* jobj);
s32 lbIsMatAnimPlaying(HSD_JObj* jobj);
void JObj_SetAllAOBJRateByFlags(struct HSD_JObj* obj, u32 mask, f32 rate);
void JObj_SetAllAOBJLoopByFlags(struct HSD_JObj* obj, u32 mask);
void lbCopyJObjSRT(HSD_JObj* src, HSD_JObj* dst);
void JObj_ReqAnimAllMOBJ(struct HSD_JObj* jobj, f32 frame);
void JObj_ReqAnimAllTOBJ(struct HSD_JObj* jobj, f32 frame);
/* lbjobj world-space helpers (0x80053F34, 0x80054414): out = the joint's world position of offset (NULL: the origin).
 * */
void JObj_GetWorldPosition(HSD_JObj* jobj, Vec3* offset, Vec3* out);
void JObj_SetOrientationMtx(HSD_JObj* jobj, Vec3* a, Vec3* b, Vec3* t, f32 s);
struct HSD_Joint* lbGetDummyJoint(void);
/* the first TEV register index >= start (below 7) that the material's TEV stages (colour output register), its constant
 * expressions and the caller's extra constant list leave free, -1 if none (lbcolanim_SetupTev). */
s32 lbFindFreeTevReg(s32 start, struct HSD_TevDesc* tev, union HSD_TExp* cnst, union HSD_TExp* extra);
s32 MObj_FindFreeTevReg(s32 start, struct HSD_MObj* mobj, union HSD_TExp* extra);
/* more functions of this file */
void JObj_Anim(struct HSD_JObj* jobj);
void JObj_AnimAllSub(struct HSD_JObj* jobj);

s32 fn_JObj_IsMatAnimRewinded(struct HSD_JObj* jobj);

void DObj_AnimAllTOBJ(HSD_DObj* dobj);
s32 lbGetTevRegColorArg(s32 i);
s32 lbGetTevRegKColorSel(s32 i);
s32 lbGetTevRegAlphaArg(s32 i);
s32 lbGetTevRegKAlphaSel(s32 i);

void JObj_CountVertsTris(struct HSD_JObj* jobj, u8 flag, s32* outA, s32* outB);

void JObj_ClearMOBJFlags(HSD_JObj* j, u32 flags);
void JObj_ClearAllMOBJFlags(HSD_JObj* j, u32 flags);
s32 JObj_IsMatAnimPlaying(HSD_JObj* jobj);

struct HSD_PObj;
s32 JObj_IsAObjPlaying(HSD_JObj* jobj);
s32 JObj_IsAObjRewinded(HSD_JObj* jobj);
s32 JObj_IsAnimRewinded(HSD_JObj* jobj);
void JObj_AnimAll(struct HSD_JObj* jobj);
void PObj_CountVertsTris(struct HSD_PObj* pobj, u8 flag, s32* outVerts, s32* outTris);
void JObj_SetInstance(HSD_JObj* jobj, HSD_JObj* child);
void JObj_ClearInstance(HSD_JObj* jobj);

struct HSD_MatAnim;
void JObj_GetPositionOrientation(HSD_JObj* jobj, Vec3* pos, Vec3* b, Vec3* c);
void DObj_AddTexAnimAll(HSD_DObj* dobj, struct HSD_MatAnim* anim);

void DObj_CountVertsTris(HSD_DObj* dobj, u8 flag, s32* outA, s32* outB);
void JObj_SetMOBJFlags(HSD_JObj* j, u32 flags);
void DObj_SetAllMOBJFlags(HSD_DObj* d, u32 flags);
void DObj_ClearAllMOBJFlags(HSD_DObj* d, u32 flags);
void JObj_SetAllMOBJFlags(HSD_JObj* j, u32 flags);

struct HSD_JObj;
void lbMakeOrientationMtx(Mtx m, Vec3* a, Vec3* b, Vec3* t, Vec3* s);
void JObj_GetOrientation(struct HSD_JObj* jobj, Vec3* a, Vec3* b, Vec3* c);
void JObj_AttachPosition(struct HSD_JObj* jobj, struct HSD_JObj* target);
void JObj_AttachPositionRotation(struct HSD_JObj* jobj, struct HSD_JObj* target);
void JObj_Detach(struct HSD_JObj* jobj);
void lbFormatBuildDate(const char* date, const char* time, char* buf);

struct HSD_JObj;
struct HSD_MatAnimJoint;
void JObj_AddTexAnimAll(struct HSD_JObj* jobj, struct HSD_MatAnimJoint* an);
void lbBlendJObjSRT(HSD_JObj* jobj1, HSD_JObj* jobj2, HSD_JObj* dst, f32 weight1, f32 weight2);
void JObj_AnimAllTOBJ(HSD_JObj* jobj);
struct HSD_MObj;
void MObj_Anim(struct HSD_MObj* mobj);

struct HSD_MatAnimJoint;
void lbNextMatAnimJoint(struct HSD_MatAnimJoint** pn, s32* pd);

#ifdef __cplusplus
}
#endif

#endif
