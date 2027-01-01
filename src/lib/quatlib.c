#include "types.h"
#include "msl/math_ppc.h"
#include "msl/float.h"

#include "dolphin/mtxtypes.h"

#include "msl/math.h"
#include "sysdolphin/baselib/quatlib.h"
#include "msl/trig_inline.h"

#define PAD_STACK(bytes) do { unsigned char _[(bytes)]; } while (0)

s32 QuatMul(Quaternion* p, Quaternion* q, Quaternion* out)
{
    f32 x;
    f32 y;
    f32 z;
    f32 w;

    x = q->w * p->x + p->w * q->x + (p->y * q->z - q->y * p->z);
    y = q->w * p->y + p->w * q->y + (q->x * p->z - p->x * q->z);
    z = q->w * p->z + p->w * q->z + (p->x * q->y - q->x * p->y);
    w = p->w * q->w - (p->z * q->z + (p->x * q->x + p->y * q->y));

    out->x = x;
    out->y = y;
    out->z = z;
    out->w = w;

    PAD_STACK(16);
    return 1;
}


s32 QuatSetUp(Vec3* axis, Quaternion* q, f32 angle)
{
    f32 len;
    f32 half_angle;
    f32 inv_len;
    f32 s;

    len = sqrtf(axis->x * axis->x + axis->y * axis->y + axis->z * axis->z);
    if ((f32)__fabs(len) < FLT_MIN) {
        return 0;
    }
    inv_len = 1.0f / len;
    half_angle = 0.5f * angle;
    q->w = quatlib_cos(half_angle);
    s = quatlib_sin(half_angle);
    q->x = s * (inv_len * axis->x);
    q->y = s * (inv_len * axis->y);
    q->z = s * (inv_len * axis->z);

    return 1;
}


f32 quatlib_sin(f32 x)
{
    if (x) {
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 0.0f;
}


f32 quatlib_cos(f32 x)
{
    if (x) {
        x += 1.5707963267948966;
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 1.0f;
}


s32 EulerToQuat(Vec3* euler, Quaternion* q)
{
    f32 cx;
    f32 cy;
    f32 cz;
    f32 sx;
    f32 sy;
    f32 sz;
    f32 cc;
    f32 ss;
    f32 hx = 0.5f * euler->x;
    f32 hy = 0.5f * euler->y;
    f32 hz = 0.5f * euler->z;

    cx = quatlib_cos(hx);
    cy = quatlib_cos(hy);
    cz = quatlib_cos(hz);
    sx = quatlib_sin(hx);
    sy = quatlib_sin(hy);
    sz = quatlib_sin(hz);

    ss = sy * sz;
    cc = cy * cz;
    q->w = cx * cc + sx * ss;
    q->x = sx * cc - cx * ss;
    q->y = cz * (cx * sy) + sz * (sx * cy);
    q->z = sz * (cx * cy) - cz * (sx * sy);

    return 1;
}


s32 QuatSlerp(Quaternion* p, Quaternion* q, Quaternion* out, f32 t)
{
    f32 cosom;
    f32 theta;
    f32 sinom;
    f32 sp;
    f32 sq;
    f32 t2;
    f32 t1;
    f32 py;

    py = p->y;
    cosom = __fmadds(
        p->w, q->w, __fmadds(p->z, q->z, __fmadds(p->x, q->x, py * q->y)));

    if ((1.0f + cosom) > 1e-10f) {
        if ((1.0f - cosom) > 1e-10f) {
            theta = (f32) acos(cosom);
            sinom = quatlib_sin(theta);
            sp = 1.0f - t;
            sp = quatlib_sin(sp * theta) / sinom;
            sq = quatlib_sin(t * theta) / sinom;
        } else {
            sq = t;
            sp = (f32) (1.0 - (f64) t);
        }
        out->x = __fmadds(sp, p->x, sq * q->x);
        out->y = __fmadds(sp, p->y, sq * q->y);
        out->z = __fmadds(sp, p->z, sq * q->z);
        out->w = __fmadds(sp, p->w, sq * q->w);
    } else {
        out->x = -py;
        out->y = p->x;
        out->z = -p->w;
        out->w = p->z;

        if (t < 0.5f) {
            t1 = 2.0f * t;
            sp = quatlib_sin(
                (f32) (1.5707963267948966 * (1.0f - t1)));
            sq = quatlib_sin((f32) (1.5707963267948966 * t1));
            out->x = __fmadds(sp, p->x, sq * q->x);
            out->y = __fmadds(sp, p->y, sq * q->y);
            out->z = __fmadds(sp, p->z, sq * q->z);
            out->w = __fmadds(sp, p->w, sq * q->w);
        } else {
            t -= 0.5f;
            t2 = 2.0f * t;
            sp = quatlib_sin(
                (f32) (1.5707963267948966 * (1.0f - t2)));
            sq = quatlib_sin((f32) (1.5707963267948966 * t2));
            out->x = __fmadds(sp, p->x, sq * q->x);
            out->y = __fmadds(sp, p->y, sq * q->y);
            out->z = __fmadds(sp, p->z, sq * q->z);
            out->w = __fmadds(sp, p->w, sq * q->w);
        }
    }

    return 1;
}


