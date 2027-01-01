#ifndef GAME_GRAUDIO_H
#define GAME_GRAUDIO_H

/*
 * graudio.c: the ground's sound (fgm) entries and track groups. An entry is the 0x14-byte GroundYakuFgm below:
 * every yaku has one (GroundYaku.fgm, "fgmId < gyp->fgm.idDataNum") and GrGlobal holds the stage's map and zone
 * ones (GrGlobal.fgmAll, "fgmDataAll->mapDataNum <= Gr_MapFgm_NumMax").
 */

#include "types.h"

struct GrGlobal;
struct HSD_GObj;
struct GrIndiviFgmAll;

#define Gr_MapFgm_NumMax 12
#define Gr_ZoneFgm_NumMax 21

/* graudio_AllocFgmTrackByKind's kind */
enum {
    GrFgmTrackKind_Single,
    GrFgmTrackKind_Terminate = 2 /* 1: a multi track */
};

/* one sound id of a fgm entry (graudio_PlayFgmEntryId: `queued` picks lbaudio_QueueSFX over lbaudio_CheckVolumeAndPlay) */
typedef struct GroundYakuFgmId {
    /* 0x0 */ s32 id;
    /* 0x4 */ s8 queued : 1; /* played with lbaudio_QueueSFX (LbAudioGroup slot is_queued) instead of lbaudio_CheckVolumeAndPlay; the break yakus stop it before they go */
    s8 var_autoplay : 1;   /* play idData[0] as soon as the map fgm is set up (graudio_InitMapZoneFgm) */
} GroundYakuFgmId;

/* a sound (fgm) entry (graudio_ReleaseFgmEmitter: emitter, graudio_StopActiveFgmSlot: handle) */
typedef struct GroundYakuFgm {
    /* 0x0 */ GroundYakuFgmId* idData;
    /* 0x4 */ s32 idDataNum;
    /* 0x8 */ s32 track;            /* lbaudio_QueueSFX / lbaudio_CheckVolumeAndPlay's track argument:
                                   * graudio_AllocFgmTrackByKind (lbaudio_AllocMapSingleTrack) fills it,
                                   * lbaudio_ReleaseTrack marks it; graudio_PlayFgm passes it with idData[i].id */
    /* 0xC */ s32 emitter;          /* their third argument, the lbAudioGlobal.groups[] index:
                                   * graudio_AllocMapEmitter (lbaudio_AllocMapEmitter) fills it,
                                   * graudio_ConfigureEmitterMode positions it, lbaudio_ReleaseEmitter frees it */
    /* 0x10 */ s32 handle;          /* the playing sound (graudio_PlayFgm output) */
} GroundYakuFgm;

#ifdef __cplusplus
extern "C" {
#endif

void graudio_PlayFgmEntryId(GroundYakuFgm* fgm, s32 i);
s32 graudio_StopActiveFgmSlot(GroundYakuFgm* fgm);
void graudio_StopFgmEntry(GroundYakuFgm* fgm);
s32 graudio_AllocMapEmitter(s32 x);
s32 graudio_AllocFgmTrackByKind(s32 kind);
/* mode 0 = single, 1 = fixed position (Vec3*), 2 = linked to a spline (HSD_Spline*): lbaudio_SetEmitterNoPosition /
 * lbaudio_SetEmitterPosition / lbaudio_SetEmitterSpline. scale before position, as graudio_InitMapZoneFgm's call
 * evaluates them (the other order is 2 words off). */
void graudio_ConfigureEmitterMode(s32 mode, s32 track, f32 scale, void* position);
void graudio_ClearFgmEntry(GroundYakuFgm* fgm);
s32 graudio_IsFgmPlaying(GroundYakuFgm* fgm);
void graudio_InitMapZoneFgm(struct GrGlobal* gp);
void graudio_StopMapZoneFgm(struct GrGlobal* gp);
void graudio_ReleaseFgmTrack(GroundYakuFgm* fgm);
void graudio_ReleaseFgmEmitter(GroundYakuFgm* fgm);
void graudio_ReleaseEmitter(s32 track);
void graudio_PlayFgm(s32 id, s32 track, s32 emitter, s32 queued, s32* handle);
void graudio_PlayZoneFgm(struct GrGlobal* gp, s32 player, s32 idx, s32 sel, void* pos);
void graudio_ConfigureIndividualFgmEmitters(struct GrGlobal* gp, struct GrIndiviFgmAll* indiviFgmAll);
void graudio_UpdateIndividualFgmTimers(struct GrGlobal* gp, struct GrIndiviFgmAll* indiviFgmAll, s32* frameArray, s32 frameArrayNum);
void grInitStageEffects(struct HSD_GObj* gobj);

#ifdef __cplusplus
}
#endif

#endif
