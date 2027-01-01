#ifndef GAME_LBAUDIO_H
#define GAME_LBAUDIO_H

/*
 * Prototypes of the lbaudio functions.  The fn_lbaudio_* names rest on weaker evidence than the plain ones (most come
 * from refs/kar_wj).
 *
 * lbAudioGlobal (.bss 0x80538088, 0x17A28 bytes), the lbaudio.c state.  Layout = the majority
 * type per offset over the 76 units that viewed it locally; names only where
 * lbaudio.c's own strings say what a field is, the rest keep their offset (xNNN).
 */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/sfxid.h" /* SfxId: the sound ids the play functions take */

struct HSD_Spline;

#define LbAudio_File_Max 16
#define LbAudio_Suspend_Max 4
#define LbAudio_Track_Auto_Start 0x22
#define LbAudio_Track_Auto_End 0x17F

/* 0x10: one of the 16 sound-file slots in lbAudioGlobal (0x17380): lbaudio_RequestFileSlotAsync(file, bank) /
 * lbaudio_LoadFileSlotSync(file, bank, lang) fill a free one with HSD_SynthSFXLoad(path, bank, ..)'s result. */
typedef struct LbAudioSlot {
    s32 bank;       /* HSD_SynthSFXLoad's bank argument; lbaudio_FreeBankForFile / lbaudio_UnloadBank free the slots of a bank */
    s32 file;       /* the file id (lbAudioSsmFiles), -1 = free */
    s32 handle;     /* HSD_SynthSFXLoad's handle; its load callback lbaudio_OnFileLoaded finds the slot by it */
    s32 state;      /* 0 free, 1 loading, 2 loaded */
} LbAudioSlot;

/* lbAudioGlobal.track_status: the audio debug page prints the counts as "track f%d s%d m%d o%d r%d"
 * (lbaudio_GetTrackStates: free, single, multi, other, released); the single tracks get voice limit 1
 * (axdriver_SetTrackVoiceLimit), the multi tracks 999; graudio.c asserts GrFgmTrackKind_Single for the first. */
typedef enum LbAudioTrackStatus {
    LbAudioTrack_Free,
    LbAudioTrack_Released, /* lbaudio_ReleaseTrack; lbaudio_AllocTrack takes it again once its voices are silent */
    LbAudioTrack_Single,   /* lbaudio_Alloc<Owner>SingleTrack */
    LbAudioTrack_Multi,    /* lbaudio_Alloc<Owner>MultiTrack */
} LbAudioTrackStatus;

/* lbAudioGlobal.track_owner: the rows of lbaudio_AllocTrack's "track used list" report */
typedef enum LbAudioTrackOwner {
    LbAudioTrackOwner_None,
    LbAudioTrackOwner_Rider,
    LbAudioTrackOwner_Vehicle, /* the machines (lbaudio_AllocMachine*Track) */
    LbAudioTrackOwner_Weapon,
    LbAudioTrackOwner_Enemy,
    LbAudioTrackOwner_Item,
    LbAudioTrackOwner_Map,
} LbAudioTrackOwner;

/* LbAudioGroup.kind: the owner column of the audio debug page (dbAudioPrint) */
typedef enum LbAudioGroupKind {
    LbAudioGroupKind_None,    /* "-": free */
    LbAudioGroupKind_Default, /* "default" (lbaudio_AllocDefaultEmitter) */
    LbAudioGroupKind_Player,  /* "pl" + instance; machines use instance 5, printed "pl-" */
    LbAudioGroupKind_Weapon,  /* "wp" */
    LbAudioGroupKind_Enemy,   /* "en" */
    LbAudioGroupKind_Item,    /* "it" */
    LbAudioGroupKind_Map,     /* "mp" */
    LbAudioGroupKind_Other,   /* "ot" */
} LbAudioGroupKind;

/* 0x10: one of a group's four sound slots (lbaudio_QueueSFX fills a free one: sfx, next handle -1, track, bit 0x80 of 0xC;
 * its handle is (group << 4) | 0x80000000 | slot). */
typedef struct LbAudioGroupSlot {
    SfxId sfx_id;     /* -1 = free */
    s32 fgm_instance; /* the playing sound's handle, -1 = none (lbaudio_StopTrackHandleChain follows it) */
    s32 audio_track;
    u8 is_queued : 1; /* names from refs/UnclePunch_hoshi audio.h AudioEmitterData.sounds[4] (0x58, the same 0x10 rows) */
    u8 bC_0 : 7;
    u8 padD[3];
} LbAudioGroupSlot;

