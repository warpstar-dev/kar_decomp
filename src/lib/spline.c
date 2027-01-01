#include "types.h"
#include "sysdolphin/baselib/spline.h"

#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/spline.h"


#define F2_0 2.0f
#define F3_0 3.0f
#define F1_0 1.0f
#define F1_6 (1.0f / 6.0f)
#define F4_0 4.0f
#define F6_0 6.0f
#define F0_0 0.0f
#define FM0_001 -0.001f
#define D0_5 0.5
#define D3_0 3.0
#define F0_125 0.125f
#define F0_5 0.5f
#define F1EM5 0.00001f

static inline float sqrtf(float x)
{
    volatile float y;
    if (x > F0_0) {
        double guess = __frsqrte((double) x);
        guess = D0_5 * guess * (D3_0 - guess * guess * x);
        guess = D0_5 * guess * (D3_0 - guess * guess * x);
        guess = D0_5 * guess * (D3_0 - guess * guess * x);
        y = (float) (x * guess);
        return y;
    }
    return x;
}

f32 splGetHelmite(f32 fterm, f32 time, f32 p0, f32 p1, f32 d0, f32 d1)
{
    f32 _3t2_T2;
    f32 _2t3_T3;
    f32 t3_T2;
    f32 t2_T;
    f32 t2;
    f32 _1_T2;

    _1_T2 = time * time;
    t2 = fterm * fterm;
    t2_T = _1_T2 * fterm;
    t3_T2 = t2 * (_1_T2 * time);
    _2t3_T3 = F2_0 * t3_T2 * fterm;
    _3t2_T2 = F3_0 * _1_T2 * t2;

    return (d1 * (t3_T2 - t2_T)) + ((d0 * (time + ((t3_T2 - t2_T) - t2_T))) +
                                    ((p0 * (F1_0 + (_2t3_T3 - _3t2_T2))) +
                                     (p1 * (-_2t3_T3 + _3t2_T2))));
}

void splGetBSplinePoint(Vec3* p, Vec3* cp, f32 u)
{
    f32 u2 = u * u;
    f32 u3 = u2 * u;
    f32 u_1 = F1_0 - u;
    f32 k1_6 = F1_6;
    f32 b0 = k1_6 * u_1 * u_1 * u_1;
    f32 b1 = k1_6 * (F4_0 + (F3_0 * u3 - F6_0 * u2));
    f32 b2 = k1_6 * (F3_0 * (-u3 + u2 + u) + F1_0);
    f32 b3 = k1_6 * u3;

    p->x = (cp[0].x * b0) + (cp[1].x * b1) + (cp[2].x * b2) + (cp[3].x * b3);
    p->y = (cp[0].y * b0) + (cp[1].y * b1) + (cp[2].y * b2) + (cp[3].y * b3);
    p->z = (cp[0].z * b0) + (cp[1].z * b1) + (cp[2].z * b2) + (cp[3].z * b3);
}

static inline void splGetCardinalPoint(Vec3* p, Vec3* cp, f32 tension, f32 u)
{
    f32 u2 = u * u;
    f32 u3 = u2 * u;
    f32 car0 = tension * (-u3 + F2_0 * u2 - u);
    f32 car1 = ((F2_0 - tension) * u3) + ((tension - F3_0) * u2) + F1_0;
    f32 car2 = ((tension - F2_0) * u3) + ((F3_0 - (F2_0 * tension)) * u2) +
               (tension * u);
    f32 car3 = tension * (u3 - u2);

    p->x = (cp[0].x * car0) + (cp[1].x * car1) + (cp[2].x * car2) +
           (cp[3].x * car3);
    p->y = (cp[0].y * car0) + (cp[1].y * car1) + (cp[2].y * car2) +
           (cp[3].y * car3);
    p->z = (cp[0].z * car0) + (cp[1].z * car1) + (cp[2].z * car2) +
           (cp[3].z * car3);
}

static inline void splGetBezierPoint(Vec3* p, Vec3* cp, f32 u)
{
    f32 u_1 = F1_0 - u;
    f32 u2 = u * u;
    f32 u_12 = u_1 * u_1;
    f32 bez0 = u_12 * u_1;
    f32 bez1 = F3_0 * u * u_12;
    f32 bez2 = F3_0 * u2 * u_1;
    f32 bez3 = u2 * u;

    p->x = (cp[0].x * bez0) + (cp[1].x * bez1) + (cp[2].x * bez2) +
           (cp[3].x * bez3);
    p->y = (cp[0].y * bez0) + (cp[1].y * bez1) + (cp[2].y * bez2) +
           (cp[3].y * bez3);
    p->z = (cp[0].z * bez0) + (cp[1].z * bez1) + (cp[2].z * bez2) +
           (cp[3].z * bez3);
}

