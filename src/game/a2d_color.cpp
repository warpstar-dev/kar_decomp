#include "types.h"
#include "game/a2d_color.h"

/*
 * Color_Blend: linear blend of two RGBA8 colours, *out = a * (1 - t) + b * t.
 * The colour is a 4-byte class with a user copy ctor, so CW copies it with one lwz/stw and keeps
 * every temporary on the stack; the sum is the (scaled b, scaled a) constructor.
 */

static Color operator*(Color c, f32 s)
{
    c.c[0] = c.c[0] * s;
    c.c[1] = c.c[1] * s;
    c.c[2] = c.c[2] * s;
    c.c[3] = c.c[3] * s;
    return c;
}

extern "C" Color Color_Blend(const Color& a, const Color& b, f32 t)
{
    Color c(b * t, a * (1.0f - t));
    return c;
}
