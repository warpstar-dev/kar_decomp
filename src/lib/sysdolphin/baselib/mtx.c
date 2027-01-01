#include "types.h"
#include "msl/float.h"

#include "dolphin/mtxtypes.h"

#include "dolphin/mtx.h"

#include "msl/math.h"

#include "dolphin/gxcolor.h"

#include "sysdolphin/baselib/debug.h"

#include "sysdolphin/baselib/objalloctypes.h"

#include "sysdolphin/baselib/objalloc.h"
#include "sysdolphin/baselib/mtx.h"
#include "msl/trig_inline.h"

static inline f32 HSD_CalcDeterminantMatrix3x4(Mtx m)
{
    return m[0][0] * m[1][1] * m[2][2] + m[0][1] * m[1][2] * m[2][0] +
           m[0][2] * m[1][0] * m[2][1] - m[2][0] * m[1][1] * m[0][2] -
           m[1][0] * m[0][1] * m[2][2] - m[0][0] * m[2][1] * m[1][2];
}

void HSD_MtxInverse(Mtx src, Mtx dest)
{
    Mtx tempMatrix;
    f32 det = HSD_CalcDeterminantMatrix3x4(src);

    if (__fabs(det) < 1e-10f) {
        PSMTXIdentity(dest);
        return;
    }

    if (src == dest) {
        PSMTXCopy(src, tempMatrix);
        src = tempMatrix;
    }

    det = 1.0f / det;

    dest[0][0] = (src[1][1] * src[2][2] - src[2][1] * src[1][2]) * det;
    dest[0][1] = -(src[0][1] * src[2][2] - src[2][1] * src[0][2]) * det;
    dest[0][2] = (src[0][1] * src[1][2] - src[1][1] * src[0][2]) * det;
    dest[1][0] = -(src[1][0] * src[2][2] - src[2][0] * src[1][2]) * det;
    dest[1][1] = (src[0][0] * src[2][2] - src[2][0] * src[0][2]) * det;
    dest[1][2] = -(src[0][0] * src[1][2] - src[1][0] * src[0][2]) * det;
    dest[2][0] = (src[1][0] * src[2][1] - src[2][0] * src[1][1]) * det;
    dest[2][1] = -(src[0][0] * src[2][1] - src[2][0] * src[0][1]) * det;
    dest[2][2] = (src[0][0] * src[1][1] - src[1][0] * src[0][1]) * det;

    dest[0][3] = -(dest[0][2] * src[2][3] -
                   (-dest[0][0] * src[0][3] - dest[0][1] * src[1][3]));
    dest[1][3] = -(dest[1][2] * src[2][3] -
                   (-dest[1][0] * src[0][3] - dest[1][1] * src[1][3]));
    dest[2][3] = -(dest[2][2] * src[2][3] -
                   (-dest[2][0] * src[0][3] - dest[2][1] * src[1][3]));
}

