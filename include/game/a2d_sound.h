#ifndef _GAME_A2D_SOUND_H_
#define _GAME_A2D_SOUND_H_

/*
 * SoundHandle (RTTI "SoundHandle" : ObjCollect<SoundHandle>, vtable __vt__11SoundHandle 804BE104; the
 * base's vtable is 804BE0C4): the a2d handle of one playing sound, embedded by value in its owners.
 * 0x3C bytes: the copy ctor copies a word at 0x38, KirbySound's 11 handles sit 0x3C apart and
 * its dtor walks them at that stride, and every owner's next member starts 0x3C after the handle.
 * Sounds go through the a2d sound player (.sbss 805DDC70, set by its ctor __ct__11SoundPlayerFv;
 * SoundPlayer_StopTrack(player, track) stops a track: lbaudio_StopTrackHandleChain).
 *
 *   __ct__11SoundHandleFv   base ctor + own vtable; mode 0, track/id -1, position 0
 *   __ct__11SoundHandleFlUc / ..Mix   the same, then mode 1 on player channel `player` (x24 = 4)
 *   __ct__11SoundHandleFRC11SoundHandle   base ctor; copies the source's fields when the sound player exists
 *   SoundHandle_Play   stop, then start `id` (mode 0: pos, when given, is copied to 0x28); 1 when it plays
 *   SoundHandle_Stop   stop the track if one plays (track/id back to -1); TRUE when it did
 *   SoundHandle_Start  start `id` without stopping first (the Play body minus the stop)
 *   SoundHandle_PlayIfNotPlaying  1 at once when `id` is already the playing sound, else stop + start
 *
 * KirbySound_StopAll stops every SoundHandle of a KirbySound (vtable __vt__10KirbySound, __ct__10KirbySoundFlUl).
 *
 * The handle parameter is void* except on the player/copy ctors.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/kar_vec.h"
#include "game/objcollect.h"

struct SoundHandle;

extern "C" {
s32 SoundHandle_Play(struct SoundHandle* h, s32 id, Vec3* pos);
BOOL SoundHandle_Stop(struct SoundHandle* h);
s32 SoundHandle_Start(struct SoundHandle* h, s32 id, Vec3* pos);
s32 SoundHandle_PlayIfNotPlaying(struct SoundHandle* h, s32 id);
void KirbySound_StopAll(struct KirbySound* ks);
}

/* C++: owners embed the handle by value; its ctors are the out-of-line C functions above. The dtor is
 * __dt__11SoundHandleFv (out of line). */
struct SoundHandle : ObjCollect<SoundHandle> {
    SoundHandle();
    SoundHandle(s32 player, u8 vol);
    SoundHandle(s32 player, s32 mix, u8 vol);
    SoundHandle(const SoundHandle& o);
    virtual ~SoundHandle();
    s32 mode;               /* 0x0C 0: one-shot sound (SoundPlayer_Play), 1: on a player channel */
    s32 track;              /* 0x10 the playing track handle; -1 = none */
    s32 id;                 /* 0x14 the playing sound id; -1 = none */
    s32 player;             /* 0x18 mode 1: player channel (SoundPlayer_PlayOnChannel / SoundPlayer_PlayOnTrack) */
    u8 vol;                 /* 0x1C mode 1: channel volume variant (SoundPlayer_PlayOnChannel's last argument) */
    s32 mix;                /* 0x20 mode 1: apply the channel mix (SoundPlayer_PlayOnChannel: mix != 0) */
    s32 trackIdx;                       /* 0x24: mode 1: 4 = player channel (SoundPlayer_PlayOnChannel), else the SoundPlayer::tracks index it plays on */
    Vec3 pos;               /* 0x28 mode 0: position (Play/Start copy it when given) */
    u8 bgm_ducked;          /* 0x34 the music was ducked for this sound: Update__12GameModeRaceFv drops it (fn_lbaudio_DuckBGMVolume(0x19, 0)) and sets
                               this with bgm_duck_timer = 180 when it plays sound 0x6003A */
    s32 bgm_duck_timer;     /* 0x38 frames left: SoundPlayer::Update counts it down, then ramps the music back up (fn_lbaudio_DuckBGMVolume(0xFF,
                               0x3C)) and clears bgm_ducked; the copy ctor copies both */
};                          /* 0x3C */

