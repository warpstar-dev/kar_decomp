#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "msl/math.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/spline.h"
#include "game/lbspline.h"

/* HSD spline helpers (sysdolphin spline.c tail): arc-length search/projection and
 * per-segment arc-length polynomial coefficients. */

/* Segment tangents of the three curve types, the derivative counterparts of the point blends (spline.c's
 * spl_GetBezierPoint / splGetCardinalPoint / spl_GetCardinalBlend). Plain statics: compiled where they are defined, so
 * their literals open the .sdata2 pool (-3, 4, 1, 3, 2, 0.5 ahead of splArcLengthTangent's 0.0f); auto-inlined into
 * splArcLengthTangent, the unreferenced copies stripped by mwld. */
static void tensionTangent(Vec3* p, Vec3* cp, f32 tension, f32 t)
{
    f32 t2c;
    f32 c0b;
    f32 c1b;
    f32 c2b;
    f32 c3b;

    t2c = t * t;
    c0b = tension * ((-3.0f * t2c + 4.0f * t) - 1.0f);
    c1b = 3.0f * (2.0f - tension) * t2c + (tension - 3.0f) * 2.0f * t;
    c2b = tension + (3.0f * (tension - 2.0f) * t2c + 2.0f * (3.0f - 2.0f * tension) * t);
    c3b = (3.0f * t2c - 2.0f * t) * tension;
    p->x = cp[0].x * c0b + cp[1].x * c1b + cp[2].x * c2b + cp[3].x * c3b;
    p->y = cp[0].y * c0b + cp[1].y * c1b + cp[2].y * c2b + cp[3].y * c3b;
    p->z = cp[0].z * c0b + cp[1].z * c1b + cp[2].z * c2b + cp[3].z * c3b;
}

static void cardinalTangent(Vec3* p, Vec3* cp, f32 t)
{
    f32 h;
    f32 t2b;
    f32 omt;
    f32 c0a;
    f32 c1a;
    f32 c2a;
    f32 c3a;

    h = 0.5f;
    t2b = t * t;
    omt = 1.0f - t;
    c0a = omt * (-h * omt);
    c1a = (3.0f * t2b - 4.0f * t) * h;
    c2a = h * (1.0f + (-3.0f * t2b + 2.0f * t));
    c3a = h * t2b;
    p->x = cp[0].x * c0a + cp[1].x * c1a + cp[2].x * c2a + cp[3].x * c3a;
    p->y = cp[0].y * c0a + cp[1].y * c1a + cp[2].y * c2a + cp[3].y * c3a;
    p->z = cp[0].z * c0a + cp[1].z * c1a + cp[2].z * c2a + cp[3].z * c3a;
}

static void bezierTangent(Vec3* p, Vec3* cp, f32 t)
{
    f32 tm1;
    f32 t2a;
    f32 c0a;
    f32 c1a;

    tm1 = t - 1.0f;
    c0a = -3.0f * tm1 * tm1;
    c1a = 3.0f * ((1.0f - 4.0f * t) + 3.0f * (t * t));
    t2a = 3.0f * (t * t);
    p->x = cp[0].x * c0a + cp[1].x * c1a + cp[2].x * (3.0f * (2.0f * t - t2a)) + cp[3].x * t2a;
    p->y = cp[0].y * c0a + cp[1].y * c1a + cp[2].y * (3.0f * (2.0f * t - t2a)) + cp[3].y * t2a;
    p->z = cp[0].z * c0a + cp[1].z * c1a + cp[2].z * (3.0f * (2.0f * t - t2a)) + cp[3].z * t2a;
}

void splArcLengthTangent(Vec3* p, HSD_Spline* spline, f32 u)
{
    f32 t;
    f32 s;
    s16 idx;
    Vec3* cp;

    if (u < 0.0f || u > 1.0f) {
        return;
    }
    {
        t = splArcLengthGetParameter(spline, u);
        s = t;
        t = t * (spline->numcv - 1);
        idx = t;
        t -= idx;
        switch (spline->type) {
        case 0:
            if (1.0f == s) {
                idx--;
            }
            cp = &spline->cv[idx];
            p->x = cp[1].x - cp[0].x;
            p->y = cp[1].y - cp[0].y;
            p->z = cp[1].z - cp[0].z;
            break;
        case 1:
            bezierTangent(p, &spline->cv[idx * 3], t);
            break;
        case 2:
            cardinalTangent(p, &spline->cv[idx], t);
            break;
        case 3:
            tensionTangent(p, &spline->cv[idx], spline->tension, t);
            break;
        }
    }
}

