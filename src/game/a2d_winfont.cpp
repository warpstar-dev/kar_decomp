#include "types.h"
#include "msl/string.h"
#include "dolphin/gx/GXVert.h"
#include "dolphin/gx.h"
#include "game/a2d_window.h"
/* the text behind a leading "SCALE(..)" command */
char* WinFontHandle::ParseCommand(char* s)
{
    s32 n = strchr(s, '(') - s;
    if (strncmp(s, "SCALE", n) == 0) {
        s += n;
    }
    return s;
}

/* draws a 24x24 textured quad (twice when flag 1 is set, the copy offset by the scale), with an 8*scale skew when flag
 * 2 is set. */

void WinFontHandle::DrawGlyph(u32* unused, s32 x, s32 y, s32 u, s32 v) const
{
    f32 w;
    f32 sk;
    f32 u0;
    f32 v0;
    f32 u1;
    f32 v1;
    f32 x2;
    f32 y2;
    u32 i;

    w = 24.0f * scale;
    if (style & 2) {
        sk = 8.0f * scale;
    } else {
        sk = 0.0f;
    }
    u0 = (f32)u / 512.0f;
    v0 = (f32)v / 512.0f;
    u1 = (f32)(u + 0x18) / 512.0f;
    v1 = (f32)(v + 0x18) / 512.0f;
    x2 = (f32)x + w;
    y2 = (f32)y + w;
    for (i = 0; i < (style & 1) + 1; i++) {
        GXBegin(0x80, 0, 4);
        GXWGFifo.f32 = sk + ((f32)i * scale + (f32)x);
        GXWGFifo.f32 = (f32)y;
        GXWGFifo.f32 = u0;
        GXWGFifo.f32 = v0;
        GXWGFifo.f32 = sk + ((f32)i * scale + x2);
        GXWGFifo.f32 = (f32)y;
        GXWGFifo.f32 = u1;
        GXWGFifo.f32 = v0;
        GXWGFifo.f32 = (f32)i * scale + x2;
        GXWGFifo.f32 = y2;
        GXWGFifo.f32 = u1;
        GXWGFifo.f32 = v1;
        GXWGFifo.f32 = (f32)i * scale + (f32)x;
        GXWGFifo.f32 = y2;
        GXWGFifo.f32 = u0;
        GXWGFifo.f32 = v1;
    }
}

void WidgetLabel::CalcSize()
{
    FontLayoutRect r;
    WinFontLayout o;
    FontLayout_Measure(&r, &o, &font, text);
    setSize(r.right - r.left, r.bottom - r.top);
}
void WidgetLabel::Draw(WindowMgr* mgr) const
{
    WinFontLayout o;
    FontLayout_Print(&o, &font, text);
}
