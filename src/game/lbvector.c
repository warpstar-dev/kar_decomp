#include "types.h"
#include "dolphin/mtxtypes.h"
#include "msl/math.h"
#include "dolphin/mtx.h"
#include "msl/trig_inline.h"
#include "dolphin/gx.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/cobj.h"
#include "game/lbvector.h"
#include "game/vecinline.h"
#include "game/lbfade.h"

f32 lbvector_LerpFloatTableSample(f32* table, f32 step, f32 x) {
    s32 i = (s32)(x / step);
    f32 a = table[i];
    return (table[i + 1] - a) * ((x - (f32)i * step) / step) + a;
}

/* Four pool values sit out of first-use order: they are named definitions below, each with its reason; reads after a
 * visible definition go through (*(const T*)&X) so they do not fold into a duplicate literal. */

f32 lbvector_NormalizeWithAxisFallback(Vec3* src, Vec3* dst) {
    f32 len = PSVECMag(src);
    f32 inv;
    f32 c;
    if (0.0f == len) {
        return 0.0f;
    }
    inv = 1.0f / len;
    dst->x = src->x * inv;
    dst->y = src->y * inv;
    dst->z = src->z * inv;
    if ((c = dst->x) >= 1.0f) {
        dst->x = 1.0f;
        dst->y = 0.0f;
        dst->z = 0.0f;
    } else if (c <= -1.0f) {
        dst->x = -1.0f;
        dst->y = 0.0f;
        dst->z = 0.0f;
    } else if ((c = dst->y) >= 1.0f) {
        dst->x = 0.0f;
        dst->y = 1.0f;
        dst->z = 0.0f;
    } else if (c <= -1.0f) {
        dst->x = 0.0f;
        dst->y = -1.0f;
        dst->z = 0.0f;
    } else if ((c = dst->z) >= 1.0f) {
        dst->x = 0.0f;
        dst->y = 0.0f;
        dst->z = 1.0f;
    } else if (c <= -1.0f) {
        dst->x = 0.0f;
        dst->y = 0.0f;
        dst->z = -1.0f;
    }
    return len;
}

/* The sqrt Newton steps of lbvector_RotateAboutAxis / lbvector_ClampLength, a plain static compiled here: the original
 * pools its 0.5 / 3.0 before lbvector_AngleBetweenUnit's pi; -inline auto expands it into both. */
