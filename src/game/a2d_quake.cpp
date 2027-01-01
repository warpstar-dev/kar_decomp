#include "types.h"
#include "game/kar_vec.h"
#include "dolphin/mtxtypes.h"
#include "game/a2d_sector.h"
#include "sysdolphin/baselib/random.h"

Quake::Quake() : testCount(0x14), testAmp(1.0f), testDecay(-0.02f)
{
    Quake_Reset(this);
}

void Quake_Reset(Quake* p)
{
    p->count = 0;
    p->off.x = p->off.y = p->off.z = 0.0f;
    p->prev.x = p->off.x;
    p->prev.y = p->off.y;
    p->prev.z = p->off.z;
}

#pragma push

#define K0 0.0f

void Quake_Update(Quake* p)
{
    f32 v;
    f32 t;

    p->prev.x = p->off.x;
    p->prev.y = p->off.y;
    p->prev.z = p->off.z;
    if (p->count != 0) {
        p->count--;
        if (p->off.x > 0.0f) {
            t = p->amp * -HSD_Randf(); v = t / 2.0f;
        } else {
            t = p->amp * HSD_Randf(); v = t / 2.0f;
        }
        p->off.x = v;
        p->off.y = p->amp * HSD_Randf() - p->amp / 2.0f;
        p->off.z = p->amp * HSD_Randf() - p->amp / 2.0f;
        p->amp += p->decay;
        if (p->amp < 0.0f) {
            p->amp = 0.0f;
        }
    } else {
        p->off.z = 0.0f;
        p->off.y = 0.0f;
        p->off.x = 0.0f;
        p->amp = 0.0f;
    }
}
#pragma pop

#pragma push

void Quake_Start(Quake* p, s32 count, f32 amp, f32 decay) {
    if (amp >= p->amp) {
        p->count = count;
        p->amp = amp;
        p->decay = decay;
    }
}
#pragma pop

#pragma push

extern "C" Vec3 Quake_GetDelta(const Quake* p)
{
    Vec3 v;
    v.x = p->off.x - p->prev.x;
    v.y = p->off.y - p->prev.y;
    v.z = p->off.z - p->prev.z;
    return v;
}
#pragma pop

#pragma push

void Quake_StartSmall(Quake* p)
{
    if (0.5f >= p->amp) {
        p->count = 0xc;
        p->amp = 0.5f;
        p->decay = -0.01f;
    }
}
#pragma pop

#pragma push

void Quake_StartMid(Quake* p)
{
    if (0.8f >= p->amp) {
        p->count = 0x14;
        p->amp = 0.8f;
        p->decay = -0.018f;
    }
}
#pragma pop
