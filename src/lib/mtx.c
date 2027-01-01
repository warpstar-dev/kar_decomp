// NOPREFIX
#include "types.h"

#define qr0 0

#include "dolphin/mtxtypes.h"
#include "dolphin/mtxtypes.h"
#include "msl/math.h"
#include "dolphin/mtx.h"

// Pooled .sdata2 constants: declared value-less here so use sites compile to a
// named SDA21 load (as in the original build, where these lived in another TU),
// then defined at the bottom of this file.
extern const f32 mtx_one;
extern const f32 mtx_zero;
extern const f32 mtx_half;
extern const f32 mtx_three;
extern const f32 mtx_neg_one;
extern const f32 mtx_deg_to_rad[2];

static f32 Unit01[2] = { 0.0f, 1.0f };

void PSMTXIdentity(register Mtx m)
{
    // clang-format off
    register f32 c_zero = mtx_zero;
    register f32 c_one = mtx_one;
    register f32 c_01;
    register f32 c_10;

    asm {
        psq_st c_zero, 8(m), 0, qr0
        ps_merge01 c_01, c_zero, c_one
        psq_st c_zero, 24(m), 0, qr0
        ps_merge10 c_10, c_one, c_zero
        psq_st c_zero, 32(m), 0, qr0
        psq_st c_01, 16(m), 0, qr0
        psq_st c_10, 0(m), 0, qr0
        psq_st c_10, 40(m), 0, qr0
    }
    // clang-format on
}

void PSMTXCopy(register Mtx src, register Mtx dst)
{
    // clang-format off
    asm {
    psq_l f0, 0(src), 0, qr0
    psq_st f0, 0(dst), 0, qr0
    psq_l f1, 8(src), 0, qr0
    psq_st f1, 8(dst), 0, qr0
    psq_l f2, 16(src), 0, qr0
    psq_st f2, 16(dst), 0, qr0
    psq_l f3, 24(src), 0, qr0
    psq_st f3, 24(dst), 0, qr0
    psq_l f4, 32(src), 0, qr0
    psq_st f4, 32(dst), 0, qr0
    psq_l f5, 40(src), 0, qr0
    psq_st f5, 40(dst), 0, qr0
    }
    // clang-format on
}

asm void PSMTXConcat(register Mtx mA, register Mtx mB, register Mtx mAB)
{
    // clang-format off
    nofralloc
    stwu r1, -64(r1)
    psq_l f0, 0(mA), 0, qr0
    stfd f14, 8(r1)
    psq_l f6, 0(mB), 0, qr0
    lis r6, Unit01@ha
    psq_l f7, 8(mB), 0, qr0
    stfd f15, 16(r1)
    addi r6, r6, Unit01@l
    stfd f31, 40(r1)
    psq_l f8, 16(mB), 0, qr0
    ps_muls0 f12, f6, f0
    psq_l f2, 16(mA), 0, qr0
    ps_muls0 f13, f7, f0
    psq_l f31, 0(r6), 0, qr0
    ps_muls0 f14, f6, f2
    psq_l f9, 24(mB), 0, qr0
    ps_muls0 f15, f7, f2
    psq_l f1, 8(mA), 0, qr0
    ps_madds1 f12, f8, f0, f12
    psq_l f3, 24(mA), 0, qr0
    ps_madds1 f14, f8, f2, f14
    psq_l f10, 32(mB), 0, qr0
    ps_madds1 f13, f9, f0, f13
    psq_l f11, 40(mB), 0, qr0
    ps_madds1 f15, f9, f2, f15
    psq_l f4, 32(mA), 0, qr0
    psq_l f5, 40(mA), 0, qr0
    ps_madds0 f12, f10, f1, f12
    ps_madds0 f13, f11, f1, f13
    ps_madds0 f14, f10, f3, f14
    ps_madds0 f15, f11, f3, f15
    psq_st f12, 0(mAB), 0, qr0
    ps_muls0 f2, f6, f4
    ps_madds1 f13, f31, f1, f13
    ps_muls0 f0, f7, f4
    psq_st f14, 16(mAB), 0, qr0
    ps_madds1 f15, f31, f3, f15
    psq_st f13, 8(mAB), 0, qr0
    ps_madds1 f2, f8, f4, f2
    ps_madds1 f0, f9, f4, f0
    ps_madds0 f2, f10, f5, f2
    lfd f14, 8(r1)
    psq_st f15, 24(mAB), 0, qr0
    ps_madds0 f0, f11, f5, f0
    psq_st f2, 32(mAB), 0, qr0
    ps_madds1 f0, f31, f5, f0
    lfd f15, 16(r1)
    psq_st f0, 40(mAB), 0, qr0
    lfd f31, 40(r1)
    addi r1, r1, 64
    blr
    // clang-format on
}

