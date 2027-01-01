/* RomFont and RomFont::Handle: the glyphs of the IPL ROM font (OSGetFontTexture). WinFontHandle shares slots 1..5. */
#include "types.h"
#include "game/heap.h"
#include "dolphin/os.h"
#include "game/kar_vector.h"
#include "game/a2d_font.h"
#include "dolphin/gx.h"
#include "dolphin/gx/GXStruct.h"

extern "C" { OSFontHeader* RomFont_fontData; }
RomFont::RomFont()
{
    {
        HeapAlignGuard guard;
        if (OSGetFontEncode() == 1) {
            RomFont_fontData = (OSFontHeader*)operator new(0x120F00);
        } else {
            RomFont_fontData = (OSFontHeader*)operator new(0x20120);
        }
        OSInitFont(RomFont_fontData);
    }
}

u32 RomFont::Handle::GetCharWidth(u16 code) const
{
    void* image;
    s32 x;
    s32 y;
    s32 width;

    if (code & 0xFF00) {
        OSGetFontTexture((char*)&code, &image, &x, &y, &width);
    } else {
        OSGetFontTexture((char*)&code + 1, &image, &x, &y, &width);
    }
    return (f32)width * scale;
}

void RomFont::Handle::SetupTev() const
{
    GXSetNumChans(1);
    GXSetChanCtrl(4, 0, 0, 0, 0, 0, 2);
    GXSetTexCoordGen2(0, 1, 4, 0x3c, 0, 0x7d);
    GXSetBlendMode(1, 4, 5, 0);
    GXSetNumTexGens(1);
    GXSetNumTevStages(1);
    GXSetTevOrder(0, 0, 0, 0xff);
    GXSetTevColorIn(0, 0xf, 8, 2, 0xf);
    GXSetTevColorOp(0, 0, 0, 0, 1, 0);
    GXSetTevAlphaIn(0, 7, 4, 1, 7);
    GXSetTevAlphaOp(0, 0, 0, 0, 1, 0);
}

static inline void drawGlyph(const RomFont::Handle* self, s32 x, s32 y, s32 s, s32 t)
{
    u32 unused;
    self->DrawGlyph(&unused, x, y, s, t);
}

void RomFont::Handle::DrawChar(s32 a, s32 b, u16 c) const
{
    GXTexObj tobj;
    void* img;
    s32 x;
    s32 y;
    s32 z;
    u16 ch;
    ch = c;
    if (c & 0xff00) {
        OSGetFontTexture((char*)&ch, &img, &x, &y, &z);
    } else {
        OSGetFontTexture((char*)&ch + 1, &img, &x, &y, &z);
    }
    GXInitTexObj(&tobj, img, 0x200, 0x200, GX_TF_I4, GX_CLAMP, GX_CLAMP, 0);
    GXLoadTexObj(&tobj, 0);
    GXSetTevColor(1, color);
    GXInvalidateVtxCache();
    GXClearVtxDesc();
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XY, GX_F32, 0);
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    drawGlyph(this, a, b, x, y);
}

static inline void fontPos(f32 x, f32 y) {
    *(volatile f32*)0xCC008000 = x;
    *(volatile f32*)0xCC008000 = y;
}

void RomFont::Handle::DrawGlyph(u32* unused, s32 x, s32 y, s32 s, s32 t) const
{
    f32 u0;
    f32 v0;
    f32 u1;
    f32 w;
    f32 v1;

    w = 24.0f * scale;
    u0 = (f32)s / 512.0f;
    v0 = (f32)t / 512.0f;
    u1 = (f32)(s + 24) / 512.0f;
    v1 = (f32)(t + 24) / 512.0f;

    GXBegin(0x80, 0, 4);
    fontPos((f32)x, (f32)y);
    fontPos(u0, v0);
    fontPos((f32)x + w, (f32)y);
    fontPos(u1, v0);
    fontPos((f32)x + w, (f32)y + w);
    fontPos(u1, v1);
    fontPos((f32)x, (f32)y + w);
    fontPos(u0, v1);
}

u32 RomFont::Handle::GetCharHeight(u16) const
{
    return 24.0f * scale;
}