BOOL HSD_MtxInverseConcat(Mtx inv, Mtx src, Mtx dest)
{
    Mtx m;
    f32 det;
    f32 temp1;
    f32 temp2;
    f32 temp3;
    f32 temp4;
    f32 temp5;
    f32 temp6;
    f32 temp7;
    f32 temp8;
    f32 temp9;
    f32 temp10;
    f32 temp11;
    f32 temp12;

    det = HSD_CalcDeterminantMatrix3x4(inv);

    if (__fabs(det) < 1e-10f) {
        if (src != dest) {
            PSMTXCopy(src, dest);
        }
        return FALSE;
    } else {
        det = 1.0f / det;
        temp1 = ((inv[1][1] * inv[2][2]) - (inv[2][1] * inv[1][2])) * det;
        temp2 = (-((inv[0][1] * inv[2][2]) - (inv[2][1] * inv[0][2]))) * det;
        temp7 = ((inv[0][1] * inv[1][2]) - (inv[1][1] * inv[0][2])) * det;
        temp3 = (-((inv[1][0] * inv[2][2]) - (inv[2][0] * inv[1][2]))) * det;
        temp4 = ((inv[0][0] * inv[2][2]) - (inv[2][0] * inv[0][2])) * det;
        temp8 = (-((inv[0][0] * inv[1][2]) - (inv[1][0] * inv[0][2]))) * det;
        temp5 = ((inv[1][0] * inv[2][1]) - (inv[2][0] * inv[1][1])) * det;
        temp6 = (-((inv[0][0] * inv[2][1]) - (inv[2][0] * inv[0][1]))) * det;
        temp9 = ((inv[0][0] * inv[1][1]) - (inv[1][0] * inv[0][1])) * det;
        temp10 = -((temp7 * inv[2][3]) -
                   (((-temp1) * inv[0][3]) - (temp2 * inv[1][3])));
        temp11 = -((temp8 * inv[2][3]) -
                   (((-temp3) * inv[0][3]) - (temp4 * inv[1][3])));
        temp12 = -((temp9 * inv[2][3]) -
                   (((-temp5) * inv[0][3]) - (temp6 * inv[1][3])));

        if (inv == dest || src == dest) {
            m[0][0] =
                temp7 * src[2][0] + (temp1 * src[0][0] + temp2 * src[1][0]);
            m[0][1] =
                temp7 * src[2][1] + (temp1 * src[0][1] + temp2 * src[1][1]);
            m[0][2] =
                temp7 * src[2][2] + (temp1 * src[0][2] + temp2 * src[1][2]);
            m[0][3] = temp7 * src[2][3] +
                      (temp1 * src[0][3] + temp2 * src[1][3]) + temp10;
            m[1][0] =
                temp8 * src[2][0] + (temp3 * src[0][0] + temp4 * src[1][0]);
            m[1][1] =
                temp8 * src[2][1] + (temp3 * src[0][1] + temp4 * src[1][1]);
            m[1][2] =
                temp8 * src[2][2] + (temp3 * src[0][2] + temp4 * src[1][2]);
            m[1][3] = temp8 * src[2][3] +
                      (temp3 * src[0][3] + temp4 * src[1][3]) + temp11;
            m[2][0] =
                temp9 * src[2][0] + (temp5 * src[0][0] + temp6 * src[1][0]);
            m[2][1] =
                temp9 * src[2][1] + (temp5 * src[0][1] + temp6 * src[1][1]);
            m[2][2] =
                temp9 * src[2][2] + (temp5 * src[0][2] + temp6 * src[1][2]);
            m[2][3] = temp9 * src[2][3] +
                      (temp5 * src[0][3] + temp6 * src[1][3]) + temp12;

            PSMTXCopy(m, dest);
        } else {
            dest[0][0] =
                temp7 * src[2][0] + (temp1 * src[0][0] + temp2 * src[1][0]);
            dest[0][1] =
                temp7 * src[2][1] + (temp1 * src[0][1] + temp2 * src[1][1]);
            dest[0][2] =
                temp7 * src[2][2] + (temp1 * src[0][2] + temp2 * src[1][2]);
            dest[0][3] = temp7 * src[2][3] +
                         (temp1 * src[0][3] + temp2 * src[1][3]) + temp10;
            dest[1][0] =
                temp8 * src[2][0] + (temp3 * src[0][0] + temp4 * src[1][0]);
            dest[1][1] =
                temp8 * src[2][1] + (temp3 * src[0][1] + temp4 * src[1][1]);
            dest[1][2] =
                temp8 * src[2][2] + (temp3 * src[0][2] + temp4 * src[1][2]);
            dest[1][3] = temp8 * src[2][3] +
                         (temp3 * src[0][3] + temp4 * src[1][3]) + temp11;
            dest[2][0] =
                temp9 * src[2][0] + (temp5 * src[0][0] + temp6 * src[1][0]);
            dest[2][1] =
                temp9 * src[2][1] + (temp5 * src[0][1] + temp6 * src[1][1]);
            dest[2][2] =
                temp9 * src[2][2] + (temp5 * src[0][2] + temp6 * src[1][2]);
            dest[2][3] = temp9 * src[2][3] +
                         (temp5 * src[0][3] + temp6 * src[1][3]) + temp12;
        }
    }
    return TRUE;
}

 /* 0.0f */

 /* 0.5 */

 /* 3.0 */

 /* pi/2 */

 /* -1.0f */

 /* -pi/2 */

