#include "types.h"

#include "dolphin/mtxtypes.h"
#include "dolphin/gx/GXVert.h"
#include "dolphin/gxcolor.h"
#include "dolphin/gx.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/pobj.h"
#include "sysdolphin/baselib/state.h"
#include "sysdolphin/baselib/debugconsole_main.h"
#include "sysdolphin/baselib/hsd_3915.h"
#include "sysdolphin/baselib/hsd_3924.h"
#include "msl/runtime.h"

/* HSD debug-draw helpers (Melee hsd_3915.c counterpart): rectangle, debug-font ASCII glyphs,
 * colour-escaped strings, gradient and tick lines, glyph bitmap blits. */

f32 var_debugCharWidth = 12.0f;
f32 var_debugCharHeight = 12.0f;
u8 var_debugLineWidth = 12;

/* the vector debug font: per glyph up to six line segments, one byte per end point (x in the high, y in the low
 * nibble), 0xFF ends the glyph; 13 bytes a glyph */
static u8 var_debugFontStrokes[0x268] = {
    0x00, 0x60, 0x60, 0x66, 0x66, 0x06, 0x06, 0x00, 0xFF, 0x00, 0x00, 0x00, 0x00,
    0x30, 0x36, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x60, 0x60, 0x63, 0x63, 0x03, 0x03, 0x06, 0x06, 0x66, 0xFF, 0x00, 0x00,
    0x00, 0x60, 0x60, 0x66, 0x66, 0x06, 0x13, 0x63, 0xFF, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x03, 0x03, 0x63, 0x40, 0x46, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x60, 0x00, 0x00, 0x03, 0x03, 0x63, 0x63, 0x66, 0x66, 0x06, 0xFF, 0x00, 0x00,
    0x00, 0x06, 0x06, 0x66, 0x66, 0x63, 0x63, 0x03, 0xFF, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x60, 0x60, 0x62, 0x62, 0x43, 0x43, 0x46, 0xFF, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x60, 0x60, 0x66, 0x66, 0x06, 0x06, 0x00, 0x03, 0x63, 0xFF, 0x00, 0x00,
    0x63, 0x03, 0x03, 0x00, 0x00, 0x60, 0x60, 0x66, 0xFF, 0x00, 0x00, 0x00, 0x00,
    0x06, 0x30, 0x30, 0x66, 0x14, 0x54, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x40, 0x40, 0x61, 0x61, 0x66, 0x66, 0x06, 0x06, 0x00, 0x03, 0x63, 0xFF,
    0x60, 0x20, 0x20, 0x03, 0x03, 0x26, 0x26, 0x66, 0xFF, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x30, 0x30, 0x63, 0x63, 0x36, 0x36, 0x06, 0x10, 0x16, 0xFF, 0x00, 0x00,
    0x60, 0x00, 0x00, 0x06, 0x06, 0x66, 0x03, 0x53, 0xFF, 0x00, 0x00, 0x00, 0x00,
    0x60, 0x00, 0x00, 0x06, 0x02, 0x42, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x60, 0x30, 0x30, 0x02, 0x02, 0x06, 0x06, 0x66, 0x66, 0x63, 0x63, 0x33, 0xFF,
    0x00, 0x06, 0x60, 0x66, 0x03, 0x63, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x10, 0x50, 0x16, 0x56, 0x30, 0x36, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x50, 0x56, 0x56, 0x16, 0x16, 0x14, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x06, 0x60, 0x03, 0x03, 0x66, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x06, 0x06, 0x66, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x06, 0x00, 0x00, 0x33, 0x33, 0x60, 0x60, 0x66, 0xFF, 0x00, 0x00, 0x00, 0x00,
    0x06, 0x00, 0x00, 0x66, 0x66, 0x60, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x30, 0x63, 0x63, 0x36, 0x36, 0x03, 0x03, 0x30, 0xFF, 0x00, 0x00, 0x00, 0x00,
    0x06, 0x00, 0x00, 0x50, 0x50, 0x61, 0x61, 0x62, 0x62, 0x53, 0x53, 0x03, 0xFF,
    0x06, 0x02, 0x02, 0x60, 0x60, 0x64, 0x64, 0x06, 0x24, 0x46, 0x46, 0x66, 0xFF,
    0x06, 0x00, 0x00, 0x60, 0x60, 0x62, 0x62, 0x02, 0x32, 0x66, 0xFF, 0x00, 0x00,
    0x60, 0x00, 0x00, 0x66, 0x66, 0x06, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x60, 0x30, 0x36, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x06, 0x06, 0x66, 0x66, 0x60, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x02, 0x02, 0x36, 0x36, 0x62, 0x62, 0x60, 0xFF, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x16, 0x16, 0x56, 0x56, 0x60, 0x32, 0x36, 0xFF, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x66, 0x60, 0x06, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x32, 0x32, 0x60, 0x32, 0x36, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x60, 0x60, 0x06, 0x06, 0x66, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x03, 0x63, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x06, 0x66, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x03, 0x22, 0x22, 0x44, 0x44, 0x63, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x63, 0x63, 0x06, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x50, 0x16, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x40, 0x22, 0x22, 0x24, 0x24, 0x46, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x20, 0x42, 0x42, 0x44, 0x44, 0x26, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x44, 0x26, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x60, 0x03, 0x03, 0x66, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x30, 0x36, 0x03, 0x63, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x61, 0x01, 0x01, 0x65, 0x65, 0x05, 0x30, 0x36, 0xFF, 0x00, 0x00, 0x00, 0x00,
};

