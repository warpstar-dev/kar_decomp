#include "types.h"
#include "msl/MWRTTI.h"
#include "msl/float.h"
#include "dolphin/mtx.h"
#include "msl/math.h"
#include "game/kar_vec.h"
#include "sysdolphin/baselib/debug.h"
#include "dolphin/mtxtypes.h"
/* the file's 0.0f, also read through its pool word (volatile in SoundPlayer::Update) */
/* the records of the Route cast, written out: Singleton<Route>'s stands in front of the name "Route", the other way round
 * than the compiler makes them for the cast */
extern "C" {
extern void* Singleton_Route_RTTI_805DBB40[];
char String__Singleton_Template_Route__22[17] = "Singleton<Route>";
void* Route_RttiBases_804F245C[3] = { Singleton_Route_RTTI_805DBB40, 0, 0 };
void* Singleton_Route_RTTI_805DBB40[2] = { &String__Singleton_Template_Route__22, 0 };
void* __RTTI__5Route_805DBB50[2] = { "Route", &Route_RttiBases_804F245C };
}
#include "game/a2d_sound.h"
#include "game/lbaudio.h"

#include "game/a2d_base.h"

/* the basenames of the .hps streams by music id (lbaudio_BuildHpsBasenameTable fills it) */
extern "C" char* SoundPlayer_bgmNames[68];
char* SoundPlayer_bgmNames[68];

/* the assignment as the ctor makes it: from a copy (all three words read, then stored) */
static inline void AssignVec(Vec3& d, Vec o) { d.x = o.x; d.y = o.y; d.z = o.z; }

SoundPlayer::SoundPlayer()
{
    char* p;
    s32 i;

    soundPlayer = this;
    lbaudio_BuildHpsBasenameTable(SoundPlayer_bgmNames);
    for (i = 0; i < 4; i++) {
        ch[i].mode = 0;
        ch[i].track = lbaudio_AllocRiderMultiTrack();
        ch[i].singleTrack = lbaudio_AllocRiderSingleTrack();
        ch[i].emitter = lbaudio_AllocDefaultPanOnlyEmitter();
        ch[i].x10 = 1.0f;
        ch[i].x14 = 0.0f;
    }
    {
        s32 j;
        for (j = 0; j < 4; j++) {
            tracks[j] = lbaudio_AllocRiderSingleTrack();
        }
    }
    track = lbaudio_AllocMapMultiTrack();
    emitter = lbaudio_AllocDefaultPanOnlyEmitter();
    var_multi_track = lbaudio_AllocMapMultiTrack();
    weapon_emitter = lbaudio_AllocWeaponPanOnlyEmitter(0);
    mute_mode = 0;
    quiet_mode = 2;
    volume_mode = 1;
    pitch_mode = 0;
    mode1_count = 0;
    mode2_count = 0;
    {
        Box box = ((Route*)__dynamic_cast(Singleton<Route>::instance, 0, &__RTTI__5Route_805DBB50, &Singleton_Route_RTTI_805DBB40, 0))->bounds;
        Vec center = box.min;

        PSVECAdd((Vec3*)&center, (Vec3*)&box.max, (Vec3*)&center);
        AssignVec(this->center, center);
        PSVECScale(&this->center, &this->center, 0.5f);
        if (box.min.x > box.max.x) {
            max.x = box.min.x;
            min.x = box.max.x;
        } else {
            min.x = box.min.x;
            max.x = box.max.x;
        }
        if (box.min.y > box.max.y) {
            max.y = box.min.y;
            min.y = box.max.y;
        } else {
            min.y = box.min.y;
            max.y = box.max.y;
        }
        if (box.min.z > box.max.z) {
            max.z = box.min.z;
            min.z = box.max.z;
        } else {
            min.z = box.min.z;
            max.z = box.max.z;
        }
        Vec diff = box.max;
        PSVECSubtract((Vec3*)&diff, (Vec3*)&box.min, (Vec3*)&diff);
        {
            Vec d = diff;
            volatile f32 y;
            f32 dz = d.z;
            f32 dx = d.x;
            f32 m = dx * dx + dz * dz;
            if (m > 0.0f) {
                f64 guess = __frsqrte((f64)m);
                guess = 0.5 * guess * (3.0 - m * (guess * guess));
                guess = 0.5 * guess * (3.0 - m * (guess * guess));
                guess = 0.5 * guess * (3.0 - m * (guess * guess));
                y = (f32)(m * guess);
                m = y;
            }
            radius = 0.5f * m;
        }
        f32 diffx = max.x - min.x;
        if (diffx < 0.0f) {
            diffx = -diffx;
        }
        { f32 t = tan(0.5235987901687622); this->center.z += (0.5f * diffx) / t; }
    }
}

