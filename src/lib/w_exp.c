#include "types.h"
#include "msl/math.h"


f64 exp(f64 x) {
    return __ieee754_exp(x);
}
