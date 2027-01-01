#include "types.h"
#include "msl/math.h"


f64 log(f64 x) {
    return __ieee754_log(x);
}
