#ifndef _MSL_MATH_INLINE_H_
#define _MSL_MATH_INLINE_H_

#include "msl/math.h"

/* MSL's inline fabs, for the library units. Game C units call the out-of-line copy, so math.h only declares it.
 * extern inline: no copy is emitted, a call past the inline depth limit goes to the library function. */
extern inline f64 fabs(f64 x)
{
    return __fabs(x);
}

#endif
