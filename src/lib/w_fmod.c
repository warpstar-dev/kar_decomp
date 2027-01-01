#include "types.h"
#include "msl/math.h"


f64 fmod(f64 x, f64 y) {
    return __ieee754_fmod(x, y);
}