/* ~SoundHandle expanded as one member level of an owner's inlined dtor: own vtable, stop the playing track
 * (SoundPlayer_StopTrack on the sound player .sbss 805DDC70), then the ObjCollect level, which unlinks through its
 * +0x1C slot. The TU declares __vt__11SoundHandle, ObjCollect<SoundHandle>::__vt; SoundPlayer_StopTrack is declared
 * below. */
#define A2D_DT_SOUNDHANDLE(m) (m).~SoundHandle();

/*
 * SoundPlayer (__ct__11SoundPlayerFv / __dt__11SoundPlayerFv, game/a2d_game_audio.cpp; the ctor stores itself in soundPlayer): the
 * race's lbaudio state. Four per-player channels of track handles (the dtor gives each back with
 * lbaudio_ReleaseTrack / lbaudio_ReleaseEmitter), the mix modes SoundPlayer_PlayOnChannel tests when it
 * starts a sound on a channel, and the Route's bounding box (the ctor sorts its two corners into min / max).
 * The ctor itself spells the three boxes with a C++ Vec (its float copies), so it keeps its own view.
 */
typedef struct SoundPlayerCh {
    s32 mode;               /* 0x00 ctor 0; set by SoundPlayer_SetChannelMode (which counts the channels in mode 1 / 2); compared with
                               the mode words below (3 there = every channel) */
    s32 track;              /* 0x04 lbaudio_AllocRiderMultiTrack(); SoundPlayer_PlayOnChannel plays on it when its flag is set */
    s32 singleTrack;        /* 0x08 lbaudio_AllocRiderSingleTrack(); SoundPlayer_PlayOnChannel plays on it otherwise */
    s32 emitter;            /* 0x0C lbaudio_AllocDefaultPanOnlyEmitter() (lbaudio_SetEmitterPosition / ReleaseEmitter); fn_8005F57C's third argument, the channel SoundPlayer::Update pans to its
                               Kirby's angle */
    f32 x10;                /* 0x10 ctor 1.0f */
    f32 x14;                /* 0x14 ctor 0.0f */
} SoundPlayerCh;            /* 0x18 */

typedef struct SoundPlayer {
    SoundPlayerCh ch[4];    /* 0x00 */
    s32 tracks[4];                      /* 0x60: lbaudio_AllocRiderSingleTrack() each; released by the dtor; a SoundHandle plays on tracks[trackIdx] */
    s32 mute_mode;          /* 0x70 ctor 0: SoundPlayer_PlayOnChannel / SoundPlayer_PlayOnTrack play nothing on a channel in this mode (3: all) */
    s32 quiet_mode;         /* 0x74 ctor 2: ... play a channel in this mode at 0.4 volume (SoundPlayer_SetChannelVolume) */
    s32 volume_mode;                    /* 0x78: ctor 1: channels of this mode (1: all) take the volume of the table by how many mode 1 channels play, 2: mode 2, 3: both counts (SoundPlayer_SetChannelVolume); the sound menu's third toggle */
    s32 pitch_mode;         /* 0x7C ctor 0: ... bend a channel in this mode by its MemoryOffset_62 pitch offset (SoundPlayer_SetChannelPitch;
                               SoundPlayer_SetPitch is lbaudio_SetVoicePitch, axdriver_SetVoicePitchBend) */
    s32 mode1_count;        /* 0x80 ctor 0; SoundPlayer_SetChannelMode: the number of channels in mode 1 */
    s32 mode2_count;        /* 0x84 ctor 0; SoundPlayer_SetChannelMode: the number of channels in mode 2 */
    s32 track;              /* 0x88 lbaudio_AllocMapMultiTrack(); SoundPlayer_Play passes track / emitter to fn_8005F59C */
    s32 emitter;            /* 0x8C lbaudio_AllocDefaultPanOnlyEmitter() (lbaudio_ReleaseEmitter in the dtor) */
    s32 var_multi_track;   /* 0x90 lbaudio_AllocMapMultiTrack() */
    s32 weapon_emitter;     /* 0x94 lbaudio_AllocWeaponPanOnlyEmitter(0) */
    Vec center;             /* 0x98 the box's centre, z moved back by half its width over tan(30 deg) */
    Vec max;                /* 0xA4 */
    Vec min;                /* 0xB0 */
    f32 radius;             /* 0xBC half the box's XZ diagonal */
    SoundPlayer();
    ~SoundPlayer();
    void Update();          /* per frame: the listener, the riders' emitters, the pan of the placed sounds, the music's ducking */
} SoundPlayer;              /* 0xC0 */
extern "C"
extern SoundPlayer* soundPlayer; /* the sound player: __ct__11SoundPlayerFv stores itself, the dtor clears it */