void DrawRectangle(GXColor color, f32 x, f32 y, f32 w, f32 h)
{
    GXBegin(0x80, 0, 4);
    GXPosition2f32(x, y);
    GXColor4u8(color.r, color.g, color.b, color.a);
    GXPosition2f32(x + w, y);
    GXColor4u8(color.r, color.g, color.b, color.a);
    GXPosition2f32(x + w, y + h);
    GXColor4u8(color.r, color.g, color.b, color.a);
    GXPosition2f32(x, y + h);
    GXColor4u8(color.r, color.g, color.b, color.a);
}

f32 DrawASCII(int chr, GXColor color, f32 x, f32 y)
{
    s32 index;
    u8* glyph;
    s32 i;
    u8 p0, p1;

    if (chr >= '0' && chr <= '9') {
        index = chr - '0';
    } else if (chr >= 'A' && chr <= 'Z') {
        index = chr - 'A' + 10;
    } else if (chr >= 'a' && chr <= 'z') {
        index = chr - 'a' + 10;
    } else {
        switch (chr) {
        case '.': {
            f32 px;
            f32 py;
            GXBegin(0xB8, 0, 1);
            px = var_debugCharWidth * 0.3 + x;
            py = var_debugCharHeight * 0.9 + y;
            GXPosition2f32(px, py);
            GXColor4u8(color.r, color.g, color.b, color.a);
            return var_debugCharWidth;
        }
        case ':': {
            GXBegin(0xB8, 0, 2);
            GXPosition2f32(var_debugCharWidth * 0.3 + x, var_debugCharHeight * 0.3 + y);
            GXColor4u8(color.r, color.g, color.b, color.a);
            GXPosition2f32(var_debugCharWidth * 0.3 + x, var_debugCharHeight * 0.7 + y);
            GXColor4u8(color.r, color.g, color.b, color.a);
            return var_debugCharWidth;
        }
        case '-':
            index = 0x24;
            break;
        case '_':
            index = 0x25;
            break;
        case '~':
            index = 0x26;
            break;
        case '>':
            index = 0x27;
            break;
        case '/':
            index = 0x28;
            break;
        case '(':
            index = 0x29;
            break;
        case ')':
            index = 0x2A;
            break;
        case ',':
            index = 0x2B;
            break;
        case '<':
            index = 0x2C;
            break;
        case '+':
            index = 0x2D;
            break;
        case '$':
            index = 0x2E;
            break;
        default:
            return var_debugCharWidth;
        }
    }

    glyph = &var_debugFontStrokes[index * 13];
    i = 0;
    while (i < 0x29 && glyph[i] != 0xFF) {
        p0 = glyph[i++];
        p1 = glyph[i++];
        GXBegin(0xA8, 0, 2);
        GXPosition2f32(var_debugCharWidth * (0.11F * (p0 >> 4)) + x,
                       var_debugCharHeight * (0.11F * (p0 & 0xF)) + y);
        GXColor4u8(color.r, color.g, color.b, color.a);
        GXPosition2f32(var_debugCharWidth * (0.11F * (p1 >> 4)) + x,
                       var_debugCharHeight * (0.11F * (p1 & 0xF)) + y);
        GXColor4u8(color.r, color.g, color.b, color.a);
    }
    return var_debugCharWidth;
}