static f32 my_sqrtf(f32 x) {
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

Vec3* lbvector_CrossNormalize(Vec3* a, Vec3* b, Vec3* out) {
    Vec3 t;
    t.x = a->y * b->z - a->z * b->y;
    t.y = a->z * b->x - a->x * b->z;
    t.z = a->x * b->y - a->y * b->x;
    *out = t;
    lbvector_NormalizeWithAxisFallback(out, out);
    return out;
}

f32 lbvector_AngleBetweenUnit(Vec3* a, Vec3* b) {
    f32 d = a->x * b->x + a->y * b->y + a->z * b->z;
    if (d > 1.0f) {
        return 0.0f;
    }
    if (d < -1.0f) {
        return 3.14159274101f;
    }
    return acos(d);
}

f32 lbvector_AngleBetween(Vec3* a, Vec3* b) {
    f32 lb = PSVECMag(b);
    f32 l;
    f32 d;
    l = PSVECMag(a);
    l *= lb;
    if (l > 9.99999974738e-06f) {
        d = (a->x * b->x + a->y * b->y + a->z * b->z) / l;
        if (d > 1.0f) {
            return 0.0f;
        }
        if (d < -1.0f) {
            return 3.14159274101f;
        }
        return acos(d);
    }
    return 0.0f;
}

static inline f32 acosf_(f32 dot) { return acos(dot); }
static inline void blend(Vec3* a, f32 sa, Vec3* b, f32 sb, Vec3* out)
{
    out->x = a->x * sa + b->x * sb;
    out->y = a->y * sa + b->y * sb;
    out->z = a->z * sa + b->z * sb;
}

void lbvector_SlerpUnclamped(Vec3* a, Vec3* b, f32 t, Vec3* out) {
    Vec3 c;
    f32 dot;
    f32 ang;
    f32 s;
    f32 s0;
    f32 s1;
    f32 h;
    dot = a->x * b->x + a->y * b->y + a->z * b->z;
    if (1.0f + dot > 9.99999974738e-06f) {
        if (1.0f - dot > 9.99999974738e-06f) {
            ang = acosf_(dot);
            s = lbvector_sin(ang);
            s0 = lbvector_sin((1.0f - t) * ang) / s;
            s1 = lbvector_sin(t * ang) / s;
        } else {
            s0 = 1.0 - t;
            s1 = t;
        }
        blend(a, s0, b, s1, out);
    } else {
        c.x = -a->y;
        c.y = a->x;
        c.z = 0.0f;
        if (t < 0.5f) {
            s0 = lbvector_sin(1.5707963267948966 * (1.0f - 2.0f * t));
            s1 = lbvector_sin(1.5707963267948966 * (2.0f * t));
            blend(a, s0, &c, s1, out);
        } else {
            t -= 0.5f;
            s0 = lbvector_sin(1.5707963267948966 * (1.0f - 2.0f * t));
            s1 = lbvector_sin(1.5707963267948966 * (2.0f * t));
            blend(&c, s0, b, s1, out);
        }
    }
}

#define TWO_PI 6.283185307179586
#define PI 3.141592653589793
#define HALF_PI 1.5707963267948966
#define QUARTER_PI ((0.7853981633974483))

f32 lbvector_sin(f32 x)
{
    if (x) {
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 0.0f;
}

/* not auto-inlined into lbvector_SlerpAboutAxis in the original; the property is fixed at the callee definition */

void lbvector_Slerp(Vec3* a, Vec3* b, f32 t, Vec3* out) {
    if (t <= 0.0f) {
        *out = *a;
    } else if (t >= 1.0f) {
        *out = *b;
    } else {
        lbvector_SlerpUnclamped(a, b, t, out);
    }
}

void lbvector_SlerpAboutAxis(Vec3* a, Vec3* b, Vec3* axis, Vec3* out, f32 t) {
    Vec3 pa;
    Vec3 pb;
    Vec3 c;
    f32 da;
    f32 db;
    f32 ang;
    f32 d;
    if (a->x * b->x + a->y * b->y + a->z * b->z <= -0.930000007153f) {
        da = lbvector_ProjectOntoPlane(axis, a, &pa);
        db = lbvector_ProjectOntoPlane(axis, b, &pb);
        ang = lbvector_AngleBetween(&pa, &pb);
        lbvector_CrossNormalize(axis, a, &c);
        if (b->x * c.x + b->y * c.y + b->z * c.z < 0.0f) {
            ang = -ang;
        }
        *out = *a;
        lbvector_RotateAboutAxis(out, axis, ang * t);
        d = t * (db - da) + da;
        out->x = axis->x * d + out->x;
        out->y = axis->y * d + out->y;
        out->z = axis->z * d + out->z;
    } else {
        lbvector_Slerp(a, b, t, out);
    }
}

/* lbEaseOut's body, a plain static compiled here: the original pools its 1.5f / -0.5f before
 * lbVector_EulerAnglesFromONB's pi/2; -inline auto expands it into lbEaseOut. */
static f32 newtonStep(f32 x) {
    return 1.5f * x + x * ((-0.5f * x) * x);
}

Vec3* lbvector_RotateAboutAxis(Vec3* v, Vec3* axis, f32 angle) {
    f32 len_axis_yz = my_sqrtf(axis->y * axis->y + axis->z * axis->z);
    f32 s = lbvector_sin(angle);
    f32 c = lbvector_cos(angle);
    f32 unit_axis_yz_y;
    f32 unit_axis_yz_z;
    f32 x, y, z;
    f32 x2, z2;
    f32 x3, y3;

    if (len_axis_yz > 9.99999974738e-06f) {
        unit_axis_yz_y = axis->z / len_axis_yz;
        unit_axis_yz_z = axis->y / len_axis_yz;
        x = v->x;
        y = v->y * unit_axis_yz_y - v->z * unit_axis_yz_z;
        z = v->y * unit_axis_yz_z + v->z * unit_axis_yz_y;
    } else {
        x = v->x;
        y = v->y;
        z = v->z;
    }
    x2 = x * len_axis_yz - z * axis->x;
    z2 = x * axis->x + z * len_axis_yz;
    x3 = x2 * c - y * s;
    y3 = x2 * s + y * c;
    x = x3 * len_axis_yz + z2 * axis->x;
    y = y3;
    z = -x3 * axis->x + z2 * len_axis_yz;
    if (len_axis_yz > 9.99999974738e-06f) {
        v->x = x;
        v->y = y * unit_axis_yz_y + z * unit_axis_yz_z;
        v->z = -y * unit_axis_yz_z + z * unit_axis_yz_y;
    } else {
        v->x = x;
        v->y = y;
        v->z = z;
    }
    return v;
}

f32 lbvector_cos(f32 x)
{
    if (x) {
        x += HALF_PI;
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 1.0f;
}

void lbvector_RotateAboutAxisAndScale(Vec3* v, Vec3* axis, f32 angle, f32 len) {
    f32 s;
    lbvector_RotateAboutAxis(v, axis, angle);
    s = len / PSVECMag(v);
    v->x *= s;
    v->y *= s;
    v->z *= s;
}

Vec3* lbVector_Rotate(Vec3* v, s32 axis, f32 angle) {
    f32 s = lbvector_sin(angle);
    f32 c = lbvector_cos(angle);
    f32 x;
    f32 y;
    f32 z;

    switch (axis) {
    case 1:
        x = v->x;
        y = v->y * c - v->z * s;
        z = v->y * s + v->z * c;
        break;
    case 2:
        x = v->x * c + v->z * s;
        y = v->y;
        z = v->z * c - v->x * s;
        break;
    case 4:
        x = v->x * c - v->y * s;
        y = v->x * s + v->y * c;
        z = v->z;
        break;
    }
    v->x = x;
    v->y = y;
    v->z = z;
    return v;
}

s32 lbvector_ClampLength(Vec3* v, f32 max) {
    f32 len = v->x * v->x + v->y * v->y + v->z * v->z;
    f32 s;
    if (len > max * max) {
        if (len > 0.0f) {
            f64 guess = __frsqrte((f64)len);
            volatile f32 y;
            guess = 0.5 * guess * (3.0 - guess * guess * len);
            guess = 0.5 * guess * (3.0 - guess * guess * len);
            guess = 0.5 * guess * (3.0 - guess * guess * len);
            y = (f32)(len * guess);
            len = y;
        }
        s = max / len;
        v->x *= s;
        v->y *= s;
        v->z *= s;
        return 1;
    }
    return 0;
}

Vec3* lbvector_Lerp(Vec3* a, Vec3* b, Vec3* result, f32 f) {
    result->x = b->x - a->x;
    result->y = b->y - a->y;
    result->z = b->z - a->z;
    result->x = result->x * f + a->x;
    result->y = result->y * f + a->y;
    result->z = result->z * f + a->z;
    return result;
}

Vec3* lbVector_EulerAnglesFromONB(Vec3* result_angles, Vec3* a, Vec3* b, Vec3* c) {
    if (b->z <= -1.0f || b->z >= 1.0f) {
        if (b->z <= -1.0f) {
            result_angles->y = 1.57079637051f;
            result_angles->x = atan2(c->x, c->y);
        } else {
            result_angles->y = -1.57079637051f;
            result_angles->x = atan2(-c->x, c->y);
        }
        result_angles->z = 0.0f;
    } else {
        result_angles->y = asin(-b->z);
        result_angles->x = atan2(c->z, a->z);
        result_angles->z = atan2(b->y, b->x);
    }
    return result_angles;
}

Vec3* lbVector_EulerAnglesFromPartialONB(Vec3* result_angles, Vec3* dir, Vec3* up) {
    Vec3 b;
    lbvector_CrossNormalize(up, dir, &b);
    lbVector_EulerAnglesFromONB(result_angles, dir, &b, up);
    return result_angles;
}

Vec3* lbVector_ApplyEulerRotation(Vec3* v, Vec3* angles) {
    lbVector_Rotate(v, 1, angles->x);
    lbVector_Rotate(v, 2, angles->y);
    lbVector_Rotate(v, 4, angles->z);
    return v;
}

Vec3* lbvector_ProjectWorldToScreen(HSD_CObj* cobj, Vec3* pos3d, Vec3* screenCoords, s32 d) {
    Mtx44 projMtx;
    Mtx m;
    f32 projection[7];
    f32 viewport[6];
    Vec3 point;
    Vec3 eye;
    Vec3 dir;
    Vec3 upVec;
    Vec3 camPos;
    Vec3 target;
    f32 (*mvMtx)[4];
    f32 f1;

    HSD_CObjGetEyePosition(cobj, &eye);
    HSD_CObjGetEyeVector(cobj, &dir);
    if (dir.x * (pos3d->x - eye.x) + dir.y * (pos3d->y - eye.y) + dir.z * (pos3d->z - eye.z) < 0.0f) {
        return NULL;
    }
    point = *pos3d;
    switch (HSD_CObjGetProjectionType(cobj)) {
    case 1:
        C_MTXPerspective(projMtx, cobj->projection_param.perspective.fov, cobj->projection_param.perspective.aspect, cobj->near, cobj->far);
        projection[0] = 0.0f;
        projection[1] = projMtx[0][0];
        projection[2] = projMtx[0][2];
        projection[3] = projMtx[1][1];
        projection[4] = projMtx[1][2];
        projection[5] = projMtx[2][2];
        projection[6] = projMtx[2][3];
        break;
    case 3:
        C_MTXOrtho(projMtx, cobj->projection_param.ortho.top, cobj->projection_param.ortho.bottom, cobj->projection_param.ortho.left, cobj->projection_param.ortho.right, cobj->near, cobj->far);
        projection[0] = 1.0f;
        projection[1] = projMtx[0][0];
        projection[2] = projMtx[0][3];
        projection[3] = projMtx[1][1];
        projection[4] = projMtx[1][3];
        projection[5] = projMtx[2][2];
        projection[6] = projMtx[2][3];
        break;
    default:
        return NULL;
    }

    viewport[0] = cobj->viewport.xmin;
    viewport[1] = cobj->viewport.ymin;
    viewport[2] = cobj->viewport.xmax - cobj->viewport.xmin;
    viewport[3] = cobj->viewport.ymax - cobj->viewport.ymin;
    viewport[4] = 0.0f;
    viewport[5] = 1.0f;

    if (d != 0) {
        HSD_CObjGetEyePosition(cobj, &camPos);
        HSD_CObjGetUpVector(cobj, &upVec);
        HSD_CObjGetInterest(cobj, &target);
        C_MTXLookAt(m, &camPos, &upVec, &target);
        mvMtx = m;
    } else {
        mvMtx = HSD_CObjGetViewingMtxPtr(cobj);
    }

    f1 = mvMtx[2][0] * pos3d->x + mvMtx[2][1] * pos3d->y + mvMtx[2][2] * pos3d->z + mvMtx[2][3];
    if (f1 > -0.00999999977648f) {
        f1 = -f1 - 0.00999999977648f;
        point.x += mvMtx[2][0] * f1;
        point.y += mvMtx[2][1] * f1;
        point.z += mvMtx[2][2] * f1;
    }

    GXProject(point.x, point.y, point.z, mvMtx, projection, viewport, &screenCoords->x, &screenCoords->y, &screenCoords->z);
    return screenCoords;
}

ProjParams* lbvector_GetPVParam(struct HSD_CObj* cobj, ProjParams* pvparam) {
    Mtx44 projMtx;

    if (cobj == NULL) {
        __assert("lbvector.c", 0x2FF, "cobj");
    }
    if (pvparam == NULL) {
        __assert("lbvector.c", 0x300, "pvparam");
    }
    switch (HSD_CObjGetProjectionType(cobj)) {
    case 1:
        C_MTXPerspective(projMtx, cobj->projection_param.perspective.fov, cobj->projection_param.perspective.aspect, cobj->near, cobj->far);
        pvparam->projection[0] = 0.0f;
        pvparam->projection[1] = projMtx[0][0];
        pvparam->projection[2] = projMtx[0][2];
        pvparam->projection[3] = projMtx[1][1];
        pvparam->projection[4] = projMtx[1][2];
        pvparam->projection[5] = projMtx[2][2];
        pvparam->projection[6] = projMtx[2][3];
        break;
    case 3:
        C_MTXOrtho(projMtx, cobj->projection_param.ortho.top, cobj->projection_param.ortho.bottom, cobj->projection_param.ortho.left, cobj->projection_param.ortho.right, cobj->near, cobj->far);
        pvparam->projection[0] = 1.0f;
        pvparam->projection[1] = projMtx[0][0];
        pvparam->projection[2] = projMtx[0][3];
        pvparam->projection[3] = projMtx[1][1];
        pvparam->projection[4] = projMtx[1][3];
        pvparam->projection[5] = projMtx[2][2];
        pvparam->projection[6] = projMtx[2][3];
        break;
    default:
        return NULL;
    }
    pvparam->viewport[0] = cobj->viewport.xmin;
    pvparam->viewport[1] = cobj->viewport.ymin;
    pvparam->viewport[2] = cobj->viewport.xmax - cobj->viewport.xmin;
    pvparam->viewport[3] = cobj->viewport.ymax - cobj->viewport.ymin;
    pvparam->viewport[4] = 0.0f;
    pvparam->viewport[5] = 1.0f;
    return pvparam;
}

Vec3* lbvector_ProjectWorldToScreenPV(HSD_CObj* cobj, Vec3* pos3d, Vec3* screenCoords, s32 d, ProjParams* pv) {
    Mtx m;
    Vec3 eye;
    Vec3 dir;
    Vec3 upVec;
    Vec3 camPos;
    Vec3 target;
    f32 (*mvMtx)[4];
    f32 dist;

    HSD_CObjGetEyePosition(cobj, &eye);
    HSD_CObjGetEyeVector(cobj, &dir);
    dist = dir.x * (pos3d->x - eye.x) + dir.y * (pos3d->y - eye.y) + dir.z * (pos3d->z - eye.z);
    if (dist < HSD_CObjGetNear(cobj)) {
        return NULL;
    }
    if (d != 0) {
        HSD_CObjGetEyePosition(cobj, &camPos);
        HSD_CObjGetUpVector(cobj, &upVec);
        HSD_CObjGetInterest(cobj, &target);
        C_MTXLookAt(m, &camPos, &upVec, &target);
        mvMtx = m;
    } else {
        mvMtx = HSD_CObjGetViewingMtxPtr(cobj);
    }
    GXProject(pos3d->x, pos3d->y, pos3d->z, mvMtx, pv->projection, pv->viewport, &screenCoords->x, &screenCoords->y, &screenCoords->z);
    return screenCoords;
}

f32 lbvector_ClosestPointOnLine(Vec3* a, Vec3* b, Vec3* c, Vec3* d) {
    Vec3 b_a;
    Vec3 c_a;
    f32 sqrlen_b_a;
    s32 tooSmall;

    b_a.x = b->x - a->x;
    b_a.y = b->y - a->y;
    b_a.z = b->z - a->z;
    sqrlen_b_a = b_a.x * b_a.x + b_a.y * b_a.y + b_a.z * b_a.z;
    c_a.x = c->x - a->x;
    c_a.y = c->y - a->y;
    c_a.z = c->z - a->z;
    if (sqrlen_b_a < 9.99999974738e-06f && sqrlen_b_a > -9.99999974738e-06f) {
        tooSmall = 1;
    } else {
        tooSmall = 0;
    }
    if (tooSmall) {
        *d = *a;
        return PSVECMag(&c_a);
    } else {
        Vec3 v3;
        f32 f1 = (b_a.x * c_a.x + b_a.y * c_a.y + b_a.z * c_a.z) / sqrlen_b_a;
        d->x = b_a.x * f1 + a->x;
        d->y = b_a.y * f1 + a->y;
        d->z = b_a.z * f1 + a->z;
        v3.x = c->x - d->x;
        v3.y = c->y - d->y;
        v3.z = c->z - d->z;
        return PSVECMag(&v3);
    }
}

f32 lbvector_ProjectOntoPlaneAtPoint(Vec3* p0, Vec3* n, Vec3* p, Vec3* out) {
    f32 d = (n->x * p->x + n->y * p->y + n->z * p->z) - (n->x * p0->x + n->y * p0->y + n->z * p0->z);
    f32 ad;
    f32 nd;
    if (d < 0.0f) {
        ad = -d;
    } else {
        ad = d;
    }
    if (ad < 9.99999974738e-06f) {
        *out = *p;
    } else {
        nd = -d;
        out->x = n->x * nd + p->x;
        out->y = n->y * nd + p->y;
        out->z = n->z * nd + p->z;
    }
    return d;
}

f32 lbvector_ProjectOntoPlane(Vec3* n, Vec3* p, Vec3* out) {
    f32 d = n->x * p->x + n->y * p->y + n->z * p->z;
    f32 ad;
    f32 nd;
    if (d < 0.0f) {
        ad = -d;
    } else {
        ad = d;
    }
    if (ad < 9.99999974738e-06f) {
        *out = *p;
    } else {
        nd = -d;
        out->x = n->x * nd + p->x;
        out->y = n->y * nd + p->y;
        out->z = n->z * nd + p->z;
    }
    return d;
}

s32 lbvector_IntersectLinePlane(Vec3* a, Vec3* n, Vec3* b, Vec3* dir, f32* out)
{
    f32 d = vlInner(n, dir);

    if (0.0f == d) {
        *out = 0.0f;
        return 0;
    }
    *out = -((vlInner(n, b) - vlInner(n, a)) / d);
    return 1;
}

f32 lbvector_SetLength(Vec3* v, f32 len) {
    f32 l = PSVECMag(v);
    f32 s;
    if (0.0f == l) {
        return 0.0f;
    }
    s = len / l;
    v->x *= s;
    v->y *= s;
    v->z *= s;
    return l;
}

#define ABS(x) ((x) < 0.0f ? -(x) : (x))

void lbvector_GetNonParallel(Vec3* v, Vec3* out) {
    Vec3 t;
    f32 ax = ABS(v->x);
    f32 ay = ABS(v->y);
    f32 az = ABS(v->z);
    if (ax > ay) {
        if (ax > az) {
            t.x = v->y;
            t.y = -v->x;
            t.z = v->z;
        } else {
            t.x = -v->z;
            t.y = v->y;
            t.z = v->x;
        }
    } else if (ay > az) {
        t.x = v->x;
        t.y = v->z;
        t.z = -v->y;
    } else {
        t.x = -v->z;
        t.y = v->y;
        t.z = v->x;
    }
    *out = t;
}

f32 lbEaseOut(f32 x) {
    return newtonStep(x);
}