SoundPlayer::~SoundPlayer()
{
    s32 i;

    soundPlayer = 0;
    for (i = 0; i < 4; i++) {
        lbaudio_ReleaseTrack(ch[i].track);
        lbaudio_ReleaseTrack(ch[i].singleTrack);
        lbaudio_ReleaseEmitter(ch[i].emitter);
    }
    for (i = 0; i < 4; i++) {
        lbaudio_ReleaseTrack(tracks[i]);
    }
    lbaudio_ReleaseTrack(track);
    lbaudio_ReleaseEmitter(emitter);
}

#include "sysdolphin/baselib/wobj.h"
#include "game/a2d_kirby.h"
#include "game/objcollect.h"
#include "game/a2d_kirbyfull.h"

#include "game/a2d_kirbymgr.h"
inline KirbyMgr* GetKirbyMgr() { return dynamic_cast<KirbyMgr*>(Singleton<KirbyMgr>::instance); }

/* the names of the sounds, by id (SFX_a2d_..) */
extern "C" char* SoundPlayer_sfxNames[63] = {
    "SFX_a2d_runnoize",
    "SFX_a2d_runstar",
    "SFX_a2d_rail_runnoize",
    "SFX_a2d_driftnoize",
    "SFX_a2d_driftnoize2",
    "SFX_a2d_charge",
    "SFX_a2d_charge1",
    "SFX_a2d_charge2",
    "SFX_a2d_spin_atk",
    "SFX_a2d_spin_s",
    "SFX_a2d_spin_m",
    "SFX_a2d_spin_l",
    "SFX_a2d_futtobi_s",
    "SFX_a2d_futtobi_m",
    "SFX_a2d_futtobi_l",
    "SFX_a2d_kabe_kosuri",
    "SFX_a2d_kabe_hit",
    "SFX_a2d_kabe_hit2",
    "SFX_a2d_charge_max",
    "SFX_a2d_eff_mizu",
    "SFX_a2d_eff_suna",
    "SFX_a2d_eff_kusa",
    "SFX_a2d_eff_etc",
    "SFX_a2d_item_get",
    "SFX_a2d_item_get_bad",
    "SFX_a2d_time_count1",
    "SFX_a2d_time_count2",
    "SFX_a2d_dash_s",
    "SFX_a2d_dash_m",
    "SFX_a2d_dash_l",
    "SFX_a2d_phit1",
    "SFX_a2d_phit2",
    "SFX_a2d_hit_normal",
    "SFX_a2d_hit_bomb",
    "SFX_a2d_hit_fire",
    "SFX_a2d_hit_drill",
    "SFX_a2d_hit_ice",
    "SFX_a2d_hit_fumi",
    "SFX_a2d_hit_elec",
    "SFX_a2d_hit_mike",
    "SFX_a2d_elec_eff1",
    "SFX_a2d_elec_eff2",
    "SFX_a2d_ob_stone",
    "SFX_a2d_ob_grass",
    "SFX_a2d_touchdown",
    "SFX_a2d_scut",
    "SFX_a2d_tyak_sand",
    "SFX_a2d_tyak_grass",
    "SFX_a2d_tyak_rock",
    "SFX_a2d_tyak_iron",
    "SFX_a2d_tyak_pool",
    "SFX_a2d_cheer_appl_s",
    "SFX_a2d_cheer_appl_l",
    "SFX_a2d_cheer_doyo_s",
    "SFX_a2d_cheer_doyo_l",
    "SFX_a2d_cheer_kansei_s",
    "SFX_a2d_cheer_kansei_m",
    "SFX_a2d_cheer_kansei_l",
    "SFX_a2d_fanf_goal_1st",
    "SFX_a2d_fanf_goal_other",
    "SFX_a2d_fanf_goal_cpu",
    "SFX_a2d_ending_hit",
    "SFX_a2d_ending_crash",
};

