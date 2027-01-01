#include "types.h"
#include "game/itwork.h"
#include "game/itdata.h"
#include "game/lbaudio.h"

void Item_InitAudio(ItWork* p) {
    p->audio_track = 0;
    p->audio_emitter = -1;
}

void Item_ReleaseAudio(ItWork* p) {
    if (p->audio_emitter != -1) {
        lbaudio_ReleaseTrack(p->audio_track);
        lbaudio_ReleaseEmitter(p->audio_emitter);
        p->audio_emitter = -1;
    }
}

static inline BOOL isActive(ItWork* p) {
    return ~p->audio_emitter != 0;
}

void Item_UpdateProxAudio(ItWork* p) {
    BOOL active = isActive(p);
    if (active) {
        if (lbaudio_CountGroupVoices(p->audio_emitter) == 0) {
            Item_ReleaseAudio(p);
        } else {
            lbaudio_SetEmitterPosition(p->audio_emitter, &p->pos, 0.0f);
        }
    }
}

static inline void play(ItWork* p, s32 id) {
    if (p->audio_emitter == -1) {
        p->audio_track = lbaudio_AllocItemSingleTrack();
        p->audio_emitter = lbaudio_AllocItemEmitter(p->exist_index);
        lbaudio_SetEmitterPosition(p->audio_emitter, &p->pos, 0.0f);
        lbaudio_UpdateEmitter(p->audio_emitter);
    }
    lbaudio_CheckVolumeAndPlay(id, p->audio_track, p->audio_emitter);
}

void CityItem_PlayBounceSound(ItWork* p) {
    if (p->kind_group == 0) {
        if (itIsEventActive(4) != 0) {
            play(p, SFX_event_item_bound1);
        } else {
            play(p, SFX_city_box_tyak);
        }
    } else {
        if (itIsEventActive(4) != 0) {
            play(p, SFX_event_item_bound2);
        } else {
            play(p, SFX_city_item_tyak);
        }
    }
}

void Box_PlayHitSFX(ItWork* p) {
    play(p, SFX_city_box_hit);
}

void Box_PlayBreakSFX(ItWork* p) {
    play(p, SFX_city_box_crash);
}