void DrawSetup(f32 f1, f32 f2, u8 mode)
{
    Mtx m;

    var_debugCharWidth = f1;
    var_debugCharHeight = f2;
    var_debugLineWidth = mode;

    HSD_ClearVtxDesc();
    GXSetCurrentMtx(0);
    HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), m);
    GXLoadPosMtxImm(m, 0);
    HSD_StateSetLineWidth(var_debugLineWidth, 5);
    HSD_StateSetPointSize(var_debugLineWidth << 1, 5);
    HSD_SetupRenderMode(0x68000002);
    GXSetVtxAttrFmt(0, 9, 0, 4, 0);
    GXSetVtxAttrFmt(0, 0xB, 1, 5, 0);
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(0xB, 1);
    HSD_StateSetCullMode(0);
}

static inline s32 hexval(u8 c)
{
    switch (c) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
        return c - '0';
    case 'a':
    case 'b':
    case 'c':
    case 'd':
    case 'e':
    case 'f':
        return c - 'a' + 10;
    case 'A':
    case 'B':
    case 'C':
    case 'D':
    case 'E':
    case 'F':
        return c - 'A' + 10;
    default:
        return 0;
    }
}

s32 DrawString(char* str, GXColor color, f32 x, f32 y)
{
    s32 i;
    char* p;

    if (str == NULL) {
        return x;
    }
    for (i = 0; str[i] != 0; i++) {
        if (str[i] != '\\') {
            x += DrawASCII(str[i], color, x, y);
        } else {
            switch (str[++i]) {
            case 'c':
            case 'C':
                p = str + i;
                color.r = hexval(p[2]) + (hexval(p[1]) << 4);
                color.g = hexval(p[4]) + (hexval(p[3]) << 4);
                color.b = hexval(p[6]) + (hexval(p[5]) << 4);
                color.a = 0xFF;
                i += 6;
                break;
            }
        }
    }
    return x;
}

void DrawGradientLine(DispGradient* entries, f32 x, f32 y, f32 ex, f32 ey)
{
    f32 dx;
    f32 dy;
    f32 t;
    f32 v1x;
    f32 v1y;

    if (entries == NULL) {
        return;
    }

    dx = ex - x;
    dy = ey - y;
    v1x = x;
    v1y = y;

    while (1) {
        GXColor color;

        t = entries->pos;
        color = entries->u.color;
        entries++;
        if (t < 0.0) {
            break;
        }
        GXBegin(0xa8, 0, 2);
        GXWGFifo.f32 = v1x;
        GXWGFifo.f32 = v1y;
        GXWGFifo.u8 = color.r;
        GXWGFifo.u8 = color.g;
        GXWGFifo.u8 = color.b;
        GXWGFifo.u8 = color.a;
        v1x = (f64)t * dx + x;
        v1y = (f64)t * dy + y;
        GXWGFifo.f32 = v1x;
        GXWGFifo.f32 = v1y;
        GXWGFifo.u8 = color.r;
        GXWGFifo.u8 = color.g;
        GXWGFifo.u8 = color.b;
        GXWGFifo.u8 = color.a;
    }
}

