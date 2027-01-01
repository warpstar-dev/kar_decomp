#ifndef _GAME_GRYAKULIB_H_
#define _GAME_GRYAKULIB_H_

/*
 * gryakulib (0x800F7A50-0x800F7B48; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"

struct HSD_GObj;
struct HitDamage;
void fn_gryakulib_NoopCallback(struct HSD_GObj* gobj, struct HitDamage* damage);
#include "dolphin/mtxtypes.h"

struct HSD_GObj;
s32 grYakuCheckGObjYakumono(struct HSD_GObj* gobj);
s32 grYakuGetKind(struct HSD_GObj* yakuGObj);
s32 grYakuGetState(struct HSD_GObj* gobj);
void gryakulib_GetModelRootPosition(struct HSD_GObj* gobj, Vec3* out);
s32 fn_grYakuFindActiveRockPos(Vec3* out); /* the breakable rock's lookup (CPU city decide) */
/* definer form (gryakucoll.c) */
struct GroundYaku;
void gryakulib_RefreshCollisionSegments(struct GroundYaku* gyp);
/* the yaku init passes 0.0f in f1 as a fourth argument the body does not read */
void gryakulib_SetOrientationBasis(struct GroundYaku* gyp, Vec3* a, Vec3* b, f32 f);

struct GroundYaku;
/* the yaku opcode stream (GroundYaku.script): set to an anim entry's script, step, clear */
struct GroundYaku;
struct HitCapsule;
struct HitObject;
struct HitResult;
struct Vec3;
void gryakulib_GetAnchorWorldTranslate(struct HSD_GObj* gobj, s32 idx, Vec3* out);
s32 fn_grYakuFindRecoveryZonePos(struct Vec3* pos, struct Vec3* out); /* 0x800F7E30 */
s32 fn_grYakuFindLighthouseLightPos(struct Vec3* pos, struct Vec3* out); /* 0x800F7E50 */
u32 gryakulib_RandomChooseKOfNMask(s32 n, s32 k);
struct HitObject* grYakuGetHitColl(struct HSD_GObj* gobj);
void grLoadYakumonoCommon(void);
void gryakulib_CollisionDamageEffectCallback(struct HSD_GObj* gobj, s32 damaged, struct HitResult* seg, struct HitCapsule* src, f32 damage, f32 amount);
void gryakulib_FreeCollisionHandle(struct GroundYaku* gyp);
void gryakulib_CheckRiderCollision(struct GroundYaku* d);
void gryakulib_CheckMachineCollision(struct GroundYaku* d);
void gryakulib_CheckProjectileCollision(struct GroundYaku* d);
void gryakulib_UpdateAttackerPly(struct GroundYaku* d);
void grYakuAddDamage(struct GroundYaku* d, f32 f);
void grYakuRunFrameCommands(struct GroundYaku* d);
void grYakuSetFrameCommandStream(struct GroundYaku* gyp, s32 stream);
void grYakuClearScript(struct GroundYaku* d);

void grLoadYakumonoMain(void);
void gryakulib_GetAnchorWorldAxisZ(struct HSD_GObj* gobj, s32 idx, Vec3* out);
void gryakulib_GetAnchorWorldAxisX(struct HSD_GObj* gobj, s32 idx, Vec3* out);
void gryakulib_BreakNearbyCityTargets(struct Vec3* pos, f32 f);

struct GroundYaku;
void grYakuSetForceVisible(struct GroundYaku* gyp);

struct GroundYaku;
struct HitInit;
s32 gryakulib_GetStageYakuNum(s32 key); /* the stage's key lookup (cpCheerYakuBreak passes a yakumono kind) */
void grPreloadYakumono(s32 kind);
void fn_gryakulib_UpdateHitSlot(struct GroundYaku* d, s32 slot, s32 idx, struct HitInit* desc, s32 kind);
void grYakuSetupFixed(struct GroundYaku* d);
void grYakuSetupMoving(struct GroundYaku* d);
void grYakuForceVisible(struct GroundYaku* d);

void grYakuInitHurtData(struct GroundYaku* d);

static inline struct GroundYaku* getYaku(struct HSD_GObj* gobj) { return gobj->user_data; }

#endif