/* 0xB8: one of the 0x200 audio groups (lbAudioGlobal.groups).  lbaudio.c:4187 asserts `gp->req`
 * on bit 0x20 of 0x54 of &groups[i] (lbaudio_StartQueuedSFX). */
/* the audio debug page (dbAudioPrint) prints a group as "no owner sw flg ig sg v s d range dist vol pan spa
 * pitch pr mix": owner = kind (0 none, 1 default, 2 pl, 3 wp, 4 en, 5 it, 6 mp, 7 ot) + instance, sw = muted
 * (dbAudioInput toggles it), flg = init / req / dist_kind == 1, ig / sg (voice owners), v = their playing voices,
 * s = slots in use, d = queued_num, mix only when mix_on.  the field names are those labels, spelled as the
 * community map (refs/UnclePunch_hoshi audio.h AudioEmitterData) has them.  dist_kind is the position mode (LbAudioDistKind). */
/* LbAudioGroup.dist_kind: the name is lbaudio.c's own, from the report in the position switch's default case
 * ("owner=%d dist_kind=%d" with kind and this member).  How the listener distance is found: */
typedef enum LbAudioDistKind {
    LbAudioDistKind_None,       /* allocated (lbaudio_AllocVirtualGroup) or free: no position */
    LbAudioDistKind_Release,    /* lbaudio_ReleaseEmitter while voices still play: the debug page's "r"; reused once they stop */
    LbAudioDistKind_NoPosition, /* lbaudio_SetEmitterNoPosition: no position either (graudio mode 0) */
    LbAudioDistKind_Position,   /* lbaudio_SetEmitterPosition: pos + range (the debug draw joins prev_pos and cur_pos) */
    LbAudioDistKind_Spline,     /* lbaudio_SetEmitterSpline: cur_pos = the point of spline nearest each listener (the debug
                                 * draw walks its control points) */
} LbAudioDistKind;
typedef struct LbAudioGroup {
    LbAudioGroupKind kind; /* debug page owner kind (hoshi AudioEmitterData.kind) */
    s32 instance;   /* debug page owner index (hoshi instance) */
    LbAudioDistKind dist_kind; /* (hoshi: state) */
    Vec3 pos;       /* AudioEmitter_SetPosition(id, pos) (hoshi map; lbaudio_SetEmitterPosition) */
    Vec3 cur_pos; /* where the sound is this frame: pos (dist_kind 3; lbaudio.c groupUpdatePos) or the point of the
                     * spline nearest each listener (dist_kind 4, splArcLengthNearestPoint); the listener distance is
                     * measured from it */
    Vec3 prev_pos; /* cur_pos of the last frame, a spline emitter: of this frame (the doppler term: PSVECDistance(listener prevPos, prev_pos)) */
    f32 range;      /* debug page "range" (hoshi range) */
    struct HSD_Spline* spline; /* the spline the sound runs along in dist_kind 4 (lbaudio_SetEmitterSpline) */
    f32 distance;   /* debug page "dist" (hoshi distance) */
    u8 pad3C[0x40 - 0x3C];
    s16 ig;         /* debug page "ig" (hoshi ig) */
    s16 sg;         /* debug page "sg": the sound generator (hoshi sg) */
    s16 volume;     /* debug page "vol" (hoshi volume) */
    s16 pitch;      /* debug page "pitch" (hoshi pitch) */
    s16 pan;        /* debug page "pan" (hoshi pan) */
    s16 spa;        /* debug page "spa" (hoshi spa) */
    s16 var_spatial_scale;                  /* 0x4C: 0xFF at alloc: scales the distance volume before the global one */
    s16 doppler_add;                    /* 0x4E: 0 at alloc: added to the doppler pitch */
    s16 mix;        /* debug page "mix" (hoshi mix) */
    s16 pri;        /* debug page "pr" (hoshi pri) */
    u8 muted : 1;   /* the debug page's "sw" column ("x" when set, "o" else; the page toggles it): the group's voices
                     * are updated at volume 0 (lbaudio_SetVoiceParams callers in lbaudio.c); the debug draw shows it
                     * red */
    u8 init : 1;    /* the "i" of the "flg" column: set when the group is allocated, cleared by its first update (which
                     * then forces the volume / pan change and starts cur_pos = prev_pos); the debug draw skips it */
    u8 req : 1;
    u8 mix_on : 1;  /* the "mix" column is printed only while set: the group's voices get HSD_AudioSFXSetMix(mix); set
                     * for the player and weapon emitters (lbaudio_UpdateSpatialTrack sets mix 0x2D while cur_pos is
                     * where grIsInMixArea holds) */
    /* the other position switches, one per debug page column lbaudio_UpdateSpatialTrack derives from the listener
     * distance; all set by lbaudio_AllocVirtualGroup, the PanOnly emitters clear vol_on / pitch_on / pri_on */
    u8 pitch_on : 1; /* "pitch": the doppler offset (+-95 by the change of the distance since the last frame) + doppler_add */
    u8 pan_on : 1;   /* "pan": lbaudio_CalcSurroundPan's left / right pan, else centre (0x7F) */
    u8 spa_on : 1;   /* "spa": lbaudio_CalcSurroundPan's surround pan, else 0 */
    u8 vol_on : 1;   /* "vol": the distance gain (HSD_SynthDBxToVol) * var_spatial_scale * spatial_volume, else 255 */
    u8 pri_on : 1;   /* "pr": the priority offset falls with the distance (down to -8), else 0 */
    u8 queued_num : 3; /* the "d" column: the number of queued[] track requests (lbaudio_StartQueuedSFX starts them, then clears it) */
    u8 var_dist_from_center : 1; /* a position emitter: pitch and doppler take the distance to the centre, else range is taken off it (lbaudio_UpdateSpatialTrack) */
    u8 b55_0 : 3;
    u8 pad56[0x58 - 0x56];
    LbAudioGroupSlot slots[4];
    struct {
        SfxId sfx;
        s32 track;
    } queued[4]; /* lbaudio_StartQueuedSFX starts the first queued_num of them (lbaudio_StartTrack(sfx, track, group)), then clears queued_num */
} LbAudioGroup;