static inline f32 len_inline(f32 dy, f32 dx)
{
    f32 len;

    len = (dx * dx) + (dy * dy);
    if (len > 0.0F) {
        f64 e = __frsqrte(len);
        e = 0.5 * e * -(len * (e * e) - 3.0);
        e = 0.5 * e * -(len * (e * e) - 3.0);
        e = 0.5 * e * -(len * (e * e) - 3.0);
        e = len * e;
        {
            volatile f32 temp = (f32) e;
            len = temp;
        }
    }
    return len;
}

static inline f32 tickOffset(f32 len, f32 perp)
{
    return len * perp;
}

void DrawTickLine(GXColor color, f32 x1, f32 y1, f32 x2, f32 y2, f32 count)
{
    f32 dx;
    f32 dy;
    f32 perp_x;
    f32 tick6_x;
    f32 x;
    f32 y;
    f32 tick4_x;
    f32 perp_y;
    f32 tick6_y;
    f32 tick4_y;
    f32 len;
    s32 i;

    dy = y2 - y1;
    dx = x2 - x1;

    len = len_inline(dy, dx);
    perp_x = -dy / len;
    perp_y = -dx / len;

    GXBegin(0xA8, 0, 2);

    tick6_x = tickOffset(6.0F, perp_x);
    tick6_y = tickOffset(6.0F, perp_y);
    tick4_x = tickOffset(4.0F, perp_x);
    tick4_y = tickOffset(4.0F, perp_y);

    GXPosition2f32(x1, y1);
    GXColor4u8(color.r, color.g, color.b, color.a);
    GXPosition2f32(x2, y2);
    GXColor4u8(color.r, color.g, color.b, color.a);

    x = x1;
    y = y1;

    for (i = 0; (f32) i <= count; i++) {
        GXBegin(0xA8, 0, 2);
        GXPosition2f32(x, y);
        GXColor4u8(color.r, color.g, color.b, color.a);
        if ((i % 5) == 0) {
            GXPosition2f32(x + tick6_x, y + tick6_y);
        } else {
            GXPosition2f32(x + tick4_x, y + tick4_y);
        }
        GXColor4u8(color.r, color.g, color.b, color.a);
        x += dx / count;
        y += dy / count;
    }
}

void WriteGlyphPixelYUV(u8* dst, s32 flag, s32 unused0, s32 unused1, const u8* src)
{
    dst[0] = src[0];
    dst[1] = (flag & 1) ? src[2] : src[1];
}

/* the default pixel writers, one per 2-bit font value */
static GlyphEntry var_debugDefaultPixelWriters[4] = {
    { { 0x10, 0x80, 0x80, 0x00 }, WriteGlyphPixelYUV },
    { { 0x46, 0x80, 0x80, 0x00 }, WriteGlyphPixelYUV },
    { { 0x7C, 0x80, 0x80, 0x00 }, WriteGlyphPixelYUV },
    { { 0xB3, 0x80, 0x80, 0x00 }, WriteGlyphPixelYUV },
};

/* the console font: 0x80 glyph bitmaps; the build extracts it from the DOL */
DebugFontGlyph HSD_DebugFontAtlas[0x80] = {
#include "sysdolphin/baselib/debug_font.inc"
};

#define x (*px)
#define off_x (*poff_x)
#define off_y (*poff_y)
#define y (*py)
static inline void glyphRows(u8* bmp, s32* px, s32* poff_x, s32* poff_y, s32* py, u8* dst, s32 w, s32 h,
                             s32 stride, GlyphEntry* tbl)
{
    s32 val;
    GlyphEntry* entry;
    s32 sbx;
    s32 sx;
    u8* src;
    u8* cur_dst;
    u8* shift;
    s32 col;
    s32 bit_x;
    s32 bit_off;
    u32 word;
    u32 max_x;
    s32 x2;
    s32 data_off;

    max_x = w;
    if ((u32) (x + 11) < w) max_x = x + 11;
    if (x >= 0) goto init;
    off_x = -x;
    x = 0;
    goto init;
mid:
    x2 = x * 2;
    data_off = off_y * 4;
    while (off_y < 14 && (u32) y < h) {
        col = sx;
        bit_x = sbx;
        src = bmp + data_off;
        cur_dst = dst + (s32) ((u32) y * (u32) stride) + x2;
        while ((u32) col < max_x) {
            word = *(u32*) (src + (((u32) bit_x >> 2) & 0x3FFFFFFC));
            shift = cur_dst;
            bit_off = bit_x & 0xF;
            while (bit_off < 16 && (u32) col < max_x) {
                val = (word >> ((15 - bit_off) * 2)) & 3;
                entry = &tbl[val];
                entry->callback(shift, col, (u32) y, val, entry->yuv);
                bit_off++;
                bit_x++;
                shift += 2;
                cur_dst += 2;
                col++;
            }
        }
        off_y++;
        data_off += 4;
        y++;
    }
    return;
init:
    sx = (s32)(u32)x;
    sbx = (s32)(u32)off_x;
    goto mid;
}
#undef x
#undef off_x
#undef off_y
#undef y

