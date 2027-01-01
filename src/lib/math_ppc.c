#include "types.h"
#include "msl/math.h"

f64 fabs(f64 x) {
    return __fabs(x);
}

f32 sqrtf(f32 x) {
    volatile f32 y;
    if (x > 0.0f) {
        f64 guess = __frsqrte((f64)x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        y = (f32)(x * guess);
        return y;
    }
    return x;
}

f32 powf(f32 x, f32 y) {
    return pow(x, y);
}


f32 tanf(f32 x) {
    return tan(x);
}

f32 sinf(f32 x) {
    return sin(x);
}

f32 cosf(f32 x) {
    return cos(x);
}