/* 0x17A28: lbAudioGlobal. */
typedef struct LbAudioGlobal {
    s32 lang;  /* the language the sound files are picked by (lbAudioStreamFiles / lbAudioSsmFiles lang;
                * lbaudio_SetLanguage sets it, lbaudio_GetLanguage returns it; lbaudio_ChangeLanguage reloads the playlist on a change) */
    u8 pad4[0x10 - 0x4];
    s32 largest_ssm_sizes[9]; /* hoshi Audio3D.largest_ssm_sizes; set by FGM_IndexLargestSSMSize (hoshi map) */
    s16 stream_volume; /* lbaudio_SetStreamVolume: the last volume given to HSD_SynthStreamSetVolume (vol / 255) */
    s16 bgm_master;    /* the BGM volume applied with fn_axdriver_SetStreamMasterVolume: bgm_volume, 0 while !bgm_on */
    s16 fgm_master;    /* the FGM volume applied with HSD_SynthSFXSetMasterVolume (all synth SFX): fgm_volume, 0 while !fgm_on */
    s16 bgm1_volume;   /* stream slot 1's music volume (lbaudio_FadePrimaryBGMVolume fades it; lbaudio_PlayPrimaryBGM plays at it) */
    s16 bgm2_volume;   /* stream slot 2's music volume (lbaudio_PlaySecondaryBGMFile plays the secondary music at it) */
    s16 spatial_volume; /* the master gain (0..255) of the positional groups' voices (vol_on: the distance gain * var_spatial_scale / 255 *
                         * spatial_volume / 255); lbaudio_SetSpatialVolume sets it, lbaudio_LowerSpatialVolume / lbaudio_RaiseSpatialVolume 0xCC / 0xFF */
    u8 fgm_volume;     /* lbaudio_AdjustFGMVolume's requested FGM volume (0..255) */
    u8 bgm_volume;     /* lbaudio_AdjustBGMVolume's requested BGM volume (0..255) */
    u8 fgm_on : 1;     /* the audio debug page's "fgm" switch (lbaudio_SetFGMOn) */
    u8 bgm_on : 1;     /* the audio debug page's "bgm" switch (lbaudio_SetBGMOn; it also stops the stream slots) */
    u8 var_listener_reset : 1; /* the next lbaudio_UpdateSingleListener takes the new position as the previous one too (no doppler jump) */
    u8 bgm1_paused : 1; /* stream slot 1 (the primary music) is paused: every writer pairs 1 with axdriver_PauseSlot(1)
                         * (lbaudio_PausePrimaryBGM, lbaudio_PauseBGM, lbaudio_PlaySecondaryBGMFile,
                         * lbaudio_PlayCityIsogiBGM) and 0 with ResumeSlot(1) / StopSlot(1); while set, a primary music
                         * started anew starts at volume 0 and paused (lbaudio_PlayPrimaryBGM,
                         * lbaudio_RestartPrimaryBGM, lbaudio_PlayCityIsogiBGM) */
    u8 legendary_bgm : 1; /* set by lbaudio_PlayLegendaryMachineBGM ("jp/dragoon.hps"): while set the other BGM requests
                           * (city isogi, secondary BGM, fades, lbaudio_StopSecondaryBGM) do nothing; cleared by
                           * lbaudio_Init / lbaudio_StopPrimaryBGM / lbaudio_StopBGM */
    u8 b42_2 : 1;
    u8 b42_1 : 1;
    u8 b42_0 : 1;
    u8 track_status[0x15E]; /* hoshi Audio3D.tracks.status: 0 free, 1 released, 2 single, 3 multi (lbaudio_GetTrackStates counts them) */
    u8 track_owner[0x15E];  /* "warning: stop track owner differ" compares owner with track_owner[idx] */
    u8 sg_status[0x3B]; /* hoshi Audio3D.sg_status: 1 while sound generator id i + 4 is taken by a group's ig / sg
                         * (lbaudio_AcquireSoundGenerator hands one out; freed once axdriver_CountPlayingOwnerVoices(id) is 0) */
    u8 pad33A[0x33C - 0x33A];
    LbAudioGroup groups[0x200];
    u8 pad1733C[0x1737C - 0x1733C];
    void* playlist;  /* lbaudio.c:1131 assert(lbAudioGlobal.playlist) after loading it (lbaudio_ChangeLanguage) */
    LbAudioSlot slots[0x10];
    s32 bgm1_id;   /* the music id playing in stream slot 1 (lbaudio_PlayPrimaryBGM; 0 = none) */
    s32 bgm2_id;   /* the secondary music id in stream slot 2 (lbaudio_PlaySecondaryBGMFile) */
    Vec3 prev_listener_pos; /* lbaudio_UpdateSingleListener: the listener position of the previous frame (reset from the new one while var_listener_reset) */
    s32 var_startpos_audio_handle;
    s32 track_release_tick[0x15E]; /* tick_num when track_status[track] became 1 (released); the release ages of lbaudio_AllocTrack's "track used list" report */
    s32 play_stats[5]; /* sound-start counts (debug): [0] voices started this frame (lbaudio_StartTrack), [1] last frame's,
                        * [2] the peak, held for 300 frames ([3] its age), [4] the all-time peak (lbaudio_UpdateSingleListener's update); the audio
                        * debug page (dbaudio.c) prints [1] / [2] / [4] after "peak" */
    s32 tick_num;  /* hoshi Audio3D.tick_num: incremented every audio frame */
} LbAudioGlobal;