void PSMTXTranspose(register Mtx src, register Mtx xPose)
{
    // clang-format off
    register f32 c_zero = mtx_zero;
    register f32 row0a;
    register f32 row1a;
    register f32 row0b;
    register f32 row1b;
    register f32 trns0;
    register f32 trns1;
    register f32 trns2;

    asm {
        psq_l row0a, 0(src), 0, qr0
    }
    xPose[2][3] = c_zero;
    asm {
        psq_l row1a, 16(src), 0, qr0
        ps_merge00 trns0, row0a, row1a
        psq_l row0b, 8(src), 1, qr0
        ps_merge11 trns1, row0a, row1a
        psq_l row1b, 24(src), 1, qr0
        psq_st trns0, 0(xPose), 0, qr0
        psq_l row0a, 32(src), 0, qr0
        ps_merge00 trns2, row0b, row1b
        psq_st trns1, 16(xPose), 0, qr0
        ps_merge00 trns0, row0a, c_zero
        psq_st trns2, 32(xPose), 0, qr0
        ps_merge10 trns1, row0a, c_zero
        psq_st trns0, 8(xPose), 0, qr0
    }
    row0b = src[2][2];
    asm {
        psq_st trns1, 24(xPose), 0, qr0
    }
    xPose[2][2] = row0b;
    // clang-format on
}

u32 PSMTXInverse(register Mtx src, register Mtx inv)
{
    // clang-format off
    asm {
    psq_l f0, 0x0(r3), 1, qr0
    psq_l f1, 0x4(r3), 0, qr0
    psq_l f2, 0x10(r3), 1, qr0
    ps_merge10 f6, f1, f0
    psq_l f3, 0x14(r3), 0, qr0
    psq_l f4, 0x20(r3), 1, qr0
    ps_merge10 f7, f3, f2
    psq_l f5, 0x24(r3), 0, qr0
    ps_mul f11, f3, f6
    ps_mul f13, f5, f7
    ps_merge10 f8, f5, f4
    ps_msub f11, f1, f7, f11
    ps_mul f12, f1, f8
    ps_msub f13, f3, f8, f13
    ps_mul f10, f3, f4
    ps_msub f12, f5, f6, f12
    ps_mul f9, f0, f5
    ps_mul f8, f1, f2
    ps_sub f6, f6, f6
    ps_msub f10, f2, f5, f10
    ps_mul f7, f0, f13
    ps_msub f9, f1, f4, f9
    ps_madd f7, f2, f12, f7
    ps_msub f8, f0, f3, f8
    ps_madd f7, f4, f11, f7
    ps_cmpo0 cr0, f7, f6
    bne skip_return
    li r3, 0
    blr
skip_return:
    fres f0, f7
    ps_add f6, f0, f0
    ps_mul f5, f0, f0
    ps_nmsub f0, f7, f5, f6
    lfs f1, 0xc(r3)
    ps_muls0 f13, f13, f0
    lfs f2, 0x1c(r3)
    ps_muls0 f12, f12, f0
    lfs f3, 0x2c(r3)
    ps_muls0 f11, f11, f0
    ps_merge00 f5, f13, f12
    ps_muls0 f10, f10, f0
    ps_merge11 f4, f13, f12
    ps_muls0 f9, f9, f0
    psq_st f5, 0x0(r4), 0, qr0
    ps_mul f6, f13, f1
    psq_st f4, 0x10(r4), 0, qr0
    ps_muls0 f8, f8, f0
    ps_madd f6, f12, f2, f6
    psq_st f10, 0x20(r4), 1, qr0
    ps_nmadd f6, f11, f3, f6
    psq_st f9, 0x24(r4), 1, qr0
    ps_mul f7, f10, f1
    ps_merge00 f5, f11, f6
    psq_st f8, 0x28(r4), 1, qr0
    ps_merge11 f4, f11, f6
    psq_st f5, 0x8(r4), 0, qr0
    ps_madd f7, f9, f2, f7
    psq_st f4, 0x18(r4), 0, qr0
    ps_nmadd f7, f8, f3, f7
    li r3, 1
    psq_st f7, 0x2c(r4), 1, qr0
    }
    // clang-format on
}