static inline bool isPlaying(s32 h) { return lbaudio_IsTrackHandlePlaying(h); }
static inline f32 ABS(f32 v) { if (v < 0.0f) { return -v; } return v; }
#define KMGR() GetKirbyMgr()

void SoundPlayer::Update()
{
    Vec3* posPtr;
    HSD_CObj* cam;
    SoundPlayerCh* p;
    f32 selA, selB, selC;
    f32 ratioA, ratioB, ratioC;
    f32 t_ratio;
    s32 i;
    SoundHandle* item;

    cam = (dynamic_cast<GameCamera*>(Singleton<GameCamera>::instance))->cobj;
    Vec3 delta;
    Vec3 outVec = { 0.0f, 1.0f, 0.0f };
    PSVECSubtract(&cam->interest->pos, &cam->eyepos->pos, &delta);

    selA = (delta.x > 0.0f) ? max.x : min.x;
    selB = (delta.y > 0.0f) ? max.y : min.y;
    selC = (delta.z > 0.0f) ? max.z : min.z;

    if (ABS(delta.x) > 0.0001f) {
        ratioA = (selA - cam->eyepos->pos.x) / delta.x;
    } else {
        ratioA = FLT_MAX;
    }

    if (ABS(delta.y) > 0.0001f) {
        ratioB = (selB - cam->eyepos->pos.y) / delta.y;
    } else {
        ratioB = FLT_MAX;
    }

    if (ABS(delta.z) > 0.0001f) {
        ratioC = (selC - cam->eyepos->pos.z) / delta.z;
    } else {
        ratioC = FLT_MAX;
    }

    if (ratioB < ratioC) {
        if (ratioB < ratioA) {
            t_ratio = ratioB;
        } else {
            t_ratio = ratioA;
        }
    } else if (ratioC < ratioA) {
        t_ratio = ratioC;
    } else {
        t_ratio = ratioA;
    }
    if (t_ratio == FLT_MAX) {
        __assert("a2d_game_audio.cpp", 0xC1, "t_ratio != FLT_MAX");
    }

    PSVECScale(&delta, &delta, t_ratio);
    PSVECAdd(&delta, &cam->eyepos->pos, &delta);
    lbaudio_UpdateSingleListener(&cam->eyepos->pos, &delta, &outVec);

    p = ch;
    for (i = 0; i < 4; i++) {
        if (KMGR()->players[i].ptr != NULL) {
            /* GetPos hands out the Kirby's position as const; lbaudio keeps a copy (lbaudio_SetEmitterPosition only reads it,
               but a const parameter reschedules that body) */
            lbaudio_SetEmitterPosition(p->emitter, (Vec3*)&KMGR()->players[i].ptr->GetPos(), 0.0f);
        }
        p++;
    }

    item = dynamic_cast<SoundHandle*>(ObjCollect<SoundHandle>::head);
    while (item != NULL) {
        posPtr = &item->pos;
        if (posPtr != NULL && isPlaying(item->track) != false) {
            Vec3 rel;
            PSVECSubtract(posPtr, &center, &rel);
            rel.y = 0.0f;
            if (PSVECMag(&rel) > 0.0f) {
                f32 angle;
                PSVECNormalize(&rel, &rel);
                angle = (f32)atan2(-rel.x, rel.z);
                lbaudio_SetVoiceAnglePan(item->track, (s32)(57.29578f * angle) + 0xB3);
            }
        }
        if (item->bgm_ducked != 0) {
            if (item->bgm_duck_timer > 0) {
                item->bgm_duck_timer -= 1;
            } else {
                fn_lbaudio_DuckBGMVolume(0xFF, 0x3C);
                item->bgm_ducked = 0;
            }
        }
        item = item->nextT();
    }
}

void SoundPlayer_PlayBgm(SoundPlayer* self, s32 id)
{
    if (lbaudio_IsPrimaryBGMPlaying() != 0) {
        lbaudio_StopPrimaryBGM();
    }
    lbaudio_PlayPrimaryBGM(id);
}

/* stops the music and every sound effect (GameModeMgr's dtor and restart) */
void SoundPlayer_StopAll(SoundPlayer* self) {
    lbaudio_StopPrimaryBGM();
    lbaudio_StopAllFGM();
    fn_lbaudio_DeprecatedStub();
}

