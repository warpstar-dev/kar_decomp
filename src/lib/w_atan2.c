#include "types.h"
#include "msl/math.h"


f64 atan2(f64 y, f64 x) {
    return __ieee754_atan2(y, x);
}