u32 PSMTXInvXpose(const register Mtx src, register Mtx invX)
{
    // clang-format off
    asm {
    psq_l f0, 0x0(r3), 1, qr0
    psq_l f1, 0x4(r3), 0, qr0
    psq_l f2, 0x10(r3), 1, qr0
    ps_merge10 f6, f1, f0
    psq_l f3, 0x14(r3), 0, qr0
    psq_l f4, 0x20(r3), 1, qr0
    ps_merge10 f7, f3, f2
    psq_l f5, 0x24(r3), 0, qr0
    ps_mul f11, f3, f6
    ps_merge10 f8, f5, f4
    ps_mul f13, f5, f7
    ps_msub f11, f1, f7, f11
    ps_mul f12, f1, f8
    ps_msub f13, f3, f8, f13
    ps_msub f12, f5, f6, f12
    ps_mul f10, f3, f4
    ps_mul f9, f0, f5
    ps_mul f8, f1, f2
    ps_msub f10, f2, f5, f10
    ps_msub f9, f1, f4, f9
    ps_msub f8, f0, f3, f8
    ps_mul f7, f0, f13
    ps_sub f1, f1, f1
    ps_madd f7, f2, f12, f7
    ps_madd f7, f4, f11, f7
    ps_cmpo0 cr0, f7, f1
    bne L_74
    li r3, 0x0
    blr
L_74:
    fres f0, f7
    psq_st f1, 0xc(r4), 1, qr0
    ps_add f6, f0, f0
    ps_mul f5, f0, f0
    psq_st f1, 0x1c(r4), 1, qr0
    ps_nmsub f0, f7, f5, f6
    psq_st f1, 0x2c(r4), 1, qr0
    ps_muls0 f13, f13, f0
    ps_muls0 f12, f12, f0
    ps_muls0 f11, f11, f0
    psq_st f13, 0x0(r4), 0, qr0
    psq_st f12, 0x10(r4), 0, qr0
    ps_muls0 f10, f10, f0
    ps_muls0 f9, f9, f0
    psq_st f11, 0x20(r4), 0, qr0
    psq_st f10, 0x8(r4), 1, qr0
    ps_muls0 f8, f8, f0
    li r3, 0x1
    psq_st f9, 0x18(r4), 1, qr0
    psq_st f8, 0x28(r4), 1, qr0
    }
    // clang-format on
}

void PSMTXRotRad(Mtx m, char axis, f32 rad)
{
    f32 sinA;
    f32 cosA;

    sinA = sinf(rad);
    cosA = cosf(rad);
    PSMTXRotTrig(m, axis, sinA, cosA);
}

