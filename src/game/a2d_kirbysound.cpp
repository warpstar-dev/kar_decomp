#include "types.h"
#include "game/a2d_kirby.h"
#include "game/sfxid.h"
#include "game/a2d_math.h"
#include "game/a2d_sound.h"
#include "game/a2d_unit.h"
#include "msl/string.h"
/* The km/h factor is game/a2d_unit.h's unitKmPerHour(), whose `unit = 1.0f` local keeps the 1.0f multiply. */

KirbySound::KirbySound(s32 player, u32 course)
    : enabled(1), course(course), engine(player, 1, 1), snd1(player, 1, 1), charge(player, 1, 1), fullCharge(player, 1, 1),
      skid(player, 1, 1), snd5(player, 1, 1), dash(player, 1, 1), wallHit(player, 1, 1), landing(player, 1, 1),
      dashPanel(player, 1), lightRail(player, 1)
{
    engineId = -1;
    volume = (s32)KirbySound_GetTuningTable()->engine.volumeBase;
    fade = 1.0f;
    pitch = (s32)KirbySound_GetTuningTable()->engine.pitchBase;
}

void KirbySound_StopAll(KirbySound* ks)
{
    SoundHandle_Stop(&ks->engine);
    SoundHandle_Stop(&ks->snd1);
    SoundHandle_Stop(&ks->charge);
    SoundHandle_Stop(&ks->fullCharge);
    SoundHandle_Stop(&ks->skid);
    SoundHandle_Stop(&ks->snd5);
    SoundHandle_Stop(&ks->dash);
    SoundHandle_Stop(&ks->wallHit);
    SoundHandle_Stop(&ks->dashPanel);
}

/* KirbySound_UpdateEngine .. KirbySound_PlayWallHit: KirbySound's per-event sound updates; each plays and tunes one of its handles
 * (engine, charge, fullCharge, skid, dash, wallHit) while enabled (ctor 1) is set. */
#define rate rate_802F0D30

#define KAC 255.0f

/* the volume clamps: max_<s32>(v, 0) / min_<s32>(v, 0xFF) bind each bound to a reference temporary (0, 0xFF per call
 * site) */
template <typename T> static inline const T& max_(const T& a, const T& b) { return (a < b) ? b : a; }
template <typename T> static inline const T& min_(const T& a, const T& b) { return (b < a) ? b : a; }

extern "C" {
void KirbySound_UpdateEngine(KirbySound* self, F32Value speed, s32 id)
{
    Prm* p;
    s32 v;
    s32 d;
    s32 step;
    f32 f;

    if (self->enabled == 0) {
        return;
    }
    switch (id) {
    case 0x60002:
        p = &KirbySound_GetTuningTable()->grindEngine;
        if (self->engineId != id) {
            self->volume = KirbySound_GetTuningTable()->engine.volumeBase;
            self->fade = 1.0f;
            self->pitch = KirbySound_GetTuningTable()->engine.pitchBase;
        }
        break;
    default:
        p = &KirbySound_GetTuningTable()->engine;
        break;
    }
    SoundHandle_PlayIfNotPlaying(&self->engine, id);
    self->engineId = id;
    {
        const F32ValueResult& r = FL_Abs<KmPerHourUnit>(speed);
        v = p->volumeRate * (r.v / unitKmPerHour()) + p->volumeBase;
    }
    v = max_<s32>(v, 0);
    v = min_<s32>(v, 0xFF);
    v &= ~1;
    if (v == self->volume) {
        self->fade -= p->fadeStep;
        {
        f32 lo;
        if (self->fade < (lo = p->fadeMin)) {
            self->fade = lo;
        }
        }
    } else {
        self->fade += p->fadeStep;
        if (self->fade > 1.0f) {
            self->fade = 1.0f;
        }
    }
    d = v - self->volume;
    step = KAC * p->volumeStep;
    if (step <= __abs(d)) {
        if (d > 0) {
            v = self->volume + step;
        } else {
            v = self->volume - step;
        }
    }
    self->volume = v;
    SoundHandle_SetVolume(&self->engine, (f32)v * self->fade);
    {
        const F32ValueResult& r = FL_Abs<KmPerHourUnit>(speed);
        f = p->pitchRate * (r.v / unitKmPerHour()) + p->pitchBase;
    }
    {
    f32 hi = p->pitchMax;
    if (f > hi) {
        f = hi;
    }
    }
    d = (s32)f - self->pitch;
    step = p->pitchStep;
    if (step <= __abs(d)) {
        if (d > 0) {
            f = self->pitch + step;
        } else {
            f = self->pitch - step;
        }
    }
    SoundHandle_SetPitch(&self->engine, self->pitch = f);
}
}
#undef rate

extern "C" {

void KirbySound_UpdateCharge(KirbySound* s, u8 flag, F32Value charge)
{
    if (s->enabled) {
        if (flag) {
            f32 m = UnitPow<0>(1.0f) * (UnitPow<0>(1.0f) * UnitPow<0>(1.0f));
            m = 0.01f * m;
            if (charge.v / m < 100.0f) {
                SoundHandle_PlayIfNotPlaying(&s->charge, SFX_a2d_charge1);
            } else {
                SoundHandle_PlayIfNotPlaying(&s->charge, SFX_a2d_charge2);
            }
        } else {
            SoundHandle_Stop(&s->charge);
        }
        SoundHandle_SetVolume(&s->charge, KirbySound_GetTuningTable()->chargeVolume);
    }
}
}

extern "C" {

void KirbySound_PlayFullCharge(KirbySound* p)
{
    if (p->enabled) {
        SoundHandle_PlayIfNotPlaying(&p->fullCharge, SFX_a2d_charge_max);
    }
}
}

