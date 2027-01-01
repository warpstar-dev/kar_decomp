#ifndef GAME_EFFECT_H
#define GAME_EFFECT_H

/*
 * effect.c: the effect object pools.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/efglobal.h"

#ifdef __cplusplus
extern "C" {
#endif

void efInitObjAllocs(void);
/* 0x802344DC: allocates an ep for the particle generator gp (alt: from efGlobal.alt_obj_alloc) and links it into
   efGlobal.effect_top (ep->kind = kind, ep->group = group, ep->u.gen.gp = gp, the key from gp->idnum). */
EfObj* efCreatePtclObj(s32 kind, struct HSD_Generator* gp, s32 group, s32 alt);
/* 0x80234CF0: the particle link of effect group `group` (efGlobal.tbl[group].linkNo; asserts 0 <= group < 0x206). */
s32 efGetGroupLinkNo(s32 group);
/* 0x80234A04: the ep of generator gp (an is_model-clear ep with u.gen.gp == gp, in effect_top[gp->idnum % 32]);
   *prevp = its predecessor in the list. */
EfObj* efFindObjByGenerator(struct HSD_Generator* gp, EfObj** prevp);
/* 0x80234DFC: a model effect is drawn only through cobj (eup->only; efRequest passes args.cobj). */
void efSetOnlyCObj(EfObj* o, struct HSD_CObj* cobj);
/* 0x80234E18: ep->no_fog = 1 (the render passes efDrawModels / efDrawModelsNoFog split on it). */
void efSetNoFog(EfObj* o);
/* 0x802342F8: the ep with key id (efRequest's return value); *prevp = its predecessor (prevp may be NULL). */
EfObj* effect_FindEntryByOwnerKey(u64 id, EfObj** prevp);
/* 0x8023475C: the same for a model effect's GObj (ep->is_model = 1, ep->u.gobj = gobj). */
EfObj* efCreateModelObj(s32 kind, struct HSD_GObj* gobj, s32 group, s32 alt);

void effect_DestroyEntry(EfObj* o, EfObj* prev, s32 flag);
s32 efIsGroupHidden(s32 group);
void efUnlinkObj(EfObj* ep, EfObj* before);
void efFreeObj(EfObj* o);
s32 efUnrefObj(EfObj* o);

#ifdef __cplusplus
}
#endif

/* the callbacks efInit and its variants install: HSD_JObjSetJSoundCallback, HSD_JObjSetDPtclCallback, and the generator
 * hook stored in var_psChildGeneratorCallback (effect.c) */
struct HSD_JObj;
struct HSD_Generator;
s32 efLib_Cb_SPtcl(s32 unused0, s32 unused1, s32 id, struct HSD_JObj* c);
s32 efLib_Cb_DPtcl(s32 unused0, s32 unused1, s32 id, struct HSD_JObj* c);
void efOnChildGenerator(struct HSD_Generator* g, struct HSD_Generator* p, s32 unused, s32 q);
void efInit(void);
void efInitEnemy(void);

void efInitEnding(void);
void efInitEnding2d(void);
void efCreateAssemblyDisp(void);
void efFreeAssemblyDisp(void);

struct EfObj;
EfUser* efAllocUser(void); /* an EfUser from efGlobal.gobj_data_alloc (0x98 bytes) */
void efInitUser(EfUser* eup, s32 kind, struct HSD_GObj* gobj);
void efSetParent(struct EfObj* o, struct EfObj* parent);

struct EfObj;
struct GhWork;
struct HSD_GObj;
struct Vec3;
void ghUpdatePos(struct GhWork* p); /* moves the object along the replay recording (game/replay.h) */
void ghSetOrientation(struct GhWork* p, struct Vec3* a, struct Vec3* b);
void ghApplyModelMatrix(struct GhWork* p);
void ghLoadCommon(void);
void ghLoadRecorderBuffer(void);
void ghGX(struct HSD_GObj* g, u32 pass);
void ghAdvanceAnim(struct GhWork* p);
void ghStartAnim(struct GhWork* p, f32 fa, f32 fb);
struct HSD_CObj;
s32 ghIsInView(struct GhWork* p, struct HSD_CObj* cobj);
void ghCopyAttr(struct GhWork* p);
void efInitMenu(void);
void efInitVehicle(void);
void efCreateModelDisp(void);
void efCreatePtclDisp(void);
void efCreateMenuPtclDisp(void);
struct HSD_GObj* efCreateAssemblyGObj(void);
void efCreateEndingPtclDisp(void);
struct EfObj* efAllocObj(s32 alt);

struct GhWork;
void ghRecordPos(void);
void ghAnimJObj(struct GhWork* p);
void efInitStage(s32 kind);

struct HSD_GObj;
void ghThink(struct HSD_GObj* gobj);
void ghAnimThink(struct HSD_GObj* gobj);
void ghUpdatePrevPos(struct HSD_GObj* g);
void ghClearRecorder(void);
s32 ghInitRecorder(void);
void fn_ghStartRecord(s32 player, s8 b);
void ghFinishLapRecord(void);

void ghInit(void);
f32 efRandf(void);

#endif