void PSMTXRotTrig(register Mtx m, register char axis, register f32 sinA, register f32 cosA)
{
    // clang-format off
    asm {
    frsp f5, f1
    frsp f4, f2
    lfs f0, mtx_zero(r0)
    lfs f1, mtx_one(r0)
    ori r0, r4, 0x20
    ps_neg f2, f5
    cmplwi r0, 0x78
    beq L_34
    cmplwi r0, 0x79
    beq L_5c
    cmplwi r0, 0x7a
    beq L_88
    b L_ac
L_34:
    psq_st f1, 0x0(r3), 1, qr0
    psq_st f0, 0x4(r3), 0, qr0
    ps_merge00 f3, f5, f4
    psq_st f0, 0xc(r3), 0, qr0
    ps_merge00 f1, f4, f2
    psq_st f0, 0x1c(r3), 0, qr0
    psq_st f0, 0x2c(r3), 1, qr0
    psq_st f3, 0x24(r3), 0, qr0
    psq_st f1, 0x14(r3), 0, qr0
    b L_ac
L_5c:
    ps_merge00 f3, f4, f0
    ps_merge00 f1, f0, f1
    psq_st f0, 0x18(r3), 0, qr0
    psq_st f3, 0x0(r3), 0, qr0
    ps_merge00 f2, f2, f0
    ps_merge00 f0, f5, f0
    psq_st f3, 0x28(r3), 0, qr0
    psq_st f1, 0x10(r3), 0, qr0
    psq_st f0, 0x8(r3), 0, qr0
    psq_st f2, 0x20(r3), 0, qr0
    b L_ac
L_88:
    psq_st f0, 0x8(r3), 0, qr0
    ps_merge00 f3, f5, f4
    ps_merge00 f2, f4, f2
    psq_st f0, 0x18(r3), 0, qr0
    psq_st f0, 0x20(r3), 0, qr0
    ps_merge00 f1, f1, f0
    psq_st f3, 0x10(r3), 0, qr0
    psq_st f2, 0x0(r3), 0, qr0
    psq_st f1, 0x28(r3), 0, qr0
L_ac:
    }
    // clang-format on
}

static void __PSMTXRotAxisRadInternal(register Mtx m, const register Vec3* axis, register f32 sT, register f32 cT)
{
    // clang-format off
    asm {
    lfs f10, mtx_half(r0)
    lfs f9, mtx_three(r0)
    frsp f11, f2
    psq_l f2, 0x0(r4), 0, qr0
    frsp f12, f1
    lfs f3, 0x8(r4)
    ps_mul f4, f2, f2
    fadds f8, f10, f10
    ps_madd f5, f3, f3, f4
    fsubs f1, f10, f10
    ps_sum0 f6, f5, f3, f4
    fsubs f0, f8, f11
    frsqrte f7, f6
    fmuls f4, f7, f7
    fmuls f5, f7, f10
    fnmsubs f4, f4, f6, f9
    fmuls f7, f4, f5
    ps_merge00 f11, f11, f11
    ps_muls0 f2, f2, f7
    ps_muls0 f3, f3, f7
    ps_muls0 f6, f2, f0
    ps_muls0 f10, f2, f12
    ps_muls0 f7, f3, f0
    ps_muls1 f5, f6, f2
    ps_muls0 f4, f6, f2
    ps_muls0 f6, f6, f3
    fnmsubs f0, f3, f12, f5
    fmadds f8, f3, f12, f5
    ps_neg f2, f10
    ps_sum0 f9, f6, f1, f10
    ps_sum0 f4, f4, f0, f11
    ps_sum1 f5, f11, f8, f5
    ps_sum0 f0, f2, f1, f6
    psq_st f9, 0x8(r3), 0, qr0
    ps_sum0 f2, f6, f6, f2
    psq_st f4, 0x0(r3), 0, qr0
    ps_muls0 f7, f7, f3
    psq_st f5, 0x10(r3), 0, qr0
    ps_sum1 f6, f10, f2, f6
    psq_st f0, 0x18(r3), 0, qr0
    ps_sum0 f7, f7, f1, f11
    psq_st f6, 0x20(r3), 0, qr0
    psq_st f7, 0x28(r3), 0, qr0
    }
    // clang-format on
}

void PSMTXRotAxisRad(Mtx m, const Vec3* axis, f32 rad)
{
    f32 sinT;
    f32 cosT;

    sinT = sinf(rad);
    cosT = cosf(rad);
    __PSMTXRotAxisRadInternal(m, axis, sinT, cosT);
}

void PSMTXTrans(register Mtx m, register f32 xT, register f32 yT,
                   register f32 zT)
{
    // clang-format off
    register f32 c0 = mtx_zero;
    register f32 c1 = mtx_one;

    m[0][3] = xT;
    m[1][3] = yT;
    asm {
        psq_st c0,  4(m), 0, qr0
        psq_st c0, 32(m), 0, qr0
    }
    m[1][0] = c0;
    m[1][1] = c1;
    m[1][2] = c0;
    m[2][2] = c1;
    m[2][3] = zT;
    m[0][0] = c1;
    // clang-format on
}