inline bool operator>=(const F32Value& a, F32ValueOut b) { return a.v >= b.v; }

extern "C" void KirbySound_UpdateSkid(KirbySound* self, F32Value speed, bool pushing) {
    s32 v;

    if (self->enabled) {
        speed.v = FL_Abs<KmPerHourUnit>(speed).v;
        v = 0;
        if (!pushing) {
            SoundHandle_PlayIfNotPlaying(&self->skid, SFX_a2d_driftnoize2);
            if (speed >= F32ValueOut(KirbySound_GetTuningTable()->skidNormal.minSpeed)) {
                const F32ValueResult& t = FL_Abs<KmPerHourUnit>(speed);
                f32 r = unitKmPerHour();
                v = (s32)(t.v / r * KirbySound_GetTuningTable()->skidNormal.volumeRate + KirbySound_GetTuningTable()->skidNormal.volumeBase);
            }
        } else {
            SoundHandle_PlayIfNotPlaying(&self->skid, SFX_a2d_driftnoize);
            if (speed >= F32ValueOut(KirbySound_GetTuningTable()->skidPush.minSpeed)) {
                const F32ValueResult& t = FL_Abs<KmPerHourUnit>(speed);
                f32 r = unitKmPerHour();
                v = (s32)(t.v / r * KirbySound_GetTuningTable()->skidPush.volumeRate + KirbySound_GetTuningTable()->skidPush.volumeBase);
            }
        }
        v = max_<s32>(v, 0);
        v = min_<s32>(v, 0xFF);
        SoundHandle_SetVolume(&self->skid, v);
    }
}

extern "C" {

static inline f32 conv(const F32Value& charge)
{
    f32 m = UnitPow<0>(1.0f) * (UnitPow<0>(1.0f) * UnitPow<0>(1.0f));
    m = 0.01f * m;
    return charge.v / m;
}

void KirbySound_PlayDash(KirbySound* s, F32Value charge)
{
    if (s->enabled) {
        if (conv(charge) >= 99.0f) {
            SoundHandle_Play(&s->dash, SFX_a2d_dash_l, 0);
            SoundHandle_SetVolume(&s->dash, KirbySound_GetTuningTable()->dashVolume[2]);
        } else if (conv(charge) > 55.0f) {
            SoundHandle_Play(&s->dash, SFX_a2d_dash_m, 0);
            SoundHandle_SetVolume(&s->dash, KirbySound_GetTuningTable()->dashVolume[1]);
        } else if (conv(charge) > 20.0f) {
            SoundHandle_Play(&s->dash, SFX_a2d_dash_s, 0);
            SoundHandle_SetVolume(&s->dash, KirbySound_GetTuningTable()->dashVolume[0]);
        }
    }
}
}

extern "C" {
#include "game/lbaudio.h"

void KirbySound_PlayWallHit(KirbySound* self, F32Value speed) {
    f32 s;
    s32 v;
    s32 b;
    f32 a, c;
    if (self->enabled == 0) return;
    if (b = (lbaudio_IsTrackHandlePlaying(self->wallHit.track) != 0), b) return;
    SoundHandle_Play(&self->wallHit, SFX_a2d_kabe_hit, 0);
    {
        s = unitKmPerHour();
    }
    c = KirbySound_GetTuningTable()->wallHitVolume;
    v = c * (speed.v / s);
    v = max_<s32>(v, 0);
    v = min_<s32>(v, 0xFF);
    SoundHandle_SetVolume(&self->wallHit, v);
}
}

extern "C" {

void KirbySound_PlayLanding(KirbySound* obj, char* name) {
    if (name == NULL) {
        return;
    }
    switch (obj->course) {
    case 0:
        SoundHandle_Play(&obj->landing, SFX_a2d_tyak_grass, 0);
        break;
    case 1:
        SoundHandle_Play(&obj->landing, SFX_a2d_tyak_sand, 0);
        break;
    case 2:
        if (strncmp(name, "GROUND_MEADOW", 12) == 0) {
            SoundHandle_Play(&obj->landing, SFX_a2d_tyak_grass, 0);
        } else {
            SoundHandle_Play(&obj->landing, SFX_a2d_tyak_rock, 0);
        }
        break;
    case 3:
        SoundHandle_Play(&obj->landing, SFX_a2d_tyak_rock, 0);
        break;
    case 4:
        SoundHandle_Play(&obj->landing, SFX_a2d_tyak_rock, 0);
        break;
    case 5:
        if (strncmp(name, "GROUND_SEA", 9) == 0 || strncmp(name, "GROUND_NAGARE", 12) == 0) {
            SoundHandle_Play(&obj->landing, SFX_a2d_tyak_pool, 0);
        } else {
            SoundHandle_Play(&obj->landing, SFX_a2d_tyak_rock, 0);
        }
        break;
    case 6:
        SoundHandle_Play(&obj->landing, SFX_a2d_tyak_iron, 0);
        break;
    }
}

void KirbySound_PlayDashPanel(KirbySound* p)
{
    if (p->enabled) {
        SoundHandle_Play(&p->dashPanel, SFX_a2d_map_dpanel_dash, 0);
    }
}

void KirbySound_PlayLightRailIn(KirbySound* p)
{
    if (p->enabled) {
        SoundHandle_Play(&p->lightRail, SFX_a2d_map_light_rail_in, 0);
    }
}

void KirbySound_PlayLightRailOut(KirbySound* p)
{
    if (p->enabled) {
        SoundHandle_Play(&p->lightRail, SFX_a2d_map_light_rail_out, 0);
    }
}
}