extern LbAudioGlobal lbAudioGlobal;

/* 0x10: one entry of lbAudioStreamFiles (0x45 entries, defined with the lbaudio .data in lbaudio.c): the
 * .hps stream of a music id per language; the lookups (lbaudio_PlayPrimaryBGM, lbaudio_RestartPrimaryBGM, ...) fall back to
 * lang 1 when the wanted one has none. */
typedef struct LbAudioFilePath {
    s32 id;
    s32 lang;
    char* path;
    s32 xC;
} LbAudioFilePath;

extern LbAudioFilePath lbAudioStreamFiles[];

/* 0x38: the audio debug page state (dbAudioInit resets it; dbAudioInput drives it from the pad, dbAudioPrint prints the
 * page, dbAudioDraw draws the selected group, dbAudioCreateGObj / dbAudioCreateWindow create its GObj / window).  Page 0 toggles
 * "bgm" / "fgm" (lbaudio_SetBGMOn / lbaudio_SetFGMOn), page 1 scrolls the 0x200 groups 11 rows at a time. */
typedef struct LbAudioDebug {
    /* 0x00 */ s32 bgm; /* "o bgm" / "x bgm" */
    /* 0x04 */ s32 fgm; /* "o fgm" / "x fgm" */
    /* 0x08 */ s32 x8;
    /* 0x0C */ s32 active; /* the page is shown */
    /* 0x10 */ s32 x10;
    /* 0x14 */ struct DbgWin* win;
    /* 0x18 */ s32 page; /* 0..2, cycled by holding the button for 100 frames */
    /* 0x1C */ s32 holdTimer;
    /* 0x20 */ s32 cursor; /* page 0's item */
    /* 0x24 */ s32 frame; /* blink counter */
    /* 0x28 */ s32 scroll; /* page 1's first group */
    /* 0x2C */ s32 row; /* page 1's selected row */
    /* 0x30 */ struct HSD_GObj* gobj;
    /* 0x34 */ s32 x34;
} LbAudioDebug;

