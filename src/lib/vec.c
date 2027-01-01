/* Dolphin SDK vector library. C_VECReflect per marioparty4. */

// NOPREFIX
#include "types.h"
#include "dolphin/mtx.h"

#define qr0 0

#include "dolphin/mtxtypes.h"
#include "dolphin/mtxtypes.h"

asm void PSVECAdd(register const Vec3* a, register const Vec3* b, register Vec3* c)
{
    // clang-format off
    psq_l f2, Vec3.x(a), 0, qr0
    psq_l f4, Vec3.x(b), 0, qr0
    ps_add f6, f2, f4
    psq_st f6, Vec3.x(c), 0, qr0
    psq_l f3, Vec3.z(a), 1, qr0
    psq_l f5, Vec3.z(b), 1, qr0
    ps_add f7, f3, f5
    psq_st f7, Vec3.z(c), 1, qr0
    // clang-format on
}

asm void PSVECSubtract(register const Vec3* a, register const Vec3* b, register Vec3* a_b)
{
    // clang-format off
    psq_l f2, Vec3.x(a), 0, qr0
    psq_l f4, Vec3.x(b), 0, qr0
    ps_sub f6, f2, f4
    psq_st f6, Vec3.x(a_b), 0, qr0
    psq_l f3, Vec3.z(a), 1, qr0
    psq_l f5, Vec3.z(b), 1, qr0
    ps_sub f7, f3, f5
    psq_st f7, Vec3.z(a_b), 1, qr0
    // clang-format on
}

asm void PSVECScale(register const Vec3* src, register Vec3* dst, register f32 mult)
{
    // clang-format off
    psq_l f0, Vec3.x(src), 0, qr0
    psq_l f2, Vec3.z(src), 1, qr0
    ps_muls0 f0, f0, mult
    psq_st f0, Vec3.x(dst), 0, qr0
    ps_muls0 f0, f2, mult
    psq_st f0, Vec3.z(dst), 1, qr0
    // clang-format on
}

void PSVECNormalize(register const Vec3* vec1, register Vec3* dst)
{
    register float c_half = 0.5f;
    register float c_three = 3.0f;
    register float v1_xy;
    register float v1_z;
    register float xx_zz;
    register float xx_yy;
    register float sqsum;
    register float rsqrt;
    register float nwork0;
    register float nwork1;

    // clang-format off
    asm {
        psq_l v1_xy, Vec3.x(vec1), 0, qr0
        ps_mul xx_yy, v1_xy, v1_xy
        psq_l v1_z, Vec3.z(vec1), 1, qr0
        ps_madd xx_zz, v1_z, v1_z, xx_yy
        ps_sum0 sqsum, xx_zz, v1_z, xx_yy
        frsqrte rsqrt, sqsum
        fmuls nwork0, rsqrt, rsqrt
        fmuls nwork1, rsqrt, c_half
        fnmsubs nwork0, nwork0, sqsum, c_three
        fmuls rsqrt, nwork0, nwork1
        ps_muls0 v1_xy, v1_xy, rsqrt
        psq_st v1_xy, Vec3.x(dst), 0, qr0
        ps_muls0 v1_z, v1_z, rsqrt
        psq_st v1_z, Vec3.z(dst), 1, qr0
    }
    // clang-format on
}

asm f32 PSVECSquareMag(const register Vec3* v)
{
    nofralloc
    psq_l f0, 0x0(r3), 0, qr0
    ps_mul f0, f0, f0
    lfs f1, 0x8(r3)
    ps_madd f1, f1, f1, f0
    ps_sum0 f1, f1, f0, f0
    blr
}

// NOPREFIX
#include "types.h"

asm f32 PSVECMag(const register Vec3* v)
{
    nofralloc
    lfs f4, 0.5f
    psq_l f0, 0x0(r3), 0, qr0
    ps_mul f0, f0, f0
    lfs f1, 0x8(r3)
    fsubs f2, f4, f4
    ps_madd f1, f1, f1, f0
    ps_sum0 f1, f1, f0, f0
    fcmpu cr0, f1, f2
    beq L_40
    frsqrte f0, f1
    lfs f3, 3.0f
    fmuls f2, f0, f0
    fmuls f0, f0, f4
    fnmsubs f2, f2, f1, f3
    fmuls f0, f2, f0
    fmuls f1, f1, f0
L_40:
    blr
}