void splGetSplinePoint(Vec3* p, HSD_Spline* spline, f32 u)
{
    Vec3* cp;
    s16 idx;
    if (u < F0_0 || u > F1_0) {
        return;
    }

    if (u < F1_0) {
        f32 t = (u * (spline->numcv - 1));
        idx = t;
        t = t - (f32) idx;
        switch (spline->type) {
        case 0:
            cp = &spline->cv[idx];
            p->x = (t * (cp[1].x - cp[0].x)) + cp[0].x;
            p->y = (t * (cp[1].y - cp[0].y)) + cp[0].y;
            p->z = (t * (cp[1].z - cp[0].z)) + cp[0].z;
            return;
        case 1:
            cp = &spline->cv[idx * 3];
            splGetBezierPoint(p, cp, t);
            return;
        case 2:
            cp = &spline->cv[idx];
            splGetBSplinePoint(p, cp, t);
            return;
        case 3: {
            cp = &spline->cv[idx];
            splGetCardinalPoint(p, cp, spline->tension, t);
            return;
        }
        }
    } else {
        idx = spline->numcv - 1;
        switch (spline->type) {
        case 0:
            *p = spline->cv[idx];
            return;
        case 1:
            *p = spline->cv[idx * 3];
            return;
        case 2:
            cp = &spline->cv[idx] - 1;
            splGetBSplinePoint(p, cp, F1_0);
            return;
        case 3:
            cp = &spline->cv[idx];
            *p = cp[1];
            return;
        }
    }
}

static f32 splArcLengthPolynomial(const f32 coeffs[5], f32 t)
{
    f32 t2 = t * t;
    f32 t3 = t2 * t;
    f32 t4 = t3 * t;
    f32 result = (coeffs[0] * t4) + (coeffs[1] * t3) + (coeffs[2] * t2) +
                 (coeffs[3] * t) + coeffs[4];

    if ((result < F0_0) && (result > FM0_001)) {
        result = F0_0;
    }

    return sqrtf(result);
}

f32 splArcLength(const f32* coeffs, f32 start, f32 result)
{
    f32 dx;
    f32 sum;
    f32 t;
    s32 i;

    dx = (result - start) / 8.0F;
    sum = F0_0;
    t = start + dx;
    for (i = 2; i <= 8; ++i) {
        if (!(i & 1)) {
            sum += F4_0 * splArcLengthPolynomial(coeffs, t);
        } else {
            sum += F2_0 * splArcLengthPolynomial(coeffs, t);
        }
        t += dx;
    }
    return dx * (sum + splArcLengthPolynomial(coeffs, start) + splArcLengthPolynomial(coeffs, result)) / F3_0;
}

#define ABS(x) ((x) < 0 ? -(x) : (x))

f32 splArcLengthGetParameter(HSD_Spline* spl, f32 arg1)
{
    s32 idx = 0;
    f32 start = F0_0;
    f32 end = F1_0;
    f32 result;

    if (arg1 <= F0_0) {
        return start;
    }

    if (arg1 >= F1_0) {
        return end;
    }

    while (spl->segLength[idx + 1] < arg1) {
        idx++;
    }

    switch (spl->type) {
    case 0: {
        result = (arg1 - spl->segLength[idx]) /
                 (spl->segLength[idx + 1] - spl->segLength[idx]);
    } break;
    case 1:
    case 2:
    case 3: {
        f32 remaining = spl->totalLength * (arg1 - spl->segLength[idx]);

        while (ABS(start - end) >= F1EM5) {
            f32 simpsons;

            result = (start + end) / 2.0F;
            simpsons = splArcLength(spl->segPoly[idx], start, result);
            if (remaining < (F1EM5 + simpsons)) {
                end = result;
            } else {
                start = result;
                remaining -= simpsons;
            }
        }
    } break;
    }

    return (result + idx) / (spl->numcv - F1_0);
}


void splArcLengthPoint(Vec3* vec3, HSD_Spline* spline, f32 farg0)
{
    splGetSplinePoint(vec3, spline, splArcLengthGetParameter(spline, farg0));
}
