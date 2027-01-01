#include "types.h"

#include "msl/math.h"

f64 pow(f64 x, f64 y) {
    return __ieee754_pow(x, y);
}