asm f32 PSVECDotProduct(register const Vec3* vec1, register const Vec3* vec2)
{
    // clang-format off
    psq_l f2, Vec3.y(vec1), 0, qr0
    psq_l f3, Vec3.y(vec2), 0, qr0
    ps_mul f2, f2, f3
    psq_l f5, Vec3.x(vec1), 0, qr0
    psq_l f4, Vec3.x(vec2), 0, qr0
    ps_madd f3, f5, f4, f2
    ps_sum0 f1, f3, f2, f2
    // clang-format on
}

asm void PSVECCrossProduct(register const Vec3* vec1, register const Vec3* vec2,
                           register Vec3* dst)
{
    // clang-format off
    psq_l f1, Vec3.x(vec2), 0, qr0
    lfs f2, Vec3.z(vec1)
    psq_l f0, Vec3.x(vec1), 0, qr0
    ps_merge10 f6, f1, f1
    lfs f3, Vec3.z(vec2)
    ps_mul f4, f1, f2
    ps_muls0 f7, f1, f0
    ps_msub f5, f0, f3, f4
    ps_msub f8, f0, f6, f7
    ps_merge11 f9, f5, f5
    ps_merge01 f10, f5, f8
    psq_st f9, Vec3.x(dst), 1, qr0
    ps_neg f10, f10
    psq_st f10, Vec3.y(dst), 0, qr0
    // clang-format on
}

// NOPREFIX
#include "types.h"

void PSVECReflect(const Vec3* src, const Vec3* normal, Vec3* dst)
{
    f32 cosA;
    f32 zero = 0.0f;
    Vec3 uI;
    Vec3 uN;

    uI.x = -src->x;
    uI.y = -src->y;
    uI.z = -src->z;
    PSVECNormalize(&uI, &uI);
    PSVECNormalize((Vec3*)normal, &uN);
    cosA = PSVECDotProduct(&uI, &uN);
    dst->x = uN.x * 2.0f * cosA - uI.x;
    dst->y = uN.y * 2.0f * cosA - uI.y;
    dst->z = uN.z * 2.0f * cosA - uI.z;
    PSVECNormalize(dst, dst);
    (void)zero;
}

asm f32 PSVECSquareDistance(const register Vec3* a, const register Vec3* b)
{
    nofralloc
    psq_l f0, 0x4(r3), 0, qr0
    psq_l f1, 0x4(r4), 0, qr0
    ps_sub f2, f0, f1
    psq_l f0, 0x0(r3), 0, qr0
    psq_l f1, 0x0(r4), 0, qr0
    ps_mul f2, f2, f2
    ps_sub f0, f0, f1
    ps_madd f1, f0, f0, f2
    ps_sum0 f1, f1, f2, f2
    blr
}

#include "types.h"

asm f32 PSVECDistance(const register Vec3* a, const register Vec3* b) {
    nofralloc
    psq_l f0, 0x4(r3), 0, 0
    psq_l f1, 0x4(r4), 0, 0
    ps_sub f2, f0, f1
    psq_l f0, 0x0(r3), 0, 0
    psq_l f1, 0x0(r4), 0, 0
    ps_mul f2, f2, f2
    ps_sub f0, f0, f1
    lfs f3, 0.5f
    ps_madd f1, f0, f0, f2
    fsubs f0, f3, f3
    ps_sum0 f1, f1, f2, f2
    fcmpu cr0, f0, f1
    beq L_50
    lfs f4, 3.0f
    frsqrte f0, f1
    fmuls f2, f0, f0
    fmuls f0, f0, f3
    fnmsubs f2, f2, f1, f4
    fmuls f0, f2, f0
    fmuls f1, f1, f0
L_50:
    blr
}

