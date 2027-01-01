#include "types.h"
#include "game/lbaudio.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/machine.h"

void Rider_InitAudio(RdWork* p) {
    s32 i;
    p->track = lbaudio_AllocRiderMultiTrack();
    p->state_track = lbaudio_AllocRiderMultiTrack();
    p->state_single_track = lbaudio_AllocRiderSingleTrack();
    p->var_single_track = lbaudio_AllocRiderSingleTrack();
    for (i = 0; i < 3; i++) {
        p->temp_effect_sfx[i] = lbaudio_AllocRiderSingleTrack();
    }
    p->candy_sfx = lbaudio_AllocRiderSingleTrack();
    p->emitter = lbaudio_AllocPlayerEmitter(p->player);
    lbaudio_SetEmitterPosition(p->emitter, &p->pos, vcGetSoundRadius());
}

void Rider_FreeAudio(RdWork* p) {
    lbaudio_StopTrack(p->track, 1);
    lbaudio_ReleaseTrack(p->track);
    lbaudio_StopTrack(p->state_track, 1);
    lbaudio_ReleaseTrack(p->state_track);
    lbaudio_StopTrack(p->state_single_track, 1);
    lbaudio_ReleaseTrack(p->state_single_track);
    lbaudio_StopTrack(p->var_single_track, 1);
    lbaudio_ReleaseTrack(p->var_single_track);
    lbaudio_ReleaseEmitter(p->emitter);
}

void Rider_PlaySFXOnTrack(RdWork* p, s32 track, SfxId sfx, f32 vol) {
    lbaudio_StartTrackWithVolume(sfx, track, p->emitter, 255.0f * vol);
}

s32 Rider_PlaySFX(RdWork* p, SfxId a, f32 f) {
    lbaudio_StartTrackWithVolume(a, p->track, p->emitter, 255.0f * f);
}

void Rider_StartTrackSFX(RdWork* p, SfxId sfx, s32 emitter, f32 vol) {
    lbaudio_StartTrackWithVolume(sfx, p->track, emitter, 255.0f * vol);
}

void Rider_StartStateSFX(RdWork* p, s32 a, f32 f) {
    lbaudio_StartTrackWithVolume(a, p->state_track, p->emitter, 255.0f * f);
}

void Rider_StartStateSingleSFX(RdWork* p, s32 a, f32 f) {
    lbaudio_StartTrackWithVolume(a, p->state_single_track, p->emitter, 255.0f * f);
}

void Rider_StopAudioTrack(RdWork* p) {
    lbaudio_StopTrack(p->state_track, 1);
    lbaudio_StopTrack(p->state_single_track, 1);
}

void Rider_StopTrack(RdWork* p, s32 track) {
    lbaudio_StopTrack(track, 1);
}

void Rider_UpdateAudioEmitter(RdWork* p) {
    lbaudio_SetEmitterPosition(p->emitter, &p->pos, vcGetSoundRadius());
}

void Rider_UpdateEmitterPosition(RdWork* p, s32 id, f32 f) {
    lbaudio_SetEmitterPosition(id, &p->pos, f);
}
