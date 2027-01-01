#ifndef _MSL_MATH_PPC_H_
#define _MSL_MATH_PPC_H_

/*
 * MSL's inline sqrtf (its math_ppc.h), for the units that expand it; the others call the library function of the same name.
 */

#include "types.h"
#include "msl/math.h"

extern inline f32 sqrtf(f32 x)
{
    volatile f32 y;
    if (x > 0.0f) {
        f64 guess = __frsqrte((f64)x);              /* a first estimate of 1 / sqrt(x) */
        guess = 0.5 * guess * (3.0 - guess * guess * x); /* three Newton steps */
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        y = (f32)(x * guess);
        return y;
    }
    return x;
}

#endif