void PSMTXScale(register Mtx m, register f32 xS, register f32 yS,
                    register f32 zS)
{
    // clang-format off
    asm {
    lfs f0, mtx_zero(r0)
    stfs f1, 0x0(r3)
    psq_st f0, 0x4(r3), 0, qr0
    psq_st f0, 0xc(r3), 0, qr0
    stfs f2, 0x14(r3)
    psq_st f0, 0x18(r3), 0, qr0
    psq_st f0, 0x20(r3), 0, qr0
    stfs f3, 0x28(r3)
    stfs f0, 0x2c(r3)
    }
    // clang-format on
}

void PSMTXQuat(register Mtx m, register const Quaternion* q)
{
    // clang-format off
    register f32 c_zero, c_one, c_two, scale;
    register f32 tmp0, tmp1, tmp2, tmp3, tmp4;
    register f32 tmp5, tmp6, tmp7, tmp8, tmp9;

    c_one = mtx_one;
    asm {
        psq_l       tmp0, 0(q), 0, 0
        psq_l       tmp1, 8(q), 0, 0
        fsubs       c_zero, c_one, c_one
        fadds       c_two, c_one, c_one
        ps_mul      tmp2, tmp0, tmp0
        ps_merge10  tmp5, tmp0, tmp0
        ps_madd     tmp4, tmp1, tmp1, tmp2
        ps_mul      tmp3, tmp1, tmp1
        ps_sum0     scale, tmp4, tmp4, tmp4
        ps_muls1    tmp7, tmp5, tmp1
        fres        tmp9, scale
        ps_sum1     tmp4, tmp3, tmp4, tmp2
        ps_nmsub    scale, scale, tmp9, c_two
        ps_muls1    tmp6, tmp1, tmp1
        ps_mul      scale, tmp9, scale
        ps_sum0     tmp2, tmp2, tmp2, tmp2
        fmuls       scale, scale, c_two
        ps_madd     tmp8, tmp0, tmp5, tmp6
        ps_msub     tmp6, tmp0, tmp5, tmp6
        psq_st      c_zero, 12(m), 1, 0
        ps_nmsub    tmp2, tmp2, scale, c_one
        ps_nmsub    tmp4, tmp4, scale, c_one
        psq_st      c_zero, 44(m), 1, 0
        ps_mul      tmp8, tmp8, scale
        ps_mul      tmp6, tmp6, scale
        psq_st      tmp2, 40(m), 1, 0
        ps_madds0   tmp5, tmp0, tmp1, tmp7
        ps_merge00  tmp1, tmp8, tmp4
        ps_nmsub    tmp7, tmp7, c_two, tmp5
        ps_merge10  tmp0, tmp4, tmp6
        psq_st      tmp1, 16(m), 0, 0
        ps_mul      tmp5, tmp5, scale
        ps_mul      tmp7, tmp7, scale
        psq_st      tmp0,  0(m), 0, 0
        psq_st      tmp5,  8(m), 1, 0
        ps_merge10  tmp3, tmp7, c_zero
        ps_merge01  tmp9, tmp7, tmp5
        psq_st      tmp3, 24(m), 0, 0
        psq_st      tmp9, 32(m), 0, 0
    }
    // clang-format on
}

void C_MTXLookAt(Mtx m, const Vec3* camPos, const Vec3* camUp, const Vec3* target)
{
    Vec3 vLook;
    Vec3 vRight;
    Vec3 vUp;

    vLook.x = camPos->x - target->x;
    vLook.y = camPos->y - target->y;
    vLook.z = camPos->z - target->z;
    PSVECNormalize(&vLook, &vLook);

    PSVECCrossProduct(camUp, &vLook, &vRight);
    PSVECNormalize(&vRight, &vRight);
    PSVECCrossProduct(&vLook, &vRight, &vUp);

    m[0][0] = vRight.x;
    m[0][1] = vRight.y;
    m[0][2] = vRight.z;
    m[0][3] = -((camPos->z * vRight.z) +
                ((camPos->x * vRight.x) + (camPos->y * vRight.y)));

    m[1][0] = vUp.x;
    m[1][1] = vUp.y;
    m[1][2] = vUp.z;
    m[1][3] =
        -((camPos->z * vUp.z) + ((camPos->x * vUp.x) + (camPos->y * vUp.y)));

    m[2][0] = vLook.x;
    m[2][1] = vLook.y;
    m[2][2] = vLook.z;
    m[2][3] = -((camPos->z * vLook.z) +
                ((camPos->x * vLook.x) + (camPos->y * vLook.y)));
}