/* KirbySound (vtable __vt__10KirbySound, RTTI "KirbySound"; the Kirby's member at +0xE0, ctor
 * __ct__10KirbySoundFlUl, dtor __dt__10KirbySoundFv): a Kirby's 11 sound handles, 9 with the channel mix, 2 without. */
typedef struct KirbySound {
    KirbySound(s32 player, u32 course);
    virtual ~KirbySound() {}
    bool enabled;           /* 0x04 ctor: 1; every sound update returns while clear (a2d_kirbysound.cpp); the debug
                             * WidgetKirbyFolder's playSE box shows it (a2d_kirbyfolder.cpp) */
    u32 course;                 /* 0x08 the ctor's third argument (the Kirby ctor's); KirbySound_PlayLanding picks the landing sound by it:
                             * 0 grass, 1 sand, 2 meadow (GROUND_MEADOW*) else rock, 3 / 4 rock, 5 pool on GROUND_SEA* / GROUND_NAGARE* */
    s32 engineId;           /* 0x0C ctor: -1; the engine sound KirbySound_UpdateEngine last played on engine: a new one
                             * restarts volume / fade / pitch from the engine block */
    s32 pitch;              /* 0x10 ctor: the tuning table's engine.pitchBase (KirbySoundTuningTable,
                             * KirbySound_GetTuningTable); engine's pitch (SoundHandle_SetPitch), moved by at most
                             * pitchStep a frame */
    s32 volume;             /* 0x14 ctor: the tuning table's engine.volumeBase; engine's volume before the fade */
    f32 fade;               /* 0x18 ctor 1.0f; engine's volume factor: down by fadeStep to fadeMin while the volume
                             * holds, back up to 1.0f when it changes (KirbySound_UpdateEngine) */
    /* the handles, each constructed and destroyed on its own: the first nine with the channel mix, the last two without; named after
     * the update that plays them, snd1 and snd5 are never played */
    SoundHandle engine;     /* 0x1C KirbySound_UpdateEngine */
    SoundHandle snd1;       /* 0x58 */
    SoundHandle charge;     /* 0x94 KirbySound_UpdateCharge */
    SoundHandle fullCharge; /* 0xD0 KirbySound_PlayFullCharge */
    SoundHandle skid;       /* 0x10C KirbySound_UpdateSkid */
    SoundHandle snd5;       /* 0x148 */
    SoundHandle dash;       /* 0x184 KirbySound_PlayDash */
    SoundHandle wallHit;    /* 0x1C0 KirbySound_PlayWallHit */
    SoundHandle landing;    /* 0x1FC KirbySound_PlayLanding */
    SoundHandle dashPanel;  /* 0x238 KirbySound_PlayDashPanel */
    SoundHandle lightRail;  /* 0x274 KirbySound_PlayLightRailIn / Out */
} KirbySound;               /* 0x2B0 */