#define ZERO 0.0f

static inline float sqrtf(float x)
{
    volatile float y;
    if (x > ZERO) {
        double guess = __frsqrte((double) x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        guess = 0.5 * guess * (3.0 - guess * guess * x);
        y = (float) (x * guess);
        return y;
    }
    return x;
}

static inline f32 calcVal(f32 x, f32 y)
{
    if (ZERO == x) {
        if (y >= ZERO) {
            return 1.5707964f;
        } else {
            return -1.5707964f;
        }
    } else {
        return atan2(y, x);
    }
}

void HSD_MtxGetRotation(Mtx m, Quaternion* vec)
{
    f32 length0;
    f32 length1;
    f32 length2;
    f32 testVal_1;
    f32 val_01;

    length0 = sqrtf(m[0][0] * m[0][0] + m[1][0] * m[1][0] + m[2][0] * m[2][0]);
    if (!(length0 < FLT_MIN)) {
        length1 =
            sqrtf(m[0][1] * m[0][1] + m[1][1] * m[1][1] + m[2][1] * m[2][1]);
        if (!(length1 < FLT_MIN)) {
            length2 = sqrtf(m[0][2] * m[0][2] + m[1][2] * m[1][2] +
                            m[2][2] * m[2][2]);
            if (!(length2 < FLT_MIN)) {
                testVal_1 = -m[2][0];
                testVal_1 /= length0;

                if (testVal_1 >= 1.0f) {
                    val_01 = 1.5707964f;
                } else if (testVal_1 <= -1.0f) {
                    val_01 = -1.5707964f;
                } else {
                    val_01 = asin(testVal_1);
                }

                vec->y = val_01;

                if (mtx_cos(vec->y) >= FLT_MIN) {
                    f32 testVal_3_pre = m[2][1] / length1;
                    f32 testVal_2_pre = m[2][2] / length2;

                    vec->x = calcVal(testVal_2_pre, testVal_3_pre);
                    vec->z = calcVal(m[0][0], m[1][0]);
                    return;
                }

                vec->x = calcVal(m[1][1], m[0][1]);
                vec->z = ZERO;
                return;
            }
        }
    }

    vec->x = ZERO;
    vec->y = ZERO;
    vec->z = ZERO;
}

f32 mtx_cos(f32 x)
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

static HSD_ObjAllocData HSD_VecAllocData;

static HSD_ObjAllocData HSD_MtxAllocData;

#define GETCOL(v, m, c) \
    (v).x = (m)[0][c]; \
    (v).y = (m)[1][c]; \
    (v).z = (m)[2][c]; \
    PSVECNormalize(&(v), &(v))

void HSD_MtxGetRotationMtx(Mtx src, Mtx dst, char primary, char secondary)
{
    Vec3 x;
    Vec3 y;
    Vec3 z;

    switch (primary) {
    case 'X':
    case 'x':
        GETCOL(x, src, 0);
        switch (secondary) {
        case 'Z':
        case 'z':
            GETCOL(z, src, 2);
            PSVECCrossProduct(&z, &x, &y);
            PSVECCrossProduct(&x, &y, &z);
            break;
        default:
            GETCOL(y, src, 1);
            PSVECCrossProduct(&x, &y, &z);
            PSVECCrossProduct(&z, &x, &y);
            break;
        }
        break;
    case 'Y':
    case 'y':
        GETCOL(y, src, 1);
        switch (secondary) {
        case 'X':
        case 'x':
            GETCOL(x, src, 0);
            PSVECCrossProduct(&x, &y, &z);
            PSVECCrossProduct(&y, &z, &x);
            break;
        default:
            GETCOL(z, src, 2);
            PSVECCrossProduct(&y, &z, &x);
            PSVECCrossProduct(&x, &y, &z);
            break;
        }
        break;
    default:
        GETCOL(z, src, 2);
        switch (secondary) {
        case 'Y':
        case 'y':
            GETCOL(y, src, 1);
            PSVECCrossProduct(&y, &z, &x);
            PSVECCrossProduct(&z, &x, &y);
            break;
        default:
            GETCOL(x, src, 0);
            PSVECCrossProduct(&z, &x, &y);
            PSVECCrossProduct(&y, &z, &x);
            break;
        }
        break;
    }

    dst[0][0] = x.x;
    dst[1][0] = x.y;
    dst[2][0] = x.z;
    dst[0][1] = y.x;
    dst[1][1] = y.y;
    dst[2][1] = y.z;
    dst[0][2] = z.x;
    dst[1][2] = z.y;
    dst[2][2] = z.z;
    dst[0][3] = 0.0f;
    dst[1][3] = 0.0f;
    dst[2][3] = 0.0f;
}

void HSD_MtxGetTranslate(Mtx mat, Vec3* vec)
{
    vec->x = mat[0][3];
    vec->y = mat[1][3];
    vec->z = mat[2][3];
}

static inline f32 my_sqrtf(f32 x)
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

#undef GETCOL
#define GETCOL(v, m, c) \
    (v).x = (m)[0][c]; \
    (v).y = (m)[1][c]; \
    (v).z = (m)[2][c]

void HSD_MtxGetScale(Mtx m, Vec3* scale)
{
    Vec3 v1;
    Vec3 v2;
    Vec3 v3;
    Vec3 tmp;
    f32 len;

    GETCOL(v1, m, 0);
    len = PSVECSquareMag(&v1);
    if (len > 1e-10f) {
        len = my_sqrtf(1.0f / len);
        scale->x = 1.0f / len;
        PSVECScale(&v1, &v1, len);

        GETCOL(v2, m, 1);
        PSVECScale(&v1, &tmp, PSVECDotProduct(&v1, &v2));
        PSVECSubtract(&v2, &tmp, &v2);
        len = PSVECSquareMag(&v2);
        if (len > 1e-10f) {
            len = my_sqrtf(1.0f / len);
            scale->y = 1.0f / len;
            PSVECScale(&v2, &v2, len);

            GETCOL(v3, m, 2);
            PSVECScale(&v2, &tmp, PSVECDotProduct(&v2, &v3));
            PSVECSubtract(&v3, &tmp, &v3);
            PSVECScale(&v1, &tmp, PSVECDotProduct(&v1, &v3));
            PSVECSubtract(&v3, &tmp, &v3);
            len = PSVECSquareMag(&v3);
            if (len > 1e-10f) {
                scale->z = my_sqrtf(len);
                PSVECCrossProduct(&v2, &v3, &tmp);
                if (PSVECDotProduct(&v1, &tmp) < 0.0) {
                    scale->x *= -1.0;
                    scale->y *= -1.0;
                    scale->z *= -1.0;
                }
            } else {
                scale->z = 0.0f;
            }
        } else {
            scale->y = 0.0f;
            GETCOL(v3, m, 2);
            PSVECScale(&v1, &tmp, PSVECDotProduct(&v1, &v3));
            PSVECSubtract(&v3, &tmp, &v3);
            len = PSVECSquareMag(&v3);
            if (len > 1e-10f) {
                scale->z = my_sqrtf(len);
            } else {
                scale->z = 0.0f;
            }
        }
    } else {
        scale->x = 0.0f;
        GETCOL(v2, m, 1);
        len = PSVECSquareMag(&v2);
        if (len > 1e-10f) {
            len = my_sqrtf(1.0f / len);
            scale->y = 1.0f / len;
            PSVECScale(&v2, &v2, len);

            GETCOL(v3, m, 2);
            PSVECScale(&v2, &tmp, PSVECDotProduct(&v2, &v3));
            PSVECSubtract(&v3, &tmp, &v3);
            scale->z = PSVECMag(&v3);
        } else {
            scale->y = 0.0f;
            GETCOL(v3, m, 2);
            scale->z = PSVECMag(&v3);
        }
    }
}

void HSD_MkRotationMtx(Mtx m, Quaternion* rot)
{
    f32 sinX;
    f32 cosX;
    f32 sinY;
    f32 cosY;
    f32 sinZ;
    f32 cosZ;
    f32 temp1;
    f32 temp2;

    sinX = mtx_sin(rot->x);
    cosX = mtx_cos(rot->x);
    sinY = mtx_sin(rot->y);
    cosY = mtx_cos(rot->y);
    sinZ = mtx_sin(rot->z);
    cosZ = mtx_cos(rot->z);

    temp1 = sinX * sinY;
    m[0][0] = cosY * cosZ;
    m[1][0] = cosY * sinZ;
    m[2][0] = -sinY;
    temp2 = cosX * sinY;
    m[0][1] = (cosZ * temp1) - (cosX * sinZ);
    m[1][1] = (sinZ * temp1) + (cosX * cosZ);
    m[2][1] = sinX * cosY;
    m[0][2] = (cosZ * temp2) + (sinX * sinZ);
    m[1][2] = (sinZ * temp2) - (sinX * cosZ);
    m[2][2] = cosX * cosY;
    m[0][3] = 0.0f;
    m[1][3] = 0.0f;
    m[2][3] = 0.0f;
}

f32 mtx_sin(f32 x)
{
    if (x) {
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 0.0f;
}

static inline f32 safe_inv(f32 x)
{
    if (x >= 0.0f) {
        return 1.0f / (x + FLT_EPSILON);
    } else {
        return 1.0f / (x - FLT_EPSILON);
    }
}

void HSD_MtxSRT(Mtx m, Vec3* vec1, Quaternion* vec2, Vec3* vec3, Vec3* vec4)
{
    f32 vec1x_2;
    f32 vec1y_2;
    f32 vec1z_2;
    f32 vec1x_1;
    f32 vec1y_1;
    f32 vec1z_1;
    f32 vec1x;
    f32 vec1y;
    f32 vec1z;

    f32 sinX = mtx_sin(vec2->x);
    f32 cosX = mtx_cos(vec2->x);
    f32 sinY = mtx_sin(vec2->y);
    f32 cosY = mtx_cos(vec2->y);
    f32 sinZ = mtx_sin(vec2->z);
    f32 cosZ = mtx_cos(vec2->z);

    vec1x_2 = vec1x_1 = vec1x = vec1->x;
    vec1y_2 = vec1y_1 = vec1y = vec1->y;
    vec1z_2 = vec1z_1 = vec1z = vec1->z;

    if (vec4 != NULL) {
        f32 temp1 = safe_inv(vec4->x);
        f32 temp2 = safe_inv(vec4->y);
        f32 temp3 = safe_inv(vec4->z);

        vec1y_2 *= vec4->y * temp1;
        vec1z_2 *= vec4->z * temp1;
        vec1x_1 *= vec4->x * temp2;
        vec1z_1 *= vec4->z * temp2;
        vec1x *= vec4->x * temp3;
        vec1y *= vec4->y * temp3;
    }

    m[0][0] = cosZ * (vec1x_2 * cosY);
    m[1][0] = sinZ * (vec1x_1 * cosY);
    m[2][0] = -vec1x * sinY;
    m[0][1] = vec1y_2 * ((cosZ * (sinX * sinY)) - (cosX * sinZ));
    m[1][1] = vec1y_1 * ((sinZ * (sinX * sinY)) + (cosX * cosZ));
    m[2][1] = cosY * (vec1y * sinX);
    m[0][2] = vec1z_2 * ((cosZ * (cosX * sinY)) + (sinX * sinZ));
    m[1][2] = vec1z_1 * ((sinZ * (cosX * sinY)) - (sinX * cosZ));
    m[2][2] = cosY * (vec1z * cosX);
    m[0][3] = vec3->x;
    m[1][3] = vec3->y;
    m[2][3] = vec3->z;
}

void HSD_MtxSRTQuat(Mtx m, Vec3* scale, Quaternion* rotate, Vec3* translate,
                       Vec3* scl)
{
    Mtx temp;

    PSMTXScale(m, scale->x, scale->y, scale->z);
    PSMTXQuat(temp, rotate);

    if (scl != NULL) {
        f32 ix = safe_inv(scl->x);
        f32 iy = safe_inv(scl->y);
        f32 iz = safe_inv(scl->z);

        temp[0][1] *= scl->y * ix;
        temp[0][2] *= scl->y * ix;
        temp[1][0] *= scl->x * iy;
        temp[1][2] *= scl->z * iy;
        temp[2][0] *= scl->x * iz;
        temp[2][1] *= scl->y * iz;
    }

    PSMTXConcat(temp, m, m);

    m[0][3] = translate->x;
    m[1][3] = translate->y;
    m[2][3] = translate->z;
}

void HSD_MtxScaledAdd(Mtx arg0, Mtx arg1, Mtx dst, f32 scale)
{
    dst[0][0] = scale * arg0[0][0] + arg1[0][0];
    dst[0][1] = scale * arg0[0][1] + arg1[0][1];
    dst[0][2] = scale * arg0[0][2] + arg1[0][2];
    dst[0][3] = scale * arg0[0][3] + arg1[0][3];
    dst[1][0] = scale * arg0[1][0] + arg1[1][0];
    dst[1][1] = scale * arg0[1][1] + arg1[1][1];
    dst[1][2] = scale * arg0[1][2] + arg1[1][2];
    dst[1][3] = scale * arg0[1][3] + arg1[1][3];
    dst[2][0] = scale * arg0[2][0] + arg1[2][0];
    dst[2][1] = scale * arg0[2][1] + arg1[2][1];
    dst[2][2] = scale * arg0[2][2] + arg1[2][2];
    dst[2][3] = scale * arg0[2][3] + arg1[2][3];
}

void HSD_VecGetOrthogonal(Vec3* v, Vec3* out)
{
    Vec3 axis;

    if (v->x <= v->y) {
        if (v->x <= v->z) {
            axis.x = 1.0f;
            axis.z = axis.y = 0.0f;
            PSVECCrossProduct(&axis, v, out);
        } else {
            axis.x = 0.0f;
            axis.y = 0.0f;
            axis.z = 1.0f;
            PSVECCrossProduct(&axis, v, out);
        }
    } else if (v->y <= v->z) {
        axis.x = 0.0f;
        axis.y = 1.0f;
        axis.z = 0.0f;
        PSVECCrossProduct(&axis, v, out);
    } else {
        axis.x = 0.0f;
        axis.y = 0.0f;
        axis.z = 1.0f;
        PSVECCrossProduct(&axis, v, out);
    }
}

Vec3* HSD_VecAlloc(void)
{
    Vec3* vec = HSD_ObjAlloc(&HSD_VecAllocData);
    HSD_ASSERT(0x3CF, vec);
    return vec;
}

void HSD_VecFree(Vec3* vec)
{
    if (vec) {
        HSD_ObjFree(&HSD_VecAllocData, vec);
    }
}

void* HSD_MtxAlloc(void)
{
    MtxPtr mtx = HSD_ObjAlloc(&HSD_MtxAllocData);
    HSD_ASSERT(0x3EE, mtx);
    return mtx;
}

void HSD_MtxFree(void* mtx)
{
    if (mtx) {
        HSD_ObjFree(&HSD_MtxAllocData, mtx);
    }
}

HSD_ObjAllocData* HSD_VecGetAllocData(void)
{
    return &HSD_VecAllocData;
}

void HSD_VecInitAllocData(void)
{
    HSD_ObjAllocInit(&HSD_VecAllocData, sizeof(Vec3), 4);
}

HSD_ObjAllocData* HSD_MtxGetAllocData(void)
{
    return &HSD_MtxAllocData;
}

void HSD_MtxInitAllocData(void)
{
    HSD_ObjAllocInit(&HSD_MtxAllocData, sizeof(Mtx), 4);
}