/* 0x805E58C0 (2.0f) is the anonymous literal of LightFrustum/LightOrtho (named 2.0f gives the wrong fmuls operand order), so 0x58B0-0x58BC must be emitted before LightFrustum; the reads after the definitions go through a cast so they are not const-folded into extra pool entries. */
__declspec(section ".sdata2") const f32 mtx_one = 1.0f;
__declspec(section ".sdata2") const f32 mtx_zero = 0.0f;
__declspec(section ".sdata2") const f32 mtx_half = 0.5f;
__declspec(section ".sdata2") const f32 mtx_three = 3.0f;
#define mtx_one (*(const f32*)&mtx_one)
#define mtx_zero (*(const f32*)&mtx_zero)
#define mtx_half (*(const f32*)&mtx_half)

void C_MTXLightFrustum(Mtx m, f32 t, f32 b, f32 l, f32 r, f32 n, f32 scaleS, f32 scaleT, f32 transS, f32 transT)
{
    f32 tmp;
    f32 tmp2;

    tmp = mtx_one / (r - l);
    m[0][0] = (scaleS * (2.0f * n * tmp));
    m[0][1] = mtx_zero;
    m[0][2] = (scaleS * ((r + l) * tmp)) - transS;
    m[0][3] = mtx_zero;
    tmp2 = mtx_one / (t - b);
    m[1][0] = mtx_zero;
    m[1][1] = (scaleT * (2.0f * n * tmp2));
    m[1][2] = (scaleT * ((t + b) * tmp2)) - transT;
    m[1][3] = mtx_zero;
    m[2][0] = mtx_zero;
    m[2][1] = mtx_zero;
    m[2][2] = mtx_neg_one;
    m[2][3] = mtx_zero;
}

void C_MTXLightPerspective(Mtx m, f32 fovY, f32 aspect, f32 scaleS, f32 scaleT,
                         f32 transS, f32 transT)
{
    f32 angle;
    f32 cot;

    angle = (mtx_half * fovY);
    angle = mtx_deg_to_rad[0] * angle;
    cot = mtx_one / tanf(angle);
    m[0][0] = (scaleS * (cot / aspect));
    m[0][1] = mtx_zero;
    m[0][2] = -transS;
    m[0][3] = mtx_zero;
    m[1][0] = mtx_zero;
    m[1][1] = (cot * scaleT);
    m[1][2] = -transT;
    m[1][3] = mtx_zero;
    m[2][0] = mtx_zero;
    m[2][1] = mtx_zero;
    m[2][2] = mtx_neg_one;
    m[2][3] = mtx_zero;
}

void C_MTXLightOrtho(Mtx m, f32 t, f32 b, f32 l, f32 r, f32 scaleS, f32 scaleT,
                      f32 transS, f32 transT)
{
    f32 tmp;

    tmp = mtx_one / (r - l);
    m[0][0] = (2.0f * tmp) * scaleS;
    m[0][1] = mtx_zero;
    m[0][2] = mtx_zero;
    m[0][3] = transS + scaleS * (tmp * -(r + l));

    tmp = mtx_one / (t - b);
    m[1][0] = mtx_zero;
    m[1][1] = (2.0f * tmp) * scaleT;
    m[1][2] = mtx_zero;
    m[1][3] = transT + scaleT * (tmp * -(t + b));

    m[2][0] = mtx_zero;
    m[2][1] = mtx_zero;
    m[2][2] = mtx_zero;
    m[2][3] = mtx_one;
}

__declspec(section ".sdata2") const f32 mtx_neg_one = -1.0f;
__declspec(section ".sdata2") const f32 mtx_deg_to_rad[2] = { 0.017453292f, 0.0f };
