/* SoundHandle: the ctors, copy ctor, start / play / stop and pitch / volume, and AudienceHandle_Play. The C-named functions
 * are extern "C". */
#include "types.h"
#include "sysdolphin/baselib/debug.h"
#include "game/lbaudio.h"
#include "game/a2d_sound.h"
#include "game/a2d_audience.h"

#define AudienceLevelMax 3

SoundHandle::SoundHandle()
{
    mode = 0;
    track = -1;
    id = -1;
    pos.x = pos.y = pos.z = 0.0f;
    mix = 0;
    bgm_ducked = 0;
}

SoundHandle::SoundHandle(s32 player, u8 vol)
{
    mode = 0;
    track = -1;
    id = -1;
    pos.x = pos.y = pos.z = 0.0f;
    mix = 0;
    bgm_ducked = 0;
    mode = 1;
    this->player = player;
    this->vol = vol;
    trackIdx = 4;
}

SoundHandle::SoundHandle(s32 player, s32 mix, u8 vol)
{
    mode = 0;
    track = -1;
    id = -1;
    pos.x = pos.y = pos.z = 0.0f;
    this->mix = 0;
    bgm_ducked = 0;
    mode = 1;
    this->player = player;
    this->mix = mix;
    this->vol = vol;
    trackIdx = 4;
}

SoundHandle::SoundHandle(const SoundHandle& o)
{
    if (soundPlayer != NULL) {
        mode = o.mode;
        track = o.track;
        id = o.id;
        player = o.player;
        vol = o.vol;
        trackIdx = o.trackIdx;
        pos.x = o.pos.x;
        pos.y = o.pos.y;
        pos.z = o.pos.z;
        bgm_ducked = o.bgm_ducked;
        bgm_duck_timer = o.bgm_duck_timer;
    }
}

extern "C" s32 SoundHandle_Start(SoundHandle* h, s32 arg1, Vec3* arg2)
{
    s32 result = 0;

    switch (h->mode) {
    case 0:
        h->track = SoundPlayer_Play(soundPlayer, arg1);
        if (h->track != -1) {
            if (arg2 != NULL) {
                h->pos.x = arg2->x;
                h->pos.y = arg2->y;
                h->pos.z = arg2->z;
            }
            h->id = arg1;
            result = 1;
        }
        break;
    case 1:
        if (h->trackIdx == 4) {
            h->track = SoundPlayer_PlayOnChannel(soundPlayer, arg1, h->player, h->mix != 0, h->vol);
        } else {
            h->track = SoundPlayer_PlayOnTrack(soundPlayer, arg1, h->player, h->trackIdx);
        }
        if (h->track != -1) {
            h->id = arg1;
            result = 1;
        }
        break;
    }
    return result;
}

extern "C" s32 SoundHandle_Play(SoundHandle* h, s32 id, Vec3* pos)
{
    s32 result;

    SoundHandle_Stop(h);
    result = 0;
    switch (h->mode) {
    case 0:
        h->track = SoundPlayer_Play(soundPlayer, id);
        if (h->track != -1) {
            if (pos != NULL) {
                h->pos.x = pos->x;
                h->pos.y = pos->y;
                h->pos.z = pos->z;
            }
            h->id = id;
            result = 1;
        }
        break;
    case 1:
        if (h->trackIdx == 4) {
            h->track = SoundPlayer_PlayOnChannel(soundPlayer, id, h->player, h->mix != 0, h->vol);
        } else {
            h->track = SoundPlayer_PlayOnTrack(soundPlayer, id, h->player, h->trackIdx);
        }
        if (h->track != -1) {
            h->id = id;
            result = 1;
        }
        break;
    }
    return result;
}

extern "C" s32 SoundHandle_PlayIfNotPlaying(SoundHandle* h, s32 id) {
    s32 result;
    s32 playing = lbaudio_IsTrackHandlePlaying(h->track);

    if ((((u32)-playing | (u32)playing) >> 31) && id == h->id) {
        return 1;
    }
    SoundHandle_Stop(h);
    result = 0;
    switch (h->mode) {
    case 0:
        h->track = SoundPlayer_Play(soundPlayer, id);
        if (h->track != -1) {
            h->id = id;
            result = 1;
        }
        break;
    case 1:
        if (h->trackIdx == 4) {
            h->track = SoundPlayer_PlayOnChannel(soundPlayer, id,
                                      h->player, h->mix != 0,
                                      h->vol);
        } else {
            h->track = SoundPlayer_PlayOnTrack(soundPlayer, id,
                                      h->player, h->trackIdx);
        }
        if (h->track != -1) {
            h->id = id;
            result = 1;
        }
        break;
    }
    return result;
}

extern "C" BOOL SoundHandle_Stop(SoundHandle* h)
{
    if (h->track != -1) {
        SoundPlayer_StopTrack(soundPlayer, h->track);
        h->track = -1;
        h->id = -1;
        return TRUE;
    }
    return FALSE;
}

extern "C" bool SoundHandle_SetPitch(SoundHandle* s, s32 a)
{
    bool r = SoundPlayer_SetPitch(soundPlayer, s->track, a);
    if (r && s->mode == 1 && s->mix != 0) {
        SoundPlayer_SetChannelPitch(soundPlayer, s->track, s->player, a);
    }
    return r;
}

extern "C" bool SoundHandle_SetVolume(SoundHandle* s, s32 a)
{
    bool r = SoundPlayer_SetVolume(soundPlayer, s->track, a);
    if (r && s->mode == 1 && s->mix != 0) {
        SoundPlayer_SetChannelVolume(soundPlayer, s->track, s->player, a);
    }
    return r;
}
const s32 MemoryOffset_63[][AudienceLevelMax] = {
    { 0x60037, 0x60038, 0x60039 },
    { 0x60033, 0x60034, 0x60034 },
    { 0x60035, 0x60036, 0x60036 },
};

s32 AudienceHandle_Play(AudienceHandle* handle, u32 kind, u32 level)
{
    s32 id;
    if (level >= AudienceLevelMax) {
        __assert("a2d_soundhandle.cpp", 0xbe, "level < AudienceLevelMax");
    }
    id = MemoryOffset_63[kind][level];
    if (handle->track != -1 && id == handle->id) {
        bool r = lbaudio_IsTrackHandlePlaying(handle->track) != 0;
        if (r) {
            return 0;
        }
    }
    handle->track = lbaudio_PlaySFXPanSurround(id, 0x7f, 0);
    if (handle->track != -1) {
        handle->id = id;
        return 1;
    }
    return 0;
}
