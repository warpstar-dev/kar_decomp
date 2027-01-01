#include "types.h"
#include "dolphin/mtx.h"
#include "game/lbvector.h"
#include "game/mpcoll.h"
#include "game/mplib.h"
#include "game/vecinline.h"

s32 mpSolveRayPlane(Vec3* a, Vec3* b, Vec3* c, Vec3* d, f32* out) {
    f32 num = d->x * (a->x - c->x) + d->y * (a->y - c->y) + d->z * (a->z - c->z);
    f32 den = d->x * b->x + d->y * b->y + d->z * b->z;
    if (den == 0.0f) { *out = 0.0f; return 0; }
    *out = -(num / den);
    return 1;
}

f32 mpPlaneDistanceMinusRadius(Vec3* a, Vec3* b, Vec3* n, f32 d)
{
    Vec3 v;
    v.x = a->x - b->x;
    v.y = a->y - b->y;
    v.z = a->z - b->z;
    return v.x * n->x + v.y * n->y + v.z * n->z - d;
}

static f32 newtonSqrtf(f32 x)
{
    volatile f32 y;
    if (x > 0.0f) {
        f64 guess = __frsqrte((f64) x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        y = (f32) (x * guess);
        return y;
    }
    return x;
}

/* The quadratic solve of mpSolveSweptSphereVsPoint / mpSolveSweptSphereVsEdge, a plain static compiled here: the
 * original pools its 1e-5 / 4.0f / 2.0f before the callers' own constants; -inline auto expands it into both. */
static s32 solveQuadratic(f64 fa, f32 a, f32 b, f32 c, f32* t0, f32* t1)
{
    s32 ok;
    f32 disc;
    f32 two = 2.0f;
    if (fa < 1e-5f) {
        ok = 0;
    } else {
        { f32 t = 4.0f * a; disc = t * c; }
        disc = b * b - disc;
        if (disc < 0.0f) {
            ok = 0;
        } else {
            disc = newtonSqrtf(disc);
            ok = 1;
            *t0 = (-b - disc) / (a * two);
            *t1 = (-b + disc) / (a * two);
        }
    }
    return ok;
}

s32 mpSolveSweptSphereVsPoint(Vec3* p0, Vec3* p1, Vec3* d, f32* out, f32 h, f32 r0, f32 r1)
{
    f64 fa;
    f32 t0, t1;
    s32 ok;
    f32 disc;
    f32 a;
    f32 b;
    f32 c;
    Vec3 v;
    f32 k;
    s32 small;
    v.x = p1->x - p0->x;
    v.y = p1->y - p0->y;
    v.z = p1->z - p0->z;
    k = r0 - r1;
    a = (d->x * d->x + d->y * d->y + d->z * d->z) - k * k;
    fa = __fabs(a);
    b = 2.0f * (v.x * d->x + v.y * d->y + v.z * d->z + r0 * k);
    c = (v.x * v.x + v.y * v.y + v.z * v.z) - r0 * r0;
    ok = solveQuadratic(fa, a, b, c, &t0, &t1);
    if (!ok) {
        return 0;
    }
    if (r0 == r1) {
        f32 y0 = h * t0;
        f32 y1 = h * t1;
        if (mpInRayRange(y0, h)) {
            if (t0 < t1 || !mpInRayRange(y1, h)) {
                *out = t0;
            } else {
                *out = t1;
            }
        } else if (mpInRayRange(y1, h)) {
            *out = t1;
        } else {
            return 0;
        }
    } else {
        if (mpInRayRange(t0, 1.0f)) {
            if (t0 < t1 || !mpInRayRange(t1, 1.0f)) {
                *out = t0;
            } else {
                *out = t1;
            }
        } else if (mpInRayRange(t1, 1.0f)) {
            *out = t1;
        } else {
            return 0;
        }
    }
    return 1;
}

s32 mpSolveSweptSphereVsEdge(Vec3* p, Vec3* n, Vec3* c0, Vec3* d, f32* out, f32* out2, f32 h, f32 r0, f32 r1)
{
    f64 fa;
    s32 ok;
    f32 disc;
    f32 c;
    f32 wd;
    f32 ww;
    f32 k;
    f32 t0;
    Vec3 w;
    f32 dn;
    f32 t1;
    f32 wn;
    f32 dd;
    f32 nn;
    f32 a;
    f32 b;
    w.x = p->x - c0->x;
    w.y = p->y - c0->y;
    w.z = p->z - c0->z;
    k = r0 - r1;
    dd = d->x * d->x + d->y * d->y + d->z * d->z;
    ww = w.x * w.x + w.y * w.y + w.z * w.z;
    wd = w.x * d->x + w.y * d->y + w.z * d->z;
    wn = vlInner(&w, n);
    dn = vlInner(d, n);
    nn = n->x * n->x + n->y * n->y + n->z * n->z;
    a = 4.0f * (dn * dn + nn * (-dd + k * k));
    b = 8.0f * (dn * -wn + nn * (wd - r0 * k));
    fa = __fabs(a);
    c = 4.0f * (wn * wn + nn * (-ww + r0 * r0));
    ok = solveQuadratic(fa, a, b, c, &t0, &t1);
    if (!ok) {
        return 0;
    }
    if (r0 == r1) {
        f32 y0 = h * t0;
        f32 y1 = h * t1;
        if (mpInRayRange(y0, h)) {
            if (t0 < t1 || !mpInRayRange(y1, h)) {
                *out = t0;
            } else {
                *out = t1;
            }
        } else if (mpInRayRange(y1, h)) {
            *out = t1;
        } else {
            return 0;
        }
    } else {
        if (mpInRayRange(t0, 1.0f)) {
            if (t0 < t1 || !mpInRayRange(t1, 1.0f)) {
                *out = t0;
            } else {
                *out = t1;
            }
        } else if (mpInRayRange(t1, 1.0f)) {
            *out = t1;
        } else {
            return 0;
        }
    }
    {
        Vec3 q;
        vecScaleAdd(&q, d, *out, c0);
        q.x = p->x - q.x;
        q.y = p->y - q.y;
        q.z = p->z - q.z;
        *out2 = -vlInner(&q, n) / nn;
    }
    return 1;
}

void mpBuildBasisMtx(Vec3* a, Vec3* b, Vec3* c, f32 (*m)[4])
{
    Vec3 t;
    lbvector_CrossNormalize(c, b, &t);
    m[0][0] = t.x;
    m[1][0] = t.y;
    m[2][0] = t.z;
    m[0][1] = c->x;
    m[1][1] = c->y;
    m[2][1] = c->z;
    m[0][2] = b->x;
    m[1][2] = b->y;
    m[2][2] = b->z;
    m[0][3] = a->x;
    m[1][3] = a->y;
    m[2][3] = a->z;
}

static inline void cross(Vec3* a, Vec3* b, Vec3* c, Vec3* out)
{
    Vec3 u; Vec3 v; Vec3 t;
    v.x = b->x - a->x; v.y = b->y - a->y; v.z = b->z - a->z; u.x = c->x - a->x; u.y = c->y - a->y; u.z = c->z - a->z;
    t.x = u.y * v.z - u.z * v.y;
    t.y = u.z * v.x - u.x * v.z;
    t.z = u.x * v.y - u.y * v.x;
    *out = t;
}

static inline s32 normalize(Vec3* v, Vec3* out)
{
    if (PSVECMag(v) < 1e-5f) {
        out->z = out->y = out->x = 0.0f;
        return 0;
    }
    lbvector_NormalizeWithAxisFallback(v, out);
    return 1;
}

s32 mpCalcTriangleNormal(Vec3* a, Vec3* b, Vec3* c, Vec3* out)
{
    cross(a, b, c, out);
    return normalize(out, out);
}

s32 mpTryNormalize(Vec3* v, Vec3* out)
{
    if (PSVECMag(v) < 1e-5f) {
        out->z = out->y = out->x = 0.0f;
        return 0;
    }
    lbvector_NormalizeWithAxisFallback(v, out);
    return 1;
}

static inline void copyYZ(Vec2* pts, Vec3* v, s32 count) { s32 i; for (i = 0; i < count; i++) { pts[i].x = v[i].y; pts[i].y = v[i].z; } }
static inline s32 __ir1(s32 v) { return v; }
s32 mpIsPointInPolygon(Vec3* v, Vec3* n, Vec3* p, s32 count)
{
    Vec2 pts[5];
    f32 ax;
    f32 ay;
    f32 az;
    f32 px;
    f32 py;
    s32 i;

    ax = __fabs(n->x);
    ay = __fabs(n->y);
    az = __fabs(n->z);
    if (ax > ay) {
        if (ax > az) {
            copyYZ(pts, v, count);
            px = p->y;
            py = p->z;
        } else {
            for (i = 0; i < count; i++) {
                pts[i].x = v[i].x;
                pts[i].y = v[i].y;
            }
            px = p->x;
            py = p->y;
        }
    } else if (ay > az) {
        for (i = 0; i < count; i++) {
            pts[i].x = v[i].x;
            pts[i].y = v[i].z;
        }
        px = p->x;
        py = p->z;
    } else {
        for (i = 0; i < count; i++) {
            pts[i].x = v[i].x;
            pts[i].y = v[i].y;
        }
        px = p->x;
        py = p->y;
    }
    {
    Vec2* pj;
    Vec2* pk;
    Vec2* q = pts;
    for (i = 0; i < count; q++, i++) {
        s32 j;
        s32 k;
        f32 ex;
        f32 ey;
        f32 yi;
        f32 xi;
        j = i + 1;
        if (j >= count) {
            j -= count;
        }
        pj = &pts[j];
        ex = pj->x - (xi = q->x);
        ey = -(pj->y - (yi = q->y));
        k = __ir1(i + 2);
        if (k >= count) {
            k -= count;
        }
        pk = &pts[k];
        if ((ey * (pk->x - xi) + ex * (pk->y - yi)) * (ey * (px - xi) + ex * (py - yi)) < 0.0f) {
            return 0;
        }
    }
    }
    return 1;
}

s32 mpIsPointInTriangle(Vec3* v, Vec3* n, Vec3* p)
{
    return mpIsPointInPolygon(v, n, p, 3);
}

s32 mpGetTriangleOutsideEdgeMask(Vec3* v, Vec3* n, Vec3* p)
{
    return mpGetOutsideEdgeMask(v, n, p, 3);
}

#pragma push
#pragma inline_max_size(10000)
static inline s32 sideMask(Vec2* pts, s32 count, f32 px, f32 py)
{
    Vec2* q;
    Vec2* pj;
    Vec2* pk;
    s32 i;
    s32 result;
    result = 0;
    q = pts;
    for (i = 0; i < count; q++, i++) {
        s32 j;
        s32 k;
        f32 xi;
        f32 yi;
        f32 ey;
        f32 ex;
        j = i + 1;
        if (j >= count) {
            j -= count;
        }
        pj = &pts[j];
        ex = pj->x - (xi = q->x);
        ey = -(pj->y - (yi = q->y));
        k = __ir1(i + 2);
        if (k >= count) {
            k -= count;
        }
        pk = &pts[k];
        if ((ey * (pk->x - xi) + ex * (pk->y - yi)) * (ey * (px - xi) + ex * (py - yi)) < 0.0f) {
            result |= 1 << i;
        }
    }
    return result;
}

static inline s32 classify(Vec3* v, Vec3* n, Vec3* p, s32 count)
{
    Vec2 pts[5];
    f32 py;
    f32 px;
    f32 az;
    f32 ay;
    f32 ax;
    s32 i;

    ax = __fabs(n->x);
    ay = __fabs(n->y);
    az = __fabs(n->z);
    if (ax > ay) {
        if (ax > az) {
            for (i = 0; i < count; i++) { pts[i].x = v[i].y; pts[i].y = v[i].z; }
            px = p->y;
            py = p->z;
        } else {
            for (i = 0; i < count; i++) {
                pts[i].x = v[i].x;
                pts[i].y = v[i].y;
            }
            px = p->x;
            py = p->y;
        }
    } else if (ay > az) {
        for (i = 0; i < count; i++) {
            pts[i].x = v[i].x;
            pts[i].y = v[i].z;
        }
        px = p->x;
        py = p->z;
    } else {
        for (i = 0; i < count; i++) {
            pts[i].x = v[i].x;
            pts[i].y = v[i].y;
        }
        px = p->x;
        py = p->y;
    }
    return sideMask(pts, count, px, py);
}

s32 mpGetOutsideEdgeMask(Vec3* v, Vec3* n, Vec3* p, s32 count)
{
    return classify(v, n, p, count);
}
#pragma pop

s32 mpGetQuadOutsideEdgeMask(Vec3* v, Vec3* n, Vec3* p)
{
    return mpGetOutsideEdgeMask(v, n, p, 4);
}

void mpApplyTwoTransforms(MtxPtr a, MtxPtr b, Vec3* src, Vec3* dst)
{
    PSMTXMultVec(a, src, dst);
    PSMTXMultVec(b, dst, dst);
}

Vec3 var_mpZeroVec = { 0.0f, 0.0f, 0.0f };

void mpTransformAxisPair(Mtx a, Mtx b, Vec3* p0, Vec3* p1, Vec3* o0, Vec3* o1) {
    Vec3 t;
    PSMTXMultVec(a, &var_mpZeroVec, &t);
    PSMTXMultVec(b, &t, &t);
    PSMTXMultVec(a, p0, o0);
    PSMTXMultVec(b, o0, o0);
    PSMTXMultVec(a, p1, o1);
    PSMTXMultVec(b, o1, o1);
    o0->x = o0->x - t.x;
    o0->y = o0->y - t.y;
    o0->z = o0->z - t.z;
    lbvector_NormalizeWithAxisFallback(o0, o0);
    o1->x = o1->x - t.x;
    o1->y = o1->y - t.y;
    o1->z = o1->z - t.z;
    lbvector_NormalizeWithAxisFallback(o1, o1);
}

f32 mpClampPointSegmentParam(Vec3* a, Vec3* b, Vec3* c) {
    Vec3 d, e;
    f32 len2, t;
    d.x = b->x - a->x;
    d.y = b->y - a->y;
    d.z = b->z - a->z;
    e.x = c->x - a->x;
    e.y = c->y - a->y;
    e.z = c->z - a->z;
    len2 = vlInner(&d, &d);
    if (lbEqZero(len2)) {
        return 0.0f;
    }
    t = d.y * e.y;
    t = d.x * e.x + t;
    t = d.z * e.z + t;
    t /= len2;
    if (t > 1.0f) {
        t = 1.0f;
    } else if (t < 0.0f) {
        t = 0.0f;
    }
    return t;
}

BOOL mpIsMtxEqual(MtxPtr a, MtxPtr b) {
    BOOL r = 0;
    if (a[0][0] == b[0][0] && a[0][1] == b[0][1] && a[0][2] == b[0][2] && a[0][3] == b[0][3] &&
        a[1][0] == b[1][0] && a[1][1] == b[1][1] && a[1][2] == b[1][2] && a[1][3] == b[1][3] &&
        a[2][0] == b[2][0] && a[2][1] == b[2][1] && a[2][2] == b[2][2] && a[2][3] == b[2][3]) {
        r = 1;
    }
    return r;
}

#define F_0 0.0f
#define F_1 1.0f
#define F_EPS 1e-5f
#define F_NMAX -3.4028235e+38f
#define F_MAX 3.4028235e+38f
#define F_M1 -1.0f

f32 mpClipSegmentToPlanes(Vec3* a, Vec3* b, Vec3** pts, Vec3** nrms, s32 n) {
    s32 inside;
    s32 i;
    f32 dx, dy, dz;
    f32 az;
    f32 tmin;
    f32 denom, num, t;
    /*DECL*/
    f32 ay;
    f32 ax;
    f32 tmax;

    inside = 1;
    dx = b->x - (ax = a->x);
    dy = b->y - (ay = a->y);
    dz = b->z - (az = a->z);
    tmin = F_NMAX;
    tmax = F_MAX;

    for (i = 0; i < n; i++) {
        Vec3* p;
        Vec3* nr;
        f32 ex, ey, ez;
        f32 ad;
        nr = nrms[i];
        p = pts[i];
        denom = nr->x * dx + nr->y * dy + nr->z * dz;
        ex = ax - p->x;
        ey = ay - p->y;
        ez = az - p->z;
        num = ex * nr->x + ey * nr->y + ez * nr->z;
        if (num > F_0) {
            inside = 0;
        }
        if (denom < F_0) {
            ad = -denom;
        } else {
            ad = denom;
        }
        if (ad < F_EPS) {
            if (num > F_0) {
                return F_M1;
            }
        } else {
            t = -num / denom;
            if (denom < F_0) {
                if (t > tmin) {
                    tmin = t;
                }
            } else if (t < tmax) {
                tmax = t;
            }
        }
        if (tmin > tmax) {
            return F_M1;
        }
    }
    if (inside) {
        return F_0;
    }
    if (F_0 <= tmin && tmin <= F_1) {
        return tmin;
    }
    if (F_0 <= tmax && tmax <= F_1) {
        return tmax;
    }
    return F_M1;
}

void mpProjectPointOnLine(Vec3* a, Vec3* b, Vec3* c, f32* t, Vec3* out) {
    Vec3 d, e;
    f32 len2;
    f32 f;
    d.x = b->x - a->x;
    d.y = b->y - a->y;
    d.z = b->z - a->z;
    e.x = c->x - a->x;
    e.y = c->y - a->y;
    e.z = c->z - a->z;
    len2 = d.x * d.x + d.y * d.y + d.z * d.z;
    if (len2 < 1e-5f) {
        *t = 0.0f;
    } else {
        *t = (d.x * e.x + d.y * e.y + d.z * e.z) / len2;
    }
    f = *t;
    out->x = d.x * f + a->x;
    out->y = d.y * f + a->y;
    out->z = d.z * f + a->z;
}