/* KirbySoundTuningTable: the KirbySound tuning table (KirbySound_TuningTable, 0x140 bytes), returned by the getter
 * KirbySound_GetTuningTable (game/a2d_kirbysoundtuning.cpp). Consumers: a2d_kirbysound.cpp (__ct__10KirbySoundFlUl,
 * KirbySound_UpdateEngine, KirbySound_UpdateCharge / KirbySound_UpdateSkid / KirbySound_PlayDash /
 * KirbySound_PlayWallHit) and a2d_effectrun.cpp (EffectRun_PlaySound's pan), a2d_kirbymgr.cpp (volumeFor) and a2d_gamemenu.cpp (the
 * debug sound menu). The member names are the debug sound menu's labels (a2d_gamemenu.cpp's ctor, strings at String__ObjCollect_Template_Window__28 +
 * 0x26DC..0x27E0): seven __ct__Q38GameMenu5Sound11PitchVolumeFPcPf items on KirbySound_GetTuningTable() + 0x28 * i, then nine
 * __ct__11WidgetScaleFPclPfff items on the f32s from + 0x118. Prm is one such pitch/volume block, read by
 * KirbySound_UpdateEngine: volume = volumeRate * speed + volumeBase, step limit 255 * volumeStep, times
 * KirbySound::fade; pitch = pitchRate * speed + pitchBase, capped at pitchMax, step limit pitchStep. Member names from
 * the labels of __ct__Q38GameMenu5Sound11PitchVolumeFPcPf's ten WidgetScale rows (String__ObjCollect_Template_Window__28 + 0x27F0..0x288C), in member
 * order. */
typedef struct Prm {
    f32 pitchBase;          /* 0x00 ピッチ基準値 (pitch base) */
    f32 pitchRate;          /* 0x04 ピッチ増加量[h/km] (pitch per km/h) */
    f32 pitchMax;           /* 0x08 ピッチ最大量 (pitch cap) */
    f32 pitchStep;          /* 0x0C ピッチ変化最大量 (largest pitch change per frame) */
    f32 volumeBase;         /* 0x10 音量基準値 (volume base) */
    f32 volumeRate;         /* 0x14 音量増加量[h/km] (volume per km/h) */
    f32 minSpeed;           /* 0x18 音再生最低速度[km/h] (slowest speed the sound plays at: KirbySound_UpdateSkid) */
    f32 fadeStep;           /* 0x1C 音量増減値 (KirbySound::fade step) */
    f32 fadeMin;            /* 0x20 音量増減の下限 (KirbySound::fade floor) */
    f32 volumeStep;         /* 0x24 音量変化最大量 (largest volume change per frame, times 255) */
} Prm;                      /* 0x28 */
/* A 4-byte f32 value passed and stored as a struct (the caller passes the address of a copy, lwz / stw: trivially copyable):
 * the stick speed, the turn angle and the scaled results of the
 * KirbyNormal state slots, the speed / charge arguments of the KirbySound updates, the effectors' knockSpeed. Structural
 * name; the real one is unknown. */
typedef struct F32Value {
    f32 v;
} F32Value;
struct F32ValueOut : F32Value { /* returned through the hidden result pointer */
    F32ValueOut() {}
    F32ValueOut(f32 x) { v = x; }
    F32ValueOut(const F32Value& o) { v = o.v; }
};
struct F32ValueCopy : F32Value { /* the same with a copy constructor of its own */
    F32ValueCopy() {}
    F32ValueCopy(const F32ValueCopy& o) { v = o.v; }
};
struct F32ValueResult : F32ValueCopy { /* what FL_Abs (game/a2d_unit.h) returns; passed on as an F32ValueCopy */
    F32ValueResult() {}
};
typedef struct KirbySoundTuningTable {
    Prm engine;             /* 0x00 "engine sound": KirbySound_UpdateEngine's default block; __ct__10KirbySoundFlUl reads pitchBase / volumeBase */
    Prm grindEngine;        /* 0x28 "grind rail engine sound": KirbySound_UpdateEngine, sound 0x60002 */
    Prm running;            /* 0x50 "running sound": EffectRun_PlaySound sets the volume by volumeRate / volumeBase */
    Prm skidNormal;         /* 0x78 "skid sound, normal": KirbySound_UpdateSkid, sound 0x60004 */
    Prm skidPush;           /* 0xA0 "skid sound, pushing": KirbySound_UpdateSkid, sound 0x60003 */
    Prm rough;              /* 0xC8 "rough (ground) sound" */
    Prm rock;               /* 0xF0 "rock sound" */
    f32 wallHitVolume;      /* 0x118 "wall hit volume increase": KirbySound_PlayWallHit, sound 0x60010 */
    f32 kirbyHitVolume;     /* 0x11C "Kirby hit volume increase": a2d_kirbymgr.cpp volumeFor */
    f32 chargeVolume;       /* 0x120 "charge volume": KirbySound_UpdateCharge, sound 0x60006 / 0x60007 */
    f32 spinVolume[3];      /* 0x124 "spin S / M / L volume" */
    f32 dashVolume[3];      /* 0x130 "dash S / M / L volume": KirbySound_PlayDash, sounds 0x6001B / 0x6001C / 0x6001D */
    u8 pad13C[0x140 - 0x13C];
} KirbySoundTuningTable;