/* splArcLengthSquareDistance */
f32 splArcLengthSquareDistance(HSD_Spline* spl, Vec3* p, f32 u) {
    Vec3 v;

    splArcLengthPoint(&v, spl, u);
    return PSVECSquareDistance(p, &v);
}

/* splArcLengthRefineNearest */
static f32 splArcLengthRefineNearest(HSD_Spline* spl, Vec3* target, s32 loop, f32 t, f32 step)
{
    Vec3 p;
    Vec3 q;
    f32 tt[2];
    f32 dist[2];
    f32 d;
    f32 best;

    if (step > 2e-5) {
        d = 0.5f * step;
        tt[0] = t + d;
        tt[1] = t - d;
        if (loop) {
            if (t < 0.0f) {
                t += 1.0f;
            } else if (t > 1.0f) {
                t -= 1.0f;
            }
            if (tt[0] < 0.0f) {
                tt[0] += 1.0f;
            } else if (tt[0] > 1.0f) {
                tt[0] -= 1.0f;
            }
            if (tt[1] < 0.0f) {
                tt[1] += 1.0f;
            } else if (tt[1] > 1.0f) {
                tt[1] -= 1.0f;
            }
        } else {
            if (t < 0.0f) {
                t = 0.0f;
            } else if (t > 1.0f) {
                t = 1.0f;
            }
            if (tt[0] < 0.0f) {
                tt[0] = 0.0f;
            } else if (tt[0] > 1.0f) {
                tt[0] = 1.0f;
            }
            if (tt[1] < 0.0f) {
                tt[1] = 0.0f;
            } else if (tt[1] > 1.0f) {
                tt[1] = 1.0f;
            }
        }
        splArcLengthPoint(&p, spl, t);
        best = PSVECSquareDistance(target, &p);
        {
            f32* pt = tt;
            int j;
            for (j = 0; j < 2; j++) {
                splArcLengthPoint(&q, spl, *pt);
                dist[j] = PSVECSquareDistance(target, &q);
                pt++;
            }
        }
        if (best > dist[0]) {
            t = tt[0];
            best = dist[0];
        }
        if (best > dist[1]) {
            t = tt[1];
        }
        t = splArcLengthRefineNearest(spl, target, loop, t, d);
    }
    return t;
}

/* splArcLengthNearestInSegment */
static inline f32 proj(Vec3* a, Vec3* b, Vec3* p)
{
    Vec3 d;
    Vec3 v;
    f32 len2;
    f32 r;
    d.x = b->x - a->x;
    d.y = b->y - a->y;
    d.z = b->z - a->z;
    v.x = p->x - a->x;
    v.y = p->y - a->y;
    v.z = p->z - a->z;
    len2 = d.x * d.x + d.y * d.y + d.z * d.z;
    r = 0.0f;
    if (r == len2) {
        return r;
    }
    return (d.x * v.x + d.y * v.y + d.z * v.z) / len2;
}
static inline f32 wrap(f32 t, s32 loop)
{
    f32 r = t;
    if (t > 1.0f) {
        if (loop) {
            r = t - (f32)floor(t);
        } else {
            r = 1.0f;
        }
    } else if (t < 0.0f) {
        if (loop) {
            r = t - (f32)floor(t);
        } else {
            r = 0.0f;
        }
    }
    return r;
}

