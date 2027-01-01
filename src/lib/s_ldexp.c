#include "types.h"
#include "msl/math.h"

#define __HI(x) *(int*)&x
#define __LO(x) *(1 + (int*)&x)


static const double
two54 = 1.80143985094819840000e+16, /* 0x43500000, 0x00000000 */
twom54 = 5.55111512312578270212e-17, /* 0x3C900000, 0x00000000 */
huge = 1.0e+300,
tiny = 1.0e-300;


static inline int __fpclassifyd(f64 x) {
    switch (__HI(x) & 0x7ff00000) {
    case 0x7ff00000:
        if ((__HI(x) & 0x000fffff) || (__LO(x) & 0xffffffff)) {
            return 1;
        } else {
            return 2;
        }
    case 0:
        if ((__HI(x) & 0x000fffff) || (__LO(x) & 0xffffffff)) {
            return 5;
        } else {
            return 3;
        }
    }
    return 4;
}

f64 ldexp(f64 x, int n) {
    int k, hx, lx;
    if (!(__fpclassifyd(x) > 2) || 0.0 == x) {
        return x;
    }
    hx = __HI(x);
    lx = __LO(x);
    k = (hx & 0x7ff00000) >> 20;
    if (k == 0) {
        if ((lx | (hx & 0x7fffffff)) == 0) {
            return x;
        }
        x *= two54;
        hx = __HI(x);
        k = ((hx & 0x7ff00000) >> 20) - 54;
        if (n < -50000) {
            return tiny * x;
        }
    }
    if (k == 0x7ff) {
        return x + x;
    }
    k = k + n;
    if (k > 0x7fe) {
        return huge * copysign(huge, x);
    }
    if (k > 0) {
        __HI(x) = (hx & 0x800fffff) | (k << 20);
        return x;
    }
    if (k <= -54) {
        if (n > 50000) {
            return huge * copysign(huge, x);
        } else {
            return tiny * copysign(tiny, x);
        }
    }
    k += 54;
    __HI(x) = (hx & 0x800fffff) | (k << 20);
    return twom54 * x;
}
