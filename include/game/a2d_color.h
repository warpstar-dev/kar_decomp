#ifndef GAME_A2D_COLOR_H
#define GAME_A2D_COLOR_H

/* The SDK colour with an inline ctor: the debug draws build their colours in place, field by field. */

#include "types.h"
#include "dolphin/gxcolor.h"

struct RGBA : GXColor {
    RGBA(u8 ar, u8 ag, u8 ab, u8 aa) { r = ar; g = ag; b = ab; a = aa; }
};

/* The colour that copies as one word (lwz / stw) and adds and scales channel by channel (r, g, b, a in c): the colour blend
 * and the colour fade's from / to colours. */
union Color {
    u32 rgba;
    u8 c[4];
    Color() {}
    Color(const Color& o) { rgba = o.rgba; }
    /* the sum of two colours: a copy of y plus x */
    Color(Color y, const Color& x)
    {
        *this = y;
        c[0] += x.c[0];
        c[1] += x.c[1];
        c[2] += x.c[2];
        c[3] += x.c[3];
    }
};

struct Vec3;
extern "C" void SendVertexPos(const Vec3& v);   /* one float position to the FIFO: the debug draws' vertices */

/* a * (1 - t) + b * t */
extern "C" Color Color_Blend(const Color& a, const Color& b, f32 t);

#endif
