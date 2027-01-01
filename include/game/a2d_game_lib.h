#ifndef _GAME_A2D_GAME_LIB_H_
#define _GAME_A2D_GAME_LIB_H_

/*
 * a2d_game_lib.cpp (0x802891C8..0x8028B974, src/game/a2d_game_lib.cpp: the file name is its assert string
 * String__a2d_game_lib_cpp): the a2d layer's JObj / AObj / texture / screen-quad helpers.  The FL_JObj_*ByFlags group of the
 * same file is declared in game/fl_jobj.h.  Prototypes, address order; only the
 * functions some caller declared in that form (the ones whose definitions take a file-local struct -- AnimSet, Obj,
 * Tex -- are not here yet).
 */

#include "dolphin/gx/GXEnum.h"
#include "types.h"
#include "game/fl_jobj.h"
#include "dolphin/mtxtypes.h"
#include "game/sctypes.h"

typedef struct HSD_JObj HSD_JObj;

#ifdef __cplusplus
extern "C" {
#endif
/* the i-th anim / matanim / shapeanim of model set s bound to jobj (asserts "jobj", "modelset") */
void FL_JObj_AddModelSetAnim(HSD_JObj* jobj, struct DynamicModelDesc* modelset, s32 i);

void FL_JObj_Roll(HSD_JObj* jobj, Vec3* a, Vec3* b, f32 angle);
struct HSD_JObj;
f32 FL_JObj_GetMaxAObjEndFrame(struct HSD_JObj* p);
f32 FL_JObj_GetMaxAObjFrame(void* p);
char* FL_Joint_GetName(void* n);
struct FL_JObj;
void FL_JObj_HideJoints(struct FL_JObj* p, char* a);
s32 FL_RandSpread(u16 a, u16 b, u16 n);
void FL_RandPickIndices(s32 n, s32 max, u16* out);
struct ProjParams;
void FL_ProjectExtentToScreen(struct HSD_CObj* cobj, struct ProjParams* proj, Vec3* pos, f32* o1, f32* o2, f32 dx, f32 dy);
struct HSD_CObj* FL_CObjCreateOrtho(s32 w, s32 h);
struct HSD_CObj;
void FL_SetupScreenDraw(struct HSD_CObj* cobj);
void FL_DrawScreenQuad(f32 x, f32 y, f32 w, f32 h, f32 s0, f32 t0, f32 s1, f32 t1);

u8 FL_JObj_IsAnyAObjRewinded(void* obj);

struct HSD_JObj;
struct RaceInfo;
struct RaceInfo* RaceInfo_Get(void); /* the live RaceInfo (gmGetRaceInfo) */
void* FL_InverseRotate(Vec3* v, Vec3* rot); /* v rotated by -rot (z, then y, then x) */
BOOL FL_CalcBillboardAngles(Vec3* angles, Vec3* rot);
void FL_JObj_SetAllMObjFlags(struct HSD_JObj* j, u32 flags);
struct HSD_ImageDesc;
void FL_ImageFree(struct HSD_ImageDesc* desc); /* frees desc->image_ptr (FL_ImageAlloc's buffer) and clears it */

/* the joint desc tree (HSD_Joint) / loaded HSD_JObj tree walks, both trees in step; a desc's name is the word
 * before it.  FL_Joint_FindJObj: the jobj whose joint name matches the glob `name`; FL_Joint_FindDObjDesc: the first DObj desc
 * (HSD_Joint.u list) whose name matches; FL_Joint_FindByJObj: the joint of `target`; FL_Joint_HideJObjs: hide (JOBJ_HIDDEN, all
 * children) every jobj whose joint name matches. */
struct HSD_Joint;
struct HSD_DObjDesc;
struct HSD_JObj* FL_Joint_FindJObj(struct HSD_Joint* n, struct HSD_JObj* j, char* name);
struct HSD_ImageDesc;
struct HSD_ImageDesc* FL_ImageAlloc(struct HSD_ImageDesc* t, u16 width, u16 height, GXTexFmt fmt);
struct HSD_DObjDesc* FL_Joint_FindDObjDesc(struct HSD_Joint* n, struct HSD_JObj* r, char* name);
struct HSD_Joint* FL_Joint_FindByJObj(struct HSD_Joint* n, struct HSD_JObj* j, struct HSD_JObj* target);
void FL_Joint_HideJObjs(struct HSD_Joint* n, struct HSD_JObj* j, char* name);
struct HSD_Obj;
void FL_Obj_Release(struct HSD_Obj* obj);

struct HSD_DObjDesc;
/* the name in the word before the desc, "" when it has none */
char* FL_DObjDesc_GetName(struct HSD_DObjDesc* p);
#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif
struct _HSD_TECnst;
void FL_SetTevConstants(struct _HSD_TECnst* clist);
#ifdef __cplusplus
}
#endif

#endif
