/* EffectRearHideSub: the rear-hide post-draw effect, its 10-slot manager ctor and virtuals */
#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "game/a2d_postdrawlist.h"
#include "game/a2d_effect.h"
#include "msl/NMWException.h"

extern "C" void EffectRearHide_Update(EffectHandle* h) {
    EffectRearHide* m = (EffectRearHide*)h->hook_arg;
    s32 n = m->time;
    u8* e;
    s32 i;
    s32 k;
    if (n != 0) {
        if (n > 0) {
            m->time = n - 1;
        }
        if (m->spawnTimer == 0) {
            e = (u8*)m;
            i = 0;
            for (k = 10; k != 0; k--) {
                if (((EffectRearHide*)e)->items[0].fade_timer == 0) {
                    Vec3 v = *m->dir;
                    PSVECScale(&v, &v, (-3.6f));
                    PSVECAdd(&v, m->pos, &v);
                    m->items[i].fade_timer = 0x36;
                    m->items[i].type = 2;
                    m->items[i].pos.x = v.x;
                    m->items[i].pos.y = v.y;
                    m->items[i].pos.z = v.z;
                    m->spawnTimer = 6;
                    return;
                }
                e += sizeof(EffectRearHideSub);
                i++;
            }
        } else {
            m->spawnTimer = m->spawnTimer - 1;
        }
    }
}

#define ONE 1.0f

void EffectRearHideSub::Update()
{
    if (fade_timer != 0) {
        f32 t = ONE - (f32)fade_timer / 54.0f;
        f32 v;
        f32 sc;
        if (t < 0.45f) {
            v = t / 0.45f;
        } else {
            v = (t - ONE) / 0.55f;
        }
        sc = 3.4f * v;
        scale[2] = sc;
        scale[1] = sc;
        scale[0] = sc;
        alpha = v;
        enabled = 1;
        fade_timer = fade_timer - 1;
        return;
    }
    enabled = 0;
}

EffectRearHideSub::EffectRearHideSub() : PostDrawEffect(1.6f, 1.6f)
{
    type = 0;
    scroll_y = 0.0f;
    scroll_speed = 0.005f;
    var_indOffset = -0.36f;
    fade_timer = 0;
}

EffectRearHide::EffectRearHide(Vec3* a, Vec3* b) : pos(0), dir(0), time(0), spawnTimer(0) {
    effect.hook = (void*)EffectRearHide_Update;
    effect.hook_arg = this;
    pos = a;
    dir = b;
}

extern "C" void EffectRearHide_SetTime(EffectRearHide* p, s32 time) {
    p->time = time;
}