static f32 splArcLengthNearestInSegment(HSD_Spline* spl, Vec3* target, s32 idx, s32 loop, Vec3* out)
{
    Vec3 p1;
    Vec3 p0;
    Vec3 p2;
    Vec3 pm;
    Vec3 pa;
    Vec3 pb;
    f32 t0;
    f32 t1 = spl->segLength[idx];
    f32 t2;
    f32 ta;
    f32 tb;
    f32 tc;
    f32 da;
    f32 dm;
    f32 db;
    f32 res;
    f32 best;

    if (idx == 0) {
        t0 = spl->segLength[0];
        t1 = 0.002 + t0;
    } else {
        t0 = spl->segLength[idx - 1];
    }
    if (idx >= spl->numcv - 1) {
        t2 = spl->segLength[spl->numcv - 1];
        t1 = t2 - 0.002;
    } else {
        t2 = spl->segLength[idx + 1];
    }
    splArcLengthPoint(&p0, spl, t0);
    splArcLengthPoint(&p1, spl, t1);
    splArcLengthPoint(&p2, spl, t2);
    ta = t0 + (t1 - t0) * proj(&p0, &p1, target);
    tb = t1 + (t2 - t1) * proj(&p1, &p2, target);
    if (ta > 1.0f) {
        if (loop) {
            ta -= (f32)floor(ta);
        } else {
            ta = 1.0f;
        }
    } else if (ta < 0.0f) {
        if (loop) {
            ta -= (f32)floor(ta);
        } else {
            ta = 0.0f;
        }
    }
    tc = wrap(tb, loop);
    splArcLengthPoint(&pa, spl, ta);
    splArcLengthPoint(&pb, spl, tc);
    splArcLengthPoint(&pm, spl, t1);
    da = PSVECSquareDistance(&pa, target);
    dm = PSVECSquareDistance(&pm, target);
    db = PSVECSquareDistance(&pb, target);
    if (da < db) {
        res = ta;
        best = da;
        if (out != NULL) {
            *out = pa;
        }
    } else {
        res = tc;
        best = db;
        if (out != NULL) {
            *out = pb;
        }
    }
    if (dm < best) {
        res = t1;
        if (out != NULL) {
            *out = pm;
        }
    }
    return splArcLengthRefineNearest(spl, target, loop, res, 0.02f);
}

/* splGetCtPoint */
void splGetCtPoint(HSD_Spline* spline, s32 i, Vec3* out) {
    switch (spline->type) {
    case 0:
        *out = spline->cv[i];
        break;
    case 1:
        *out = spline->cv[i * 3];
        break;
    case 2:
    case 3:
        *out = spline->cv[i + 1];
        break;
    }
}

/* splArcLengthNearestParameter */
static inline f32 vecLenSq(Vec3* a) { return a->x * a->x + a->y * a->y + a->z * a->z; }
static inline s32 findNearest(HSD_Spline* spl, Vec3* pos)
{
    s32 i;
    s32 n;
    s32 idx;
    Vec3 v;
    f32 best;
    f32 dist;

    best = 1000000.0f;
    n = spl->numcv;
    idx = -1;
    for (i = 0; i < n; i++) {
        switch (spl->type) {
        case 0:
            v = spl->cv[i];
            break;
        case 1:
            v = spl->cv[i * 3];
            break;
        case 2:
        case 3:
            v = spl->cv[i + 1];
            break;
        }
        dist = PSVECDistance(pos, &v);
        if (dist < best) {
            best = dist;
            idx = i;
        }
    }
    return idx;
}

