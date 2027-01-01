#include "types.h"
#include "game/wnlib.h"
#include "game/lbaudio.h"
#include "game/wnwork.h"

void wnInitAudio(WnWork* p) {
    p->track = lbaudio_AllocWeaponMultiTrack();
    p->emitter = lbaudio_AllocWeaponEmitter(p->kind);
}

void wnFreeAudio(WnWork* p) {
    lbaudio_StopTrack(p->track, 3);
    lbaudio_ReleaseTrack(p->track);
    lbaudio_ReleaseEmitter(p->emitter);
}

void wnStopSFX(WnWork* p) {
    lbaudio_StopTrack(p->track, 3);
}

void wnPlaySFX(WnWork* p, SfxId a, s32 b) {
    fn_8005F59C(a, p->track, p->emitter);
}

void wnPlaySFXAtEmitter(WnWork* p, s32 a, s32 b) {
    fn_8005F59C(a, 0, p->emitter);
}

void wnUpdateAudioEmitter(WnWork* p) {
    lbaudio_SetEmitterPosition(p->emitter, &p->pos, 0.0f);
}
