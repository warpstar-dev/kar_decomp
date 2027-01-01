#include "types.h"
#include "game/vcwork.h"
#include "game/lbaudio.h"
#include "game/machine.h"

void vcStarUpdateAirNoise(VcWork* p) {
    VcKindStarXC* d = p->sound.star;
    f32 cur = p->star.air_noise_volume;
    f32 delta = p->star.air_noise_level * d->air_noise_scale - cur;
    f32 v;
    if (delta > d->air_noise_step) {
        delta = d->air_noise_step;
    } else if (delta < -d->air_noise_step) {
        delta = -d->air_noise_step;
    }
    v = cur + delta;
    if (v) {
        if (v > 1.0f) {
            v = 1.0f;
        }
        if (p->star.sfx == -1) {
            p->star.sfx = vcPlaySFX(p, d->air_noise_sfx[p->machine_kind], 0.0f);
        }
        if (p->star.sfx != -1) {
            vcSetSFXVolume(p->star.sfx, v);
        }
    } else {
        lbaudio_StopTrackHandleChain(p->star.sfx);
        p->star.sfx = -1;
    }
    p->star.air_noise_volume = v;
}

void vcStarInitAirNoise(VcWork* p) {
    p->star.sfx = -1;
    p->star.air_noise_volume = 0.0f;
}
