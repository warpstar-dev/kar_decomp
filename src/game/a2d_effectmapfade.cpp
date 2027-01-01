/* a2d_effectmapfade.cpp = EffectMapFade::EffectMapFade() (stores __vt__13EffectMapFade after the ObjCollect<EffectMapFade> level;
 * KurakkoMgr::Kurakko's ctors construct their fade member with it, a2d_kurakko.cpp) */
#include "types.h"
#include "game/a2d_wipeeffect.h"
#include "dolphin/gx.h"
#include "game/a2d_game_lib.h"
#include "game/a2d_base.h"
#include "sysdolphin/baselib/cobj.h"

EffectMapFade::EffectMapFade() : timer(0), duration(0), hold(0) {}

/* EffectMapFade's per-frame update (GameEffect::UpdateAllEffects walks the list) */
extern "C" void EffectMapFade_Update(EffectMapFade* self) {
    u32 total = self->duration;
    f32 inv;
    f32 t;
    u32 count;

    if (total != 0) {
        t = (f32)self->timer / (f32)total;
    } else {
        t = 0.0f;
    }
    inv = 1.0f - t;
    self->color.r = (((f32)self->startColor.r * t) + ((f32)self->endColor.r * inv));
    self->color.g = (((f32)self->startColor.g * t) + ((f32)self->endColor.g * inv));
    self->color.b = (((f32)self->startColor.b * t) + ((f32)self->endColor.b * inv));
    self->color.a = (((f32)self->startColor.a * t) + ((f32)self->endColor.a * inv));
    count = self->timer;
    if (count != 0) {
        self->timer = count - 1;
        if (self->hold == 0 && self->timer == 0) {
            self->timer = 0;
            self->duration = 0;
            self->hold = 0;
        }
    }
}

static inline bool wipeItemActive(EffectMapFade* item) {
    if (item->timer != 0 || item->hold != 0) {
        return true;
    }
    return false;
}

static inline void wipePos(f32 x, f32 y) {
    *(volatile f32*)0xCC008000 = x;
    *(volatile f32*)0xCC008000 = y;
}

void EffectMapFadeContainer::DrawAll() {
    f32 sumA = 0.0f;
    f32 sumB = sumA;
    f32 sumC = sumA;
    f32 sumD = sumA;
    u32 n = 0;
    EffectMapFade* item = dynamic_cast<EffectMapFade*>(ObjCollect<EffectMapFade>::head);

    while (item != NULL) {
        if (wipeItemActive(item)) {
            GXColor c = item->color;
            n++;
            sumA += (f32)c.r;
            sumB += (f32)c.g;
            sumC += (f32)c.b;
            sumD += (f32)c.a;
        }
        item = item->nextT();
    }
    if (n != 0) {
        f32 inv = 1.0f / (f32)n;
        GXColor col;
        col.r = sumA * inv;
        col.g = sumB * inv;
        col.b = sumC * inv;
        col.a = sumD * inv;
        if (HSD_CObjSetCurrent(orthoCObj)) {
            f32 l, t, r, b;
            FL_SetupScreenDraw(orthoCObj);
            GXClearVtxDesc();
            GXSetCullMode(2);
            GXSetNumTexGens(0);
            GXSetNumTevStages(1);
            GXSetTevColor(1, col);
            GXSetZMode(0, 7, 0);
            GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XY, GX_F32, 0);
            GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
            GXSetTevOrder(0, 0xff, 0xff, 4);
            GXSetTevColorIn(0, 0xf, 0xf, 0xc, 2);
            GXSetTevColorOp(0, 0, 0, 0, 1, 0);
            GXSetTevAlphaIn(0, 7, 7, 6, 1);
            GXSetTevAlphaOp(0, 0, 0, 0, 1, 0);
            GXSetBlendMode(1, 4, 5, 0);
            GXBegin(0x80, 0, 4);
            l = 0.0f;
            t = 0.0f;
            r = 660.0f;
            b = 480.0f;
            wipePos(l, -t);
            wipePos(r, -t);
            wipePos(r, -b);
            wipePos(l, -b);
            HSD_CObjEndCurrent();
        }
    }
}
