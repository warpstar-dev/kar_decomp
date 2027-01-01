// NOPREFIX
#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"

#define qr0 0

asm void PSMTXMultVec(register Mtx44 m, register const Vec3* src, register Vec3* dst)
{
    // clang-format off
    nofralloc
    psq_l f0, Vec3.x(src), 0, qr0
    psq_l f2, 0(m), 0, qr0
    psq_l f1, Vec3.z(src), 1, qr0
    ps_mul f4, f2, f0
    psq_l f3, 8(m), 0, qr0
    ps_madd f5, f3, f1, f4
    psq_l f8, 16(m), 0, qr0
    ps_sum0 f6, f5, f6, f5
    psq_l f9, 24(m), 0, qr0
    ps_mul f10, f8, f0
    psq_st f6, Vec3.x(dst), 1, qr0
    ps_madd f11, f9, f1, f10
    psq_l f2, 32(m), 0, qr0
    ps_sum0 f12, f11, f12, f11
    psq_l f3, 40(m), 0, qr0
    ps_mul f4, f2, f0
    psq_st f12, Vec3.y(dst), 1, qr0
    ps_madd f5, f3, f1, f4
    ps_sum0 f6, f5, f6, f5
    psq_st f6, Vec3.z(dst), 1, qr0
    blr
    // clang-format on
}

asm void PSMTXMultVecSR(register Mtx44 m, register const Vec3* src, register Vec3* dst)
{
    // clang-format off
    psq_l   f0, 0x0(m), 0, qr0
    psq_l   f6, Vec3.x(src), 0, qr0
    psq_l   f2, 0x10(m), 0, qr0
    ps_mul  f8, f0, f6
    psq_l   f4, 0x20(m), 0, qr0
    ps_mul  f10, f2, f6
    psq_l   f7, Vec3.z(src), 1, qr0
    ps_mul  f12, f4, f6
    psq_l   f3, 0x18(m), 0, qr0
    ps_sum0 f8, f8, f8, f8
    psq_l   f5, 0x28(m), 0, qr0
    ps_sum0 f10, f10, f10, f10
    psq_l   f1, 0x8(m), 0, qr0
    ps_sum0 f12, f12, f12, f12
    ps_madd f9, f1, f7, f8
    psq_st  f9, Vec3.x(dst), 1, qr0
    ps_madd f11, f3, f7, f10
    psq_st  f11, Vec3.y(dst), 1, qr0
    ps_madd f13, f5, f7, f12
    psq_st  f13, Vec3.z(dst), 1, qr0
    // clang-format on
}
