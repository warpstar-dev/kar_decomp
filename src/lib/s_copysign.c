#include "types.h"
#include "msl/math.h"

#define __HI(x) *(int*)&x

f64 copysign(f64 x, f64 y) {
    __HI(x) = (__HI(x) & 0x7fffffff) | (__HI(y) & 0x80000000);
    return x;
}
