#include "types.h"
#include "msl/float.h"
#include "msl/math.h"

#define __HI(x) *(int*)&x
#define __LO(x) *(1 + (int*)&x)

#define zero 0.0
static const double pi = 3.14159265358979311600e+00;
static const double pio2_hi = 1.57079632679489655800e+00;
static const double pio2_lo = 6.12323399573676603587e-17;
static const double pS0 = 1.66666666666666657415e-01;
static const double pS1 = -3.25565818622400915405e-01;
static const double pS2 = 2.01212532134862925881e-01;
static const double pS3 = -4.00555345006794114027e-02;
static const double pS4 = 7.91534994289814532176e-04;
static const double pS5 = 3.47933107596021167570e-05;
#define one 1.0
static const double qS1 = -2.40339491173441421878e+00;
static const double qS2 = 2.02094576023350569471e+00;
static const double qS3 = -6.88283971605453293030e-01;
static const double qS4 = 7.70381505559019352791e-02;
#define half 0.5
#define three 3.0
#define two 2.0

static inline double sqrt(double x)
{
    if (x > zero) {
        double guess = __frsqrte(x);
        guess = half * guess * (three - guess * guess * x);
        guess = half * guess * (three - guess * guess * x);
        guess = half * guess * (three - guess * guess * x);
        guess = half * guess * (three - guess * guess * x);
        return x * guess;
    } else if (x == 0) {
        return 0;
    } else if (x) {
        return NAN;
    }
    return INFINITY;
}

double __ieee754_acos(double x)
{
    double z, p, q, r, w, s, c, df;
    int hx, ix;
    hx = __HI(x);
    ix = hx & 0x7fffffff;
    if (ix >= 0x3ff00000) {
        if (((ix - 0x3ff00000) | __LO(x)) == 0) {
            if (hx > 0)
                return 0.0;
            else
                return pi + 2.0 * pio2_lo;
        }
        return NAN;
    }
    if (ix < 0x3fe00000) {
        if (ix <= 0x3c600000)
            return pio2_hi + pio2_lo;
        z = x * x;
        p = z * (pS0 + z * (pS1 + z * (pS2 + z * (pS3 + z * (pS4 + pS5 * z)))));
        q = one + z * (qS1 + z * (qS2 + z * (qS3 + qS4 * z)));
        r = p / q;
        return pio2_hi - (x - (pio2_lo - x * r));
    } else if (hx < 0) {
        z = half * (one + x);
        p = z * (pS0 + z * (pS1 + z * (pS2 + z * (pS3 + z * (pS4 + pS5 * z)))));
        q = one + z * (qS1 + z * (qS2 + z * (qS3 + qS4 * z)));
        s = sqrt(z);
        r = p / q;
        w = r * s - pio2_lo;
        return pi - two * (s + w);
    } else {
        z = half * (one - x);
        s = sqrt(z);
        df = s;
        __LO(df) = 0;
        c = (z - df * df) / (s + df);
        p = z * (pS0 + z * (pS1 + z * (pS2 + z * (pS3 + z * (pS4 + pS5 * z)))));
        q = one + z * (qS1 + z * (qS2 + z * (qS3 + qS4 * z)));
        r = p / q;
        w = r * s + c;
        return two * (df + w);
    }
}
