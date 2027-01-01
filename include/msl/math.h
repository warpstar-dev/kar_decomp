#ifndef _MSL_MATH_H_
#define _MSL_MATH_H_

/* MSL_C / fdlibm double-precision math (src/lib/fn_<name>.c). */

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

f64 sin(f64 x);
f64 cos(f64 x);
f64 tan(f64 x);
f64 asin(f64 x);
f64 acos(f64 x);
f64 atan(f64 x);
f64 atan2(f64 y, f64 x);
f64 floor(f64 x);
f64 ceil(f64 x);
f64 fmod(f64 x, f64 y);
f64 frexp(f64 x, int* eptr);
f64 modf(f64 x, f64* iptr);
f64 ldexp(f64 x, int n);
f64 exp(f64 x);
f64 log(f64 x);
f64 log10(f64 x);
f64 pow(f64 x, f64 y);
f64 __fabs(f64 x); /* compiler intrinsic */
f64 copysign(f64 x, f64 y);
f32 powf(f32 x, f32 y);
f32 tanf(f32 x);
f32 sinf(f32 x);
f32 cosf(f32 x);
f64 __kernel_sin(f64 x, f64 y, int iy);
f64 __kernel_cos(f64 x, f64 y);
int __ieee754_rem_pio2(f64 x, f64* y);
f64 __ieee754_log(f64 x);
f64 __ieee754_pow(f64 x, f64 y);
double __ieee754_log10(double x);
int __kernel_rem_pio2(f64* x, f64* y, int e0, int nx, int prec, const int* ipio2);
/* e_acos.c / e_asin.c / e_atan2.c / e_exp.c / e_fmod.c, called by their w_ wrappers */
double __ieee754_acos(double x);
double __ieee754_asin(double x);
double __ieee754_atan2(double y, double x);
double __ieee754_exp(double x);
double __ieee754_fmod(double x, double y);
f64 __kernel_tan(f64 x, f64 y, int iy);
#ifndef __cplusplus
f64 fabs(f64 x); /* MSL fabs out of line (math_ppc.c, called by cobj.c); the C++ units keep a local inline fabs */
#endif

#ifdef __cplusplus
}
#endif

#endif
