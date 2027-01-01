#ifndef GAME_GRYAKU_H
#define GAME_GRYAKU_H

/*
 * gryaku.c: the ground yaku (stage gimmick object) helpers that other modules call.
 *
 * Gr_StateChange is the yaku state change (the ground counterpart of Enemy_ActionStateChange and
 * the vc Machine_ActionStateChange): state, anim, joint index, flags, then the start frame, rate and blend.
 * all 8 parameters are real: every caller loads the blend float into f3 (100+ call sites), and the
 * definition takes it too (it reads only frame and rate; the codegen is the same either way).
 */

#include "types.h"
#include "dolphin/mtxtypes.h"

struct HSD_JObj;

struct GroundYaku;

#ifdef __cplusplus
extern "C" {
#endif

void Gr_StateChange(struct GroundYaku* gyp, s32 state, s32 anim, s32 idx, s32 flags, f32 frame, f32 rate, f32 blend);

struct HSD_GObj* gryaku_CreateCommonYakuByKind(s32 kind, s32 idx);

struct GroundYakuData* gryaku_GetCommonKindData(s32 kind);

struct GrGlobal;
struct HSD_GObj;
void gryaku_DestroyAllYaku(struct GrGlobal* gp);
void gryaku_CallAdhereUpdateFunc(struct HSD_GObj* gobj, s32 a, s32 b);
void gryaku_PlayAnimEntry(struct HSD_GObj* gobj, s32 idx, s32 a, s32 b, s32 c, f32 rate, f32 frame);
/* the yaku create (class 0xF GObj); data_kind indexes the stage's yaku data list (asserted against grGetYakuDataNum).
 * The stage-linked create wrappers take data_kind as their own 2nd argument and pass it straight through. */
struct HSD_GObj* grYakuCreate(s32 kind, s32 data_kind);
void grYakuTriggerThink(struct HSD_GObj* gobj);
void grYakuThink(struct HSD_GObj* gobj);
void grYakuPostColl(struct HSD_GObj* gobj);
void grYakuPhys(struct HSD_GObj* gobj);
void grYakuEnvColl(struct HSD_GObj* gobj);
void gryaku_ProcCheckHitCollision(struct HSD_GObj* gobj);
void gryaku_ProcDamageCallbacks(struct HSD_GObj* gobj);
void grYakuFreeUserData(void* data); /* the user-data dtor (GObj_InitUserData): a GroundYaku */
void fn_gryaku_ResetAnimState(struct HSD_GObj* gobj);
void grYakuInitData(struct HSD_GObj* gobj, s32 kind, void* data); /* the creators count GrData.yaku_num up next to the call */
/* the event create (yaku_static_data[data_kind]); grYakuBreakRock_Create / the event recovery zone create pass their
 * own 2nd argument through in r4, as the stage-linked creates do */
struct HSD_GObj* gryaku_CreateYakuFromStaticData(s32 kind, s32 data_kind);
/* the create on a stage part: idx is the GrGlobal part whose joint the yaku hangs on; kinds 62 / 63 pass their own
 * 2nd and 3rd arguments through */
void* gryaku_CreateYakuAtPart(s32 kind, s32 data_kind, s32 idx);
void grYakuTimedMotion_Create(void* ground, s32 data_kind); /* kind 61's create (gryakutimedmotion.c) */
void Lighthouse_Create(void* ground, s32 data_kind); /* kind 68's create (gryakulighthouse.c) */

void gryaku_DispatchGetPointFunc(struct HSD_GObj* gobj, s32 face, Vec3* pos);
void fn_gryaku_NoopInitCallback(void* gobj);

struct GrGlobal;
void grInitYakumono(struct GrGlobal* gp);
/* ground.c: the loaded yakumono archives (gryaku.c clears them, gryakudata.c loads them) */
extern void* ykDataCommon;                 /* YkCommon.dat; only its presence is tested */
extern struct GroundYakuData** ykDataAll;  /* Yakumono.dat: [kind], the data of the common yakumono */
void gryaku_ResetGlobalTables(void);
void grLoadYakumono(void);
void gryaku_CheckClassicalScalingNode(struct HSD_JObj* jobj, s32** arg1);

struct GrColl;
struct GroundYaku;
struct HSD_GObj;
struct MpColl;
s32 grYakuCallCollFunc(struct HSD_GObj* gobj, struct MpColl* mcp, struct GrColl* coll, s32 face, struct Vec3* pos);
void gryaku_SetActiveState(struct GroundYaku* gyp, s32 x);
struct HSD_GObj;
struct Vec3;
void fn_grYakuAirGliderMarker_Create(s32 arg0, s32 data_kind, Vec3* pos);
void grStationFire_StartAll(s32 data_kind, s32 base, s32 count);
void grStationFire_EndAll(void);
void grYakuSecretChamber_Create(struct HSD_GObj* ground, s32 data_kind, s32 eventpos_start, s32 eventpos_count);
struct HSD_GObj* grYakuUFO_StartOrCreate(s32 data_kind);
struct HSD_GObj* grYakuUFO_Create(s32 data_kind);
void grYakuUFO_Start(struct HSD_GObj* gobj);
s32 grYakuUFO_IsPointInside(struct HSD_GObj* gobj, struct Vec3* p);

struct GrFgmParam;
struct GroundYaku;
struct GroundYakuFgm;

void grYakuTimedMotion_Init(struct HSD_GObj* gobj, void* ground);
void grYakuTimedMotion_InitFgm(struct GroundYakuFgm* fgm, struct GrFgmParam* param);
void grYakuTimedMotionWait_Enter(struct HSD_GObj* gobj);
void grYakuTimedMotionWait_Anim(struct HSD_GObj* gobj);
void grYakuTimedMotionActive_Anim(struct HSD_GObj* gobj);
void grYakuStationFire_Anim(struct HSD_GObj* gobj);
void grYakuSecretChamber_Anim(struct HSD_GObj* gobj);
void grYakuUFO_Init(struct HSD_GObj* gobj);

void grYakuUFOArrive_Enter(struct HSD_GObj* gobj);
void grYakuUFOArrive_Anim(struct HSD_GObj* gobj);
void grYakuUFOArrive_Phys(struct HSD_GObj* gobj);
void grYakuUFOOpen_Enter(struct HSD_GObj* gobj);
void grYakuUFOOpen_Anim(struct HSD_GObj* gobj);
void grYakuUFOOpen_Phys(struct HSD_GObj* gobj);
void grYakuUFOHover_Enter(struct HSD_GObj* gobj);
void grYakuUFOHover_Phys(struct HSD_GObj* gobj);
void grYakuUFOClose_Enter(struct HSD_GObj* gobj);
void grYakuUFOClose_Anim(struct HSD_GObj* gobj);
void grYakuUFOClose_Phys(struct HSD_GObj* gobj);
void grYakuUFOLeave_Enter(struct HSD_GObj* gobj);
void grYakuUFOLeave_Anim(struct HSD_GObj* gobj);
void grYakuUFOLeave_Phys(struct HSD_GObj* gobj);
void grYakuUFO_Finish(struct HSD_GObj* gobj);
void spawnSecretChamberItems(struct GroundYaku* gyp, s32 loc, s32 arg);
void grYakuUFOHover_Anim(struct HSD_GObj* gobj);

/* the yaku work pool (grInit: 0x190-byte entries; the yaku creates allocate from it) */
extern struct HSD_ObjAllocData gryaku_userdata_objalloc_data;

#ifdef __cplusplus
}
#endif

#endif