s32 SoundPlayer_Play(SoundPlayer* p, s32 sfx)
{
    return fn_8005F59C(sfx, p->track, p->emitter);
}

/* the volume steps by how many channels share the mode */
void SoundPlayer_SetChannelVolume(SoundPlayer* self, s32 handle, s32 channel, s32 volume) {
    f32 vol = (f32)volume;
    f32 tiers[5] = { 0.0f, 1.0f, 0.9f, 0.8f, 0.7f };
    s32 m = self->quiet_mode;

    if (m == self->ch[channel].mode || m == 3) {
        vol *= 0.4f;
    }
    if (self->volume_mode == 1 || self->volume_mode == self->ch[channel].mode) {
        vol *= tiers[self->mode1_count];
    } else if (self->volume_mode == 2 || self->volume_mode == self->ch[channel].mode) {
        vol *= tiers[self->mode2_count];
    } else if (self->volume_mode == 3) {
        vol *= tiers[self->mode1_count + self->mode2_count];
    }
    SoundPlayer_SetVolume(self, handle, (s32)vol);
}

void SoundPlayer_SetChannelPitch(SoundPlayer* s, s32 a, s32 i, s32 b)
{
    if (s->pitch_mode == s->ch[i].mode || s->pitch_mode == 3) {
        s32 offsets[4] = { 0, 50, -50, 100 };
        SoundPlayer_SetPitch(s, a, b + offsets[i]);
    }
}

static inline s32 play(SoundPlayer* p, s32 id, s32 channel, u8 setLevels, s32 track) {
    if (p->mute_mode == p->ch[channel].mode || p->mute_mode == 3) {
        return -1;
    }
    s32 handle = fn_8005F57C(id, track, p->ch[channel].emitter);
    if (handle != -1 && setLevels) {
        SoundPlayer_SetChannelVolume(p, handle, channel, 255);
        SoundPlayer_SetChannelPitch(p, handle, channel, 0);
    }
    return handle;
}

extern "C" s32 SoundPlayer_PlayOnChannel(SoundPlayer* self, s32 sfx, s32 channel, u8 setLevels, u8 both) {
    return play(self, sfx, channel, setLevels, both ? self->ch[channel].track : self->ch[channel].singleTrack);
}

/* plays sfx (fn_8005F57C) with tracks[j] on channel i's emitter; -1 when the mute_mode word matches channel i's mode or is 3 (all) */
s32 SoundPlayer_PlayOnTrack(SoundPlayer* s, s32 sfx, s32 i, s32 j)
{
    s32 m = s->mute_mode;
    s32 v = s->tracks[j];
    if (m == s->ch[i].mode || m == 3) {
        return -1;
    }
    return fn_8005F57C(sfx, v, s->ch[i].emitter);
}

/* sets channel i's mode, then counts the channels in mode 1 / mode 2 */
void SoundPlayer_SetChannelMode(SoundPlayer* s, s32 i, s32 mode)
{
    s32 a = 0;
    s32 b = 0;
    s32 j;
    s->ch[i].mode = mode;
    for (j = 0; j < 4; j++) {
        if (s->ch[j].mode == 1) {
            a++;
        } else if (s->ch[j].mode == 2) {
            b++;
        }
    }
    s->mode1_count = a;
    s->mode2_count = b;
}

void fn_SoundPlayer_StopAll(void* self) {
    lbaudio_StopAllFGM();
}

void SoundPlayer_StopTrack(void* p, s32 x) {
    lbaudio_StopTrackHandleChain(x);
}

bool SoundPlayer_SetPitch(struct SoundPlayer* self, s32 handle, s32 pitch)
{
    return lbaudio_SetVoicePitch(handle, pitch) != 0;
}

bool SoundPlayer_SetVolume(struct SoundPlayer* self, s32 handle, s32 volume)
{
    return lbaudio_SetVoiceVolume(handle, volume) != 0;
}

/* the name of a sound (ids from 0x10000) */
char* SoundPlayer_GetSfxName(void* self, s32 id)
{
    s32 i = id - 0x10000;
    if (i >= 0 && (u32)i < 0x3f) {
        return SoundPlayer_sfxNames[i];
    }
    return 0;
}

char* SoundPlayer_GetBgmName(void* p, s32 i) {
    if (i < 0x44) {
        return SoundPlayer_bgmNames[i];
    }
    return 0;
}
