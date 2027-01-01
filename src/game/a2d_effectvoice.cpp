/* EffectVoice's virtuals (__vt__11EffectVoice slots 8, 9, 12, 15). EffectVoice_Start starts the ripple fade
 * (tu_803065B8.cpp: the mike's rippleTime / rippleStrength), Update__11EffectVoiceFv steps it. */
#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/a2d_effect.h"
#include "game/a2d_postdrawlist.h"

/* Recovered C for kar_a2d_effecthandle__near_8037c948 from src/kar/a2d/a2d_effecthandle.cpp in the matching decompilation at
 * refs/kar_wj (identical DOL). Attribution: that project's authors. */
void EffectVoice::Update()
{
    if (timeLeft != 0) {
        f32 t = 1.0f - ((f32) timeLeft / (f32) duration);
        if (var_jitter != 0) {
            var_jitter = 0;
            t += 0.05f;
        } else {
            t = t - 0.05f;
            var_jitter = 1;
            if (t <= 0.0f) {
                t = 0.001f;
            }
        }
        scale[2] = t;
        scale[1] = t;
        scale[0] = t;
        if (timeLeft < 0x12) {
            f32 m = ((f32) timeLeft / 18.0f) * strength;
            var_indOffset = -0.5f + m;
        }
        if (timeLeft > 0) {
            timeLeft = timeLeft - 1;
            if (timeLeft == 0) {
                enabled = 0;
            }
        }
    }
}

extern "C" void EffectVoice_Start(EffectVoice* self, s32 time, f32 strength) {
    Vec3 pos;
    Vec3* pp = &pos;
    Vec3* src = self->owner_pos;

    if (src != NULL) {
        pp->x = src->x;
        pp->y = src->y;
        pp->z = src->z;
    } else {
        pp->x = pp->y = pp->z = 0.0f;
    }
    self->duration = time;
    self->timeLeft = time;
    self->strength = strength;
    self->type = 2;
    self->pos.x = pp->x;
    self->pos.y = pp->y;
    self->pos.z = pp->z;
    self->enabled = 1;
    self->scale[2] = 0.0f;
    self->scale[1] = 0.0f;
    self->scale[0] = 0.0f;
    self->alpha = 0.0f;
    self->var_indOffset = (-0.19999999f);
}
