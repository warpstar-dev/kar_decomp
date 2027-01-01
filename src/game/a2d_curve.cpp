#include "types.h"
#include "game/fl_jobj.h"
#include "game/a2d_bginfo.h"
#include "game/a2d_hermitcurve.h"

extern "C" f32 LinearCurveCP_Lerp(const LinearCurveCP* a, const LinearCurveCP* b, f32 x)
{
    f32 a0 = a->x;
    return FL_Lerp(a->y, b->y, (x - a0) / (b->x - a0));
}

f32 HermitCurveCP_Eval(const HermitCurveCP* a, const HermitCurveCP* b, f32 t)
{
    f32 y;
    f32 x;
    x = b->z * (b->x - a->x);
    y = a->z * (b->x - a->x);
    return FL_Hermite((t - a->x) / (b->x - a->x), &a->y, &y, &b->y, &x);
}

/* the slope of the Hermite curve through (p0, d0) and (p1, d1) at s = 0..1; u is 1 / the segment's length */
static inline f32 hermiteSlope(f32 u, f32 s, f32 p0, f32 p1, f32 d0, f32 d1)
{
    f32 k1 = 3.0f * s - 2.0f;
    f32 k0 = (3.0f * s - 4.0f) * s + 1.0f;
    return u * (s * (p0 * (6.0f * s - 6.0f))) + (u * (s * (p1 * (-6.0f * s + 6.0f)))) + d0 * k0 + s * (d1 * k1);
}

f32 HermitCurveCP_EvalSlope(const HermitCurveCP* a, const HermitCurveCP* b, f32 t)
{
    f32 d;
    f32 n;
    n = t - a->x;
    return hermiteSlope(1.0f / (d = b->x - a->x), n * (1.0f / d), a->y, b->y, a->z, b->z);
}

f32 FL_Hermite(f32 t, const f32* p0, const f32* m0, const f32* p1, const f32* m1)
{
    f32 s = t - 1.0f;
    f32 s2 = s * s;
    f32 v = 2.0f * t;
    f32 onev = 1.0f + v;
    return *p0 * (onev * s2) + *p1 * ((3.0f - v) * (t * t)) + *m0 * (t * s2) + *m1 * (s * t * t);
}
