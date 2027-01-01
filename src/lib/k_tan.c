#include "types.h"
#include "msl/math_inline.h"
#define __HI(x) *(int*)&x
#define __LO(x) *(1 + (int*)&x)

const f64 T[] = {
    0.3333333333333341, /* 0x3FD5555555555563 */
    0.13333333333320124, /* 0x3FC111111110FE7A */
    0.05396825397622605, /* 0x3FABA1BA1BB341FE */
    0.021869488294859542, /* 0x3F9664F48406D637 */
    0.0088632398235993, /* 0x3F8226E3E96E8493 */
    0.0035920791075913124, /* 0x3F6D6D22C9560328 */
    0.0014562094543252903, /* 0x3F57DBC8FEE08315 */
    0.0005880412408202641, /* 0x3F4344D8F2F26501 */
    0.0002464631348184699, /* 0x3F3026F71A8D1068 */
    7.817944429395571e-05, /* 0x3F147E88A03792A6 */
    7.140724913826082e-05, /* 0x3F12B80F32F0A7E9 */
    -1.8558637485527546e-05, /* 0xBEF375CBDB605373 */
    2.590730518636337e-05, /* 0x3EFB2A7074BF7AD4 */
};

static const double
one    =  1.00000000000000000000e+00, /* 0x3FF00000, 0x00000000 */
mone   = -1.00000000000000000000e+00, /* 0xBFF00000, 0x00000000 */
pio4   =  7.85398163397448278999e-01, /* 0x3FE921FB, 0x54442D18 */
pio4lo =  3.06161699786838301793e-17, /* 0x3C81A626, 0x33145C07 */
zero   =  0.0,
two    =  2.0;

f64 __kernel_tan(f64 x, f64 y, int iy) {
    f64 z, r, v, w, s;
    int ix, hx;
    hx = __HI(x);
    ix = hx & 0x7fffffff;
    if (ix < 0x3e300000) {
        if ((int)x == 0) {
            if (((ix | __LO(x)) | (iy + 1)) == 0) {
                return one / fabs(x);
            } else {
                return (iy == 1) ? x : mone / x;
            }
        }
    }
    if (ix >= 0x3FE59428) {
        if (hx < 0) {
            x = -x;
            y = -y;
        }
        z = pio4 - x;
        w = pio4lo - y;
        x = z + w;
        y = zero;
    }
    z = x * x;
    w = z * z;
    r = T[1] + w * (T[3] + w * (T[5] + w * (T[7] + w * (T[9] + w * T[11]))));
    v = z * (T[2] + w * (T[4] + w * (T[6] + w * (T[8] + w * (T[10] + w * T[12])))));
    s = z * x;
    r = y + z * (s * (r + v) + y);
    r += T[0] * s;
    w = x + r;
    if (ix >= 0x3FE59428) {
        v = (f64)iy;
        return (f64)(1 - ((hx >> 30) & 2)) * (v - two * (x - (w * w / (w + v) - r)));
    }
    if (iy == 1) {
        return w;
    } else {
        f64 a, t;
        z = w;
        __LO(z) = 0;
        v = r - (z - x);
        t = a = mone / w;
        __LO(t) = 0;
        s = one + t * z;
        return t + a * (s + t * v);
    }
}
