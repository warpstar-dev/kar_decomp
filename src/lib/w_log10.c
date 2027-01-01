#include "types.h"
#include "msl/math.h"

f64 log10(f64 x) {
    return __ieee754_log10(x);
}