void DrawGlyphXFB(void* bitmap, s32 x, s32 y, void* dst, s32 w, s32 h,
                 s32 stride, GlyphEntry* tbl)
{
    s32 off_x;
    s32 off_y;
    u8* bmp;

    bmp = bitmap;
    off_y = 0;
    off_x = 0;
    if (tbl == NULL) {
        tbl = var_debugDefaultPixelWriters;
    }
    if (y < 0) {
        off_y = -y;
        y = 0;
    }
    glyphRows(bmp, &x, &off_x, &off_y, &y, dst, w, h, stride, tbl);
}

#define x (*px)
#define off_x (*poff_x)
#define off_y (*poff_y)
#define y (*py)
static inline void glyphRowsField(u8* bmp, s32* px, s32* poff_x, s32* poff_y, s32* py, u8* dst, s32 w,
                                  s32 h, s32 stride, GlyphEntry* tbl)
{
    s32 val;
    GlyphEntry* entry;
    s32 sbx;
    s32 sx;
    s32 row_idx;
    u8* src;
    u8* cur_dst;
    u8* shift;
    s32 col;
    s32 bit_x;
    s32 bit_off;
    u32 word;
    u32 max_x;
    s32 x2;
    s32 data_off;

    max_x = w;
    if ((u32) (x + 11) < w) max_x = x + 11;
    if (x >= 0) goto init;
    off_x = -x;
    x = 0;
    goto init;
mid:
    x2 = x * 2;
    data_off = off_y * 4;
    while (off_y < 14 && (u32) y < h) {
        col = sx;
        bit_x = sbx;
        src = bmp + data_off;
        cur_dst = dst + (s32) ((u32) row_idx * (u32) stride) + x2;
        while ((u32) col < max_x) {
            word = *(u32*) (src + (((u32) bit_x >> 2) & 0x3FFFFFFC));
            shift = cur_dst;
            bit_off = bit_x & 0xF;
            while (bit_off < 16 && (u32) col < max_x) {
                val = (word >> ((15 - bit_off) * 2)) & 3;
                entry = &tbl[val];
                entry->callback(shift, col, (u32) y, val, entry->yuv);
                bit_off++;
                bit_x++;
                shift += 2;
                cur_dst += 2;
                col++;
            }
        }
        off_y += 2;
        data_off += 8;
        row_idx++;
        y += 2;
    }
    return;
init:
    row_idx = y / 2;
    sx = (s32)(u32)x;
    sbx = (s32)(u32)off_x;
    goto mid;
}
#undef x
#undef off_x
#undef off_y
#undef y

void DrawGlyphXFBField(void* bitmap, s32 x, s32 y, s32 parity, void* dst, s32 w,
                 s32 h, s32 stride, GlyphEntry* tbl)
{
    s32 off_x;
    s32 off_y;
    u8* bmp;

    bmp = bitmap;
    off_y = 0;
    off_x = 0;
    if (tbl == NULL) {
        tbl = var_debugDefaultPixelWriters;
    }
    if (y < 0) {
        off_y = -y;
        y = 0;
    }
    if (y % 2 != parity) {
        y++;
        off_y++;
    }
    glyphRowsField(bmp, &x, &off_x, &off_y, &y, dst, w, h, stride, tbl);
}