extern "C" {
/* functions defined in the a2d files of this header's classes */
char* SoundPlayer_GetSfxName(void* self, s32 id);
char* SoundPlayer_GetBgmName(void* p, s32 i);
/* lbaudio_SetVoicePitch(handle, pitch) / lbaudio_SetVoiceVolume(handle, volume) through the player */
bool SoundPlayer_SetPitch(SoundPlayer* self, s32 handle, s32 pitch);
bool SoundPlayer_SetVolume(SoundPlayer* self, s32 handle, s32 volume);
void SoundPlayer_StopTrack(void* p, s32 x);
s32 GameEffect_OnGenKill(void* a);
/* plays sfx on `channel` of the player (-1 while the channel is muted); setLevels applies the channel's volume and
 * pitch, `both` picks the channel's track (else its singleTrack) (game/a2d_game_audio.cpp) */
s32 SoundPlayer_PlayOnChannel(SoundPlayer* self, s32 sfx, s32 channel, u8 setLevels, u8 both);
KirbySoundTuningTable* KirbySound_GetTuningTable(void);  /* the KirbySound tuning table (above) */
void KirbySound_PlayFullCharge(KirbySound* p);
void KirbySound_PlayDashPanel(KirbySound* p);
void KirbySound_PlayLightRailIn(KirbySound* p);
void KirbySound_PlayLightRailOut(KirbySound* p);
s32 SoundPlayer_Play(SoundPlayer* p, s32 sfx);
void SoundPlayer_StopAll(SoundPlayer* self);
void fn_SoundPlayer_StopAll(void* self); /* every sound effect; the player is not read */
void SoundPlayer_PlayBgm(SoundPlayer* self, s32 id);
void SoundPlayer_SetChannelMode(SoundPlayer* s, s32 i, s32 mode);
void SoundPlayer_SetChannelVolume(SoundPlayer* self, s32 handle, s32 channel, s32 volume);
void SoundPlayer_SetChannelPitch(SoundPlayer* s, s32 a, s32 i, s32 b);
s32 SoundPlayer_PlayOnTrack(SoundPlayer* s, s32 sfx, s32 i, s32 j);

struct HSD_Particle;
s32 GameEffect_PtclFollowHandle(struct HSD_Particle* pp);
void KirbySound_UpdateEngine(KirbySound* self, F32Value speed, s32 id);
void KirbySound_UpdateCharge(KirbySound* s, u8 flag, F32Value charge);
void KirbySound_UpdateSkid(KirbySound* self, F32Value speed, bool pushing);
void KirbySound_PlayDash(KirbySound* s, F32Value charge);
void KirbySound_PlayWallHit(KirbySound* self, F32Value speed);
bool SoundHandle_SetPitch(SoundHandle* s, s32 a);
bool SoundHandle_SetVolume(SoundHandle* s, s32 a);

void KirbySound_PlayLanding(struct KirbySound* obj, char* name);

}


inline SoundHandle::~SoundHandle()
{
    if (track != -1) {
        SoundPlayer_StopTrack(soundPlayer, track);
    }
}

#endif