extern LbAudioDebug lbAudioDebug;

/* 0xC: one of the 21 entries of lbAudioStageFGMs (the lbaudio .data in lbaudio.c): the FGM file of a key
 * (lbaudio_LoadStageFGM / lbaudio_LoadStageFGMSync take the match whose lang is lbAudioGlobal.lang, else the last
 * one). */
typedef struct LbAudioStageFGM {
    s32 key;
    s32 file; /* the file slot request (lbaudio_RequestFileSlotAsync / lbaudio_LoadFileSlotSync) */
    s32 lang; /* compared with lbaudio_GetLanguage() (lbAudioGlobal.lang), as LbAudioFilePath.lang */
} LbAudioStageFGM;

#ifdef __cplusplus
extern "C" {
#endif

void lbaudio_ReleaseTrack(s32); /* 0x8005D64C */
void lbaudio_ReleaseEmitter(s32); /* 0x8005E08C */
s32 lbaudio_StopTrackHandleChain(s32); /* 0x8005E7D8 */
void lbaudio_PlayKetteiSFX(void); /* 0x80061658 */
void lbaudio_PlayCancelSFX(void); /* 0x800616C8 */
/* more menu sounds (lbaudio.c). */
void lbaudio_PlayKetteiPreSFX(void); /* 0x80061690 */
void lbaudio_PlayBeepSFX(void); /* 0x80061734 */
/* sound helpers. */
s32 lbaudio_PlaySFXFullVolume(SfxId id); /* 0x8006176C: returns HSD_AudioSFXStart's handle */

/* lbaudio entry points (forms from the definitions). */
s32 lbaudio_GetSoundMode(void);
void lbaudio_FreeBankForFile(s32 bank, s32 file); /* 0x8005BA38 */
s32 lbaudio_LoadFileSlotSync(s32 file, s32 bank, s32 lang); /* 0x8005C298 */
s32 lbaudio_AllocTrack(void); /* 0x8005C6DC */
s32 lbaudio_AllocVirtualGroup(LbAudioGroupKind kind, s32 instance); /* 0x8005D864 */
void lbaudio_SetEmitterNoPosition(s32 id); /* 0x8005DB20 */
void lbaudio_SetEmitterPosition(s32 id, Vec3* pos, f32 range); /* 0x8005DB44 */
void lbaudio_SetEmitterSpline(s32 id, struct HSD_Spline* spline, f32 range); /* 0x8005DB98 */
s32 lbaudio_IsTrackHandlePlaying(s32 h); /* 0x8005E108 */
s32 lbaudio_IsPrimaryBGMPlaying(void); /* 0x8005E184 */
s32 lbaudio_PlayPrimaryBGM(s32 id); /* 0x8005E1A8 */
s32 lbaudio_StopBGM(void); /* 0x8005E5D0: stops the two BGM slots, returns 1 */
void lbaudio_StopAllFGM(void); /* 0x8005E788 */
s32 lbaudio_StopTrack(s32 track, s32 owner); /* 0x8005EA20 */
/* the track / emitter allocators and the volume start (lbaudio.c's definitions) */
s32 lbaudio_AllocRiderSingleTrack(void);
s32 lbaudio_AllocRiderMultiTrack(void);
s32 lbaudio_AllocPlayerEmitter(s32 a);
s32 lbaudio_StartTrackWithVolume(SfxId sfx, s32 track, s32 kind, s32 level);
/* 0x80061620: sfx 0x10003 on every cursor move. Unprototyped: the body reads no argument, but the menu input
 * handlers (LAN_SelectThink, LAN_AirRideThink, ...) call it with the tested `pressed & mask` still in r3. */
void lbaudio_PlayCursorSFX();
void lbaudio_PlayCountSFX(void); /* 0x800616FC */

/* the sound-test menu's lbaudio calls (forms from the definitions). */
void lbaudio_SetLanguage(s32 lang); /* 0x8005B918: sets lbAudioGlobal.lang */
s32 lbaudio_GetLanguage(void); /* 0x8005B924: returns lbAudioGlobal.lang */
s32 lbaudio_SetVoicePitch(s32 ch, s32 pitch); /* 0x8005F6A8 */
void lbaudio_SetStreamVolume(s32 vol); /* 0x8005FA48 */
void lbaudio_AdjustFGMVolume(s32 vol); /* 0x8005FAE4 */
void lbaudio_AdjustBGMVolume(s32 vol); /* 0x8005FB64 */
void lbaudio_SetFGMOn(s32 on); /* 0x8005FD38 */
void lbaudio_SetBGMOn(s32 on); /* 0x8005FD9C */
void lbaudio_SetVoiceParams(s32 idx, s32 vol, s32 pitch, s32 pan, s32 spa, s32 pri, s32 mix);
/* graudio.c's lbaudio calls. */
void lbaudio_LoadStageFGM(s32 ground_id); /* 0x8005A474; the 5 scene loaders pass stGetGroundId(..)'s result (they declared it (void) and left it in r3) */
void lbaudio_LoadStageFGMSync(s32 ground_id); /* 0x8005A660 */
s32 lbaudio_AllocMapSingleTrack(void);
s32 lbaudio_AllocMapMultiTrack(void); /* 0x8005D5C8 */
s32 lbaudio_AllocMapEmitter(s32 a);
s32 lbaudio_QueueSFX(SfxId sfx, s32 track, s32 kind); /* 0x8005F3E8: queues sfx in a free slot of group `kind` */

/* more functions of this file */
void lbaudio_InitAuxEffects(void);
s32 lbaudio_IsFileLoading(s32 file);
s32 lbaudio_IsFileInSlot(s32 file);
void lbaudio_OnFileLoaded(s32 handle);
s32 lbaudio_RequestFileSlotAsync(s32 file, s32 bank);
void lbaudio_FreePlaylist(void* playlist);
void lbaudio_GetTrackStates(s32* arg0, s32* arg1, s32* arg2, s32* arg3, s32* arg4);
s32 lbaudio_AcquireSoundGenerator(LbAudioGroup* snd, s32 alt);
void lbaudio_DecodeGroupHandle(u32 h, s32* voice, s32* slot);
s32 lbaudio_IsGroupHandle(s32 h);
void lbaudio_PausePrimaryBGM(void);
char* lbaudio_GetSSMFileName(s32 file, s32 lang); /* the sound table entry's file name (lbAudioSsmFiles[i].name) */
s32 lbaudio_GetLargestSSMSizeInGroup(s32 key);
void lbaudio_SetSpatialVolume(s32 vol);
void lbaudio_StartQueuedSFX(void* unused, s32 i);
void lbaudio_Proc(struct HSD_GObj* gobj);
s32 lbaudio_GetPan(s32 i);
s32 lbaudio_GetSurroundPan(s32 i);
s32 lbaudio_GetPitch(s32 i);
s32 lbaudio_GetPriority(s32 i);

s32 PadAlarm_IsTimerElapsed(s32 i);
void PadAlarm_ReceiveMessage(s32 i);
void PadAlarm_RenewMasterStatus(void);
void PadAlarm_RenewCopyStatus(void);
void PadAlarm_SendMessage(s32 i);
void PadAlarm_SetReqPeriod(u64 req_period);
void PadAlarm_ApplyReqPeriod(void);
void PadAlarm_CancelAlarm(void);


void lbaudio_LoadInGameSoundBanks(void);
void lbaudio_LoadTopRideSoundBanks(void);
void lbaudio_ResetTracksAndGroups(void);
void lbaudio_LoadFilesAndCreateManager(void);
void lbaudio_SetSoundMode(s32 mode);
s32 lbaudio_RestartPrimaryBGM(s32 id);
void lbaudio_FadePrimaryBGMVolume(s32 vol, s32 frames);
void fn_lbaudio_DuckBGMVolume(s32 vol, s32 frames);
void lbaudio_PlayMenuSFX(SfxId id);
s32 lbaudio_PlayFanfareSFX(s32 id); /* HSD_AudioSFXStart's handle (Update__12GameModeRaceFv keeps it as the goal fanfare track) */
void lbaudio_PlayPauseSFX(void);
void lbaudio_PauseAllSFX(void);
void lbaudio_ResumeAllSFX(void);
void lbaudio_PauseGroupSFX(void);
void lbaudio_LowerBGMVolume(void);
void lbaudio_RaiseBGMVolume(void);
void lbaudio_PlayCityIsogiBGM(void);

void* lbaudio_HeapAlloc(u32 size);
void lbaudio_HeapFree(void* p);
s32 FGM_IndexLargestSSMSize(s32 size);
s32 lbaudio_ChangeLanguage(s32 lang);

void lbaudio_Load2dMainFGM(void);
void lbaudio_LoadMapCity1FGMSync(void);
void lbaudio_Load2dMainFGMSync(void);
void lbaudio_ResetForEnding(void);
s32 lbaudio_AllocEnemySingleTrack(void);
s32 lbaudio_AllocMultiTrack(void);
s32 lbaudio_AllocDefaultEmitter(void);
s32 lbaudio_AllocEnemyEmitter(s32 a);
s32 lbaudio_PauseBGM(void);
s32 lbaudio_ResumeBGM(void);
void lbaudio_PlaySFXVolumePan(SfxId id, s32 vol, s32 pan);
s32 lbaudio_PlaySFXPanSurround(s32 id, s32 pan, s32 x);
void lbaudio_ResumeGroupSFX(void);

void lbaudio_UpdateEmitter(s32 i);
void lbaudio_FadeOutMusic(s32 t);
void lbaudio_PlaySecondaryBGMFile(s32 id);
void lbaudio_CrossfadeToPrimaryBGM(s32 t);
void lbaudio_StopSecondaryBGM(void);
s32 lbaudio_CountGroupVoices(s32 i);

void lbaudio_UnloadBank(s32 bank);
s32 lbaudio_StopPrimaryBGM(void);
s32 lbaudio_StopTrackAnyOwner(s32 track);
s32 lbaudio_CheckVolumeAndPlay(SfxId sfx, s32 track, s32 kind);
s32 lbaudio_PlaySFXAtStartpos(s32 sfx, s32 instance);

void lbaudio_CreateHeap(void);
void lbaudio_Init(void);
void lbaudio_InitFGM(void);
void lbaudio_LoadTopRideFiles(void);
void fn_lbaudio_DeprecatedStub(void);
void* lbaudio_LoadPlaylist(const char* name);
s32 lbaudio_AllocMachineSingleTrack(void);
s32 lbaudio_AllocItemSingleTrack(void);
s32 lbaudio_AllocMachineMultiTrack(void);
s32 lbaudio_AllocWeaponMultiTrack(void);
void lbaudio_SetPlayerEmitterInstance(s32 id, s32 instance);
s32 lbaudio_AllocWeaponEmitter(s32 a);
s32 lbaudio_AllocItemEmitter(s32 a);
s32 lbaudio_AllocDefaultPanOnlyEmitter(void);
s32 lbaudio_AllocWeaponPanOnlyEmitter(s32 a);
void lbaudio_ResumePrimaryBGM(void);
void lbaudio_FadeVoiceVolume(s32 ch, s32 vol, s32 frames);
s32 lbaudio_GetLargestSSMIndex(void);
void lbaudio_UpdateSingleListener(Vec3* pos, Vec3* target, Vec3* up);
void lbaudio_LowerSpatialVolume(void);
void lbaudio_RaiseSpatialVolume(void);
void lbaudio_PlayLegendaryMachineBGM(void);
s32 lbaudio_IsMainBankSFX(SfxId x);
s32 lbaudio_GetForcedTrack(SfxId key);
void PadAlarm_ResetTimer(void);

s32 lbaudio_StartTrack(SfxId sfx, s32 track, s32 kind);
s32 fn_8005F57C(s32 sfx, s32 track, s32 kind);
s32 fn_8005F59C(s32 sfx, s32 track, s32 kind);
void lbaudio_SetVoiceAnglePan(s32 ch, s32 angle);
s32 lbaudio_SetVoiceVolume(s32 ch, s32 vol);
void lbArqInit(void);

extern s32 lbaudio_heap; /* the OS heap lbaudio creates (-1 before) */

void lbaudio_BuildHpsBasenameTable(char** out);

#ifdef __cplusplus
}
#endif

#endif