/* the nearest point of a linear spline: its parameter, the point in out */
static inline f32 nearestLinear(HSD_Spline* spl, Vec3* pos, Vec3* out)
{
    f32 t0;
    f32 dist;
    f32 len2;
    f32 t1;
    f32 u;
    f32 bestT;
    s32 i;
    f32 best;
    Vec3 p0;
    Vec3 p1;
    Vec3 d;
    Vec3 e;
    Vec3 q;

    t0 = spl->segLength[0];
    splArcLengthPoint(&p0, spl, t0);
    best = -1.0f;
    for (i = 1; i < spl->numcv; i++) {
        t1 = spl->segLength[i];
        splArcLengthPoint(&p1, spl, t1);
        d.x = p1.x - p0.x;
        d.y = p1.y - p0.y;
        d.z = p1.z - p0.z;
        e.x = pos->x - p0.x;
        e.y = pos->y - p0.y;
        e.z = pos->z - p0.z;
        len2 = vecLenSq(&d);
        if (0.0f == len2) {
            u = 0.0f;
        } else {
            u = (d.x * e.x + d.y * e.y + d.z * e.z) / len2;
        }
        if (u > 1.0f) {
            u = 1.0f;
        } else if (u < 0.0f) {
            u = 0.0f;
        }
        t0 = u * (t1 - t0) + t0;
        if (t0 > 1.0f) {
            t0 = 1.0f;
        } else if (t0 < 0.0f) {
            t0 = 0.0f;
        }
        splArcLengthPoint(&q, spl, t0);
        dist = PSVECSquareDistance(&q, pos);
        if (-1.0f == best || dist < best) {
            bestT = t0;
            best = dist;
            if (out != NULL) {
                *out = q;
            }
        }
        t0 = t1;
        p0 = p1;
    }
    return bestT;
}

f32 splArcLengthNearestParameter(HSD_Spline* spl, Vec3* pos, s32 loop)
{
    s32 idx;

    if (spl->type == 0) {
        return nearestLinear(spl, pos, NULL);
    }
    idx = findNearest(spl, pos);
    if (idx != -1) {
        return splArcLengthNearestInSegment(spl, pos, idx, loop, 0);
    }
    return -1.0f;
}

f32 splArcLengthNearestPoint(HSD_Spline* spl, Vec3* pt, Vec3* out, s32 arg)
{
    s32 idx;

    if (spl->type == 0) {
        return nearestLinear(spl, pt, out);
    }
    idx = findNearest(spl, pt);
    if (idx != -1) {
        return splArcLengthNearestInSegment(spl, pt, idx, arg, out);
    }
    return -1.0f;
}

/* splArcLengthForwardDistance */
f32 splArcLengthForwardDistance(HSD_Spline* spl, s32 loop, f32 a, f32 b) {
    if (loop != 0) {
        if (a > b) {
            b += 1.0f;
        }
        return spl->totalLength * (b - a);
    }
    if (a <= b) {
        return spl->totalLength * (b - a);
    }
    return -1.0f;
}

/* splArcLengthDistance */
f32 splArcLengthDistance(HSD_Spline* spl, s32 loop, f32 a, f32 b) {
    f32 d;
    if (loop != 0) {
        d = b - a;
        if (d < 0.0f) {
            d = -d;
        }
        if (d > 0.5f) {
            d = 1.0f - d;
        }
        return spl->totalLength * d;
    }
    d = b - a;
    if (d < 0.0f) {
        d = -d;
    }
    return spl->totalLength * d;
}

/* splArcLengthAdvance */
f32 splArcLengthAdvance(HSD_Spline* spl, s32 loop, s32 arg2, f32 a, f32 b) {
    f32 r;
    f32 t = a + b / spl->totalLength;
    if (arg2 != 0) {
        r = t;
        if (t > 1.0f) {
            if (loop != 0) {
                r = t - (f32)floor(t);
            } else {
                r = 1.0f;
            }
        } else if (t < 0.0f) {
            if (loop != 0) {
                r = t - (f32)floor(t);
            } else {
                r = 0.0f;
            }
        }
        return r;
    }
    return t;
}

