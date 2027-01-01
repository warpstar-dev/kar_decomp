#ifndef GAME_EFDATA_H
#define GAME_EFDATA_H

/*
 * Prototypes of the efdata functions.
 */

#include "types.h"

s32 efIsEffectKeyActive(u64); /* 0x802361A0 */
/* 0x80236284: ends the effect with key id (the model-effect anim procs efModelEndTimerProc / efModelEndAnimProc call it when eup->kill_at_end is set, efDestroyByKey otherwise). */
void efKillByKey(u64 id);
/* 0x802369E0 / 0x802369F0: set / clear efGlobal.cur_group, the group that effects spawned meanwhile join
   (efLib_Cb_DPtcl spawns its child with group efGlobal.cur_group); efModelAnimProc / efModelReqAnimByFlags bracket a
   model's JObj anim with them. */
void efSetCurrentGroup(s32 group);
void efClearCurrentGroup(void);
/* 0x80236968 / 0x802369A4: set / clear ep->b10 of the effect with key id (efModelAnimProc skips the anim while set). */
void efHoldAnimByKey(u64 id);
void efReleaseAnimByKey(u64 id);
/* 0x80236B38 / 0x80236B9C: for kind 0x3A98A / 0x3A9A9 effects with key id: store alpha in the model's fade.alpha
   and reapply it (efCopybombCam_SetFadeAlpha / efOnpucam_SetFadeAlpha). */
void efSetCopybombCamAlpha(u64 id, f32 alpha);
void efSetOnpucamAlpha(u64 id, f32 alpha);

void efKillGroup(s32 group);
void efSetPtclHidden(s32 ptclHidden);
void efSetModelHidden(s32 modelHidden);
s32 efIsModelHidden(void);

s32 efAllocGroup(void);
s32 efAllocGroupWithLink(void);
void efFreeGroup(s32 idx);
void efSetQuakeScale(u64 id, f32 a, f32 b);

s32 efGetAnimEndFrameByKey(u64 id);

void efPreloadEnemy(void);

s32 efLoadPtclMenu(void);
s32 efLoadPtclVehicle(void);
s32 efLoadCommon(void);
s32 efLoadEnemy(void);
s32 efLoadEnding(void);
s32 efLoadEnding2d(void);
void efLoadStage(s32 id);

void efShowGroupLink(s32 group);
void efPreloadCommon(void);
void efPreloadPtclVehicle(void);
struct HSD_Archive;
s32 efInstallBankGroup(struct HSD_Archive* ar, s32 kind, char* n1, char* n2, char* n3, char* n4);
s32 efInstallBankGroupReloc(struct HSD_Archive* ar, s32 kind, char* n1, char* n2, char* n3, char* n4);
struct HSD_Archive;
s32 efResolveModelData(struct HSD_Archive* ar, s32 kind);
s32 efInstallModelData(s32 i, void* v);

struct HSD_Generator;
void efOnGeneratorEnd(struct HSD_Generator* gp);
void efPreloadStage(s32 id);
void efDestroyGroup(s32 group);
struct HSD_CObj;
void efSetGroupOnlyCObj(s32 group, struct HSD_CObj* x);

struct EfModel;
s32 efInitBankGroup(s32 kind, void* cmdBank, s32* texBank, void* ref, s32* formBank);
struct EfModel* efGetModelData(s32 id);
s32 efIsKeyAlive(u64 id);
struct Vec3;
void efSetQuakePos(u64 id, struct Vec3* v);
s32 efIsPtclHidden(void);

/* TRUE while the effect lives; forgets the key of a dead one */
static inline s32 efCheckKey(u64* key)
{
    s32 alive = 0;
    if (*key != 0) {
        if (efIsKeyAlive(*key) != 0) {
            alive = 1;
        } else {
            *key = 0;
        }
    }
    return alive;
}

#endif
