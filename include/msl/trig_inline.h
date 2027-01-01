#ifndef _MSL_TRIG_INLINE_H_
#define _MSL_TRIG_INLINE_H_

/*
 * The polynomial sine that the units' own sin / cos functions (lbvector_sin, mtx_cos, vcSin ..) inline: each unit has the
 * same two functions with the same constants, so the original had them in one shared header.
 * x is folded into 0 .. pi/4 step by step; h is pi/2, handed on as the double it is compared with.
 */

#include "types.h"

static inline f32 sinPoly(f32 x)
{
    return x * (1.0f - (x * x) * (0.16666669f - (x * x) * (0.008332824f - 0.00019587841f * (x * x))));
}

static inline f32 cosPoly2(f32 x2)
{
    return 0.9999998f - x2 * (0.49999395f - x2 * (0.04163633f - 0.0013400711f * x2));
}

static inline f32 cosPoly(f32 x)
{
    return cosPoly2(x * x);
}

static inline f32 sinQuarter(f32 x, f64 h)
{
    if (x <= 0.7853981633974483) {
        return sinPoly(x);
    }
    return cosPoly(h - x);
}

static inline f32 sinHalf(f32 x)
{
    f64 h = 1.5707963267948966;
    if (x <= h) {
        return sinQuarter(x, h);
    }
    return sinQuarter(3.141592653589793 - x, h);
}

static inline f32 sinPos(f32 x)
{
    while (x > 6.283185307179586) {
        x -= 6.283185307179586;
    }
    if (x <= 3.141592653589793) {
        return sinHalf(x);
    }
    return -sinHalf(x - 3.141592653589793);
}

#endif