/* splCalcSegPoly */
void splCalcSegPoly(f32* coeffs, HSD_Spline* spl, s32 idx)
{
    Vec3* cv;
    f32 ax, bx, cx;
    f32 ay, by, cy;
    f32 az, bz, cz;

    switch (spl->type) {
    case 0:
        HSD_ASSERTSTR("lbspline.c", 0x39C, 0, "0");
        break;
    case 1:
        cv = &spl->cv[idx * 3];
        ax = -cv[0].x + 3.0f * (cv[1].x - cv[2].x) + cv[3].x;
        bx = 3.0f * (cv[0].x + cv[2].x) - 6.0f * cv[1].x;
        cx = 3.0f * (-cv[0].x + cv[1].x);
        ay = -cv[0].y + 3.0f * (cv[1].y - cv[2].y) + cv[3].y;
        by = 3.0f * (cv[0].y + cv[2].y) - 6.0f * cv[1].y;
        cy = 3.0f * (-cv[0].y + cv[1].y);
        az = -cv[0].z + 3.0f * (cv[1].z - cv[2].z) + cv[3].z;
        bz = 3.0f * (cv[0].z + cv[2].z) - 6.0f * cv[1].z;
        cz = 3.0f * (-cv[0].z + cv[1].z);
        break;
    case 2:
        cv = &spl->cv[idx];
        ax = (1.0f/6.0f) * (-cv[0].x + 3.0f * (cv[1].x - cv[2].x) + cv[3].x);
        bx = 0.5f * (cv[0].x - 2.0f * cv[1].x + cv[2].x);
        cx = 0.5f * (-cv[0].x + cv[2].x);
        ay = (1.0f/6.0f) * (-cv[0].y + 3.0f * (cv[1].y - cv[2].y) + cv[3].y);
        by = 0.5f * (cv[0].y - 2.0f * cv[1].y + cv[2].y);
        cy = 0.5f * (-cv[0].y + cv[2].y);
        az = (1.0f/6.0f) * (-cv[0].z + 3.0f * (cv[1].z - cv[2].z) + cv[3].z);
        bz = 0.5f * (cv[0].z - 2.0f * cv[1].z + cv[2].z);
        cz = 0.5f * (-cv[0].z + cv[2].z);
        break;
    case 3: {
        f32 t = spl->tension;
        cv = &spl->cv[idx];
        ax = t * (cv[3].x - cv[0].x) + (2.0f - t) * (cv[1].x - cv[2].x);
        bx = 2.0f * t * cv[0].x + (t - 3.0f) * cv[1].x + (3.0f - 2.0f * t) * cv[2].x - t * cv[3].x;
        cx = t * (cv[2].x - cv[0].x);
        ay = t * (cv[3].y - cv[0].y) + (2.0f - t) * (cv[1].y - cv[2].y);
        by = 2.0f * t * cv[0].y + (t - 3.0f) * cv[1].y + (3.0f - 2.0f * t) * cv[2].y - t * cv[3].y;
        cy = t * (cv[2].y - cv[0].y);
        az = t * (cv[3].z - cv[0].z) + (2.0f - t) * (cv[1].z - cv[2].z);
        bz = 2.0f * t * cv[0].z + (t - 3.0f) * cv[1].z + (3.0f - 2.0f * t) * cv[2].z - t * cv[3].z;
        cz = t * (cv[2].z - cv[0].z);
        break;
    }
    default:
        HSD_ASSERTSTR("lbspline.c", 0x3D2, 0, "0");
        break;
    }
    coeffs[0] = 9.0f * (ax * ax + ay * ay + az * az);
    coeffs[1] = 12.0f * (ax * bx + ay * by + az * bz);
    coeffs[2] = 6.0f * (ax * cx + ay * cy + az * cz) + 4.0f * (bx * bx + by * by + bz * bz);
    coeffs[3] = 4.0f * (bx * cx + by * cy + bz * cz);
    coeffs[4] = cx * cx + cy * cy + cz * cz;
}

static inline s32 numPoints(HSD_Spline* sp) {
    switch (sp->type) {
    case 0:
        return sp->numcv;
    case 1:
        return sp->numcv * 3 - 2;
    case 2:
    case 3:
        return sp->numcv + 2;
    default:
        return 0;
    }
}

static inline void initSegs(HSD_Spline* sp) {
    s32 i;
    switch (sp->type) {
    case 0:
        break;
    case 1:
    case 2:
    case 3:
        for (i = 0; i < sp->numcv - 1; i++) {
            splCalcSegPoly(sp->segPoly[i], sp, i);
        }
        break;
    }
}

void splScale(HSD_Spline* sp, f32 scale) {
    s32 i;

    for (i = 0; i < numPoints(sp); i++) {
        Vec3* v = &sp->cv[i];
        v->x *= scale;
        v->y *= scale;
        v->z *= scale;
    }
    sp->totalLength *= scale;
    initSegs(sp);
}
