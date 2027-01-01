/* GX fog / blend / pixel-format state */
#include "types.h"
#include "dolphin/gx/GXStruct.h"

#include "dolphin/gx/__gx.h"

#include "dolphin/gxcolor.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/gx.h"

#define GX_SET_REG(reg, x, st, end) \
    ((reg) = __rlwimi((reg), (x), 31 - (end), (st), (end)))
#define SET_REG_FIELD2(reg, size, shift, val) \
    ((reg) = __rlwimi((reg), (val), (shift), 32 - (shift) - (size), 31 - (shift)))

void GXSetFog(int type, f32 startz, f32 endz, f32 nearz, f32 farz, GXColor color)
{
    u32 fogclr;
    u32 fog0;
    u32 fog1;
    u32 fog2;
    u32 fog3;
    f32 A;
    f32 B;
    f32 B_mant;
    f32 C;
    f32 a;
    f32 c;
    u32 B_expn;
    u32 b_m;
    u32 b_s;
    u32 a_hex;
    u32 c_hex;
    u32 fsel;
    u32 proj;

    fog1 = 0;
    fog2 = 0;
    fsel = type & 7;
    proj = (type >> 3) & 1;

    if (proj) {
        if (farz == nearz || endz == startz) {
            a = 0.0f;
            c = 0.0f;
        } else {
            A = 1.0f / (endz - startz);
            a = A * (farz - nearz);
            c = A * (startz - nearz);
        }
    } else {
        if (farz == nearz || endz == startz) {
            A = 0.0f;
            B = 0.5f;
            C = 0.0f;
        } else {
            A = (farz * nearz) / ((farz - nearz) * (endz - startz));
            B = farz / (farz - nearz);
            C = startz / (endz - startz);
        }

        B_mant = B;
        B_expn = 0;
        while (B_mant > 1.0) {
            B_mant *= 0.5f;
            B_expn++;
        }
        while (B_mant > 0.0f && B_mant < 0.5) {
            B_mant *= 2.0f;
            B_expn--;
        }

        a = A / (f32)(1 << (B_expn + 1));
        b_m = 8388638.0f * B_mant;
        b_s = B_expn + 1;
        c = C;

        SET_REG_FIELD(0x94, fog1, 24, 0, b_m);
        SET_REG_FIELD(0x95, fog1, 8, 24, 0xEF);

        SET_REG_FIELD(0x98, fog2, 5, 0, b_s);
        SET_REG_FIELD(0x99, fog2, 8, 24, 0xF0);
    }

    a_hex = *(u32*)&a;
    c_hex = *(u32*)&c;

    fog0 = 0;
    SET_REG_FIELD(0xA0, fog0, 11, 0, (a_hex >> 12) & 0x7FF);
    SET_REG_FIELD(0xA1, fog0, 8, 11, (a_hex >> 23) & 0xFF);
    SET_REG_FIELD(0xA2, fog0, 1, 19, (a_hex >> 31));
    SET_REG_FIELD(0xA3, fog0, 8, 24, 0xEE);

    fog3 = 0;
    SET_REG_FIELD(0xA6, fog3, 11, 0, (c_hex >> 12) & 0x7FF);
    SET_REG_FIELD(0xA7, fog3, 8, 11, (c_hex >> 23) & 0xFF);
    SET_REG_FIELD(0xA8, fog3, 1, 19, (c_hex >> 31));
    SET_REG_FIELD(0xA9, fog3, 1, 20, proj);
    SET_REG_FIELD(0xAA, fog3, 3, 21, fsel);
    SET_REG_FIELD(0xAB, fog3, 8, 24, 0xF1);

    fogclr = 0;
    SET_REG_FIELD(0xAE, fogclr, 8, 0, color.b);
    SET_REG_FIELD(0xAF, fogclr, 8, 8, color.g);
    SET_REG_FIELD(0xB0, fogclr, 8, 16, color.r);
    SET_REG_FIELD(0xB1, fogclr, 8, 24, 0xF2);

    GX_WRITE_RAS_REG(fog0);
    GX_WRITE_RAS_REG(fog1);
    GX_WRITE_RAS_REG(fog2);
    GX_WRITE_RAS_REG(fog3);
    GX_WRITE_RAS_REG(fogclr);
    gx->bpSentNot = 0;
}

static inline float sqrtf(float x)
{
    static const double _half = .5;
    static const double _three = 3.0;
    volatile float y;
    if (x > 0.0f) {
        double guess = __frsqrte((double)x);
        guess = _half * guess * (_three - guess * guess * x);
        guess = _half * guess * (_three - guess * guess * x);
        guess = _half * guess * (_three - guess * guess * x);
        y = (float)(x * guess);
        return y;
    }
    return x;
}

/* from ac-decomp src/static/dolphin/gx/GXPixel.c */
void GXInitFogAdjTable(GXFogAdjTable* table, u16 width, f32 projmtx[4][4])
{
    f32 xi;
    f32 iw;
    f32 rangeVal;
    f32 nearZ;
    f32 sideX;
    u32 i;

    if (0.0 == projmtx[3][3]) {
        nearZ = projmtx[2][3] / (projmtx[2][2] - 1.0f);
        sideX = (nearZ * (1.0f + projmtx[0][2])) / projmtx[0][0];
    } else {
        nearZ = (1.0f + projmtx[2][3]) / projmtx[2][2];
        sideX = -(projmtx[0][3] - 1.0f) / projmtx[0][0];
    }
    iw = 2.0f / width;
    for (i = 0; i < 10; i++) {
        xi = (i + 1) << 5;
        xi *= iw;
        xi *= sideX;
        rangeVal = sqrtf(1.0f + ((xi * xi) / (nearZ * nearZ)));
        table->r[i] = (u32)(256.0f * rangeVal) & 0xFFF;
    }
}

void GXSetFogRangeAdj(GXBool enable, u16 center, GXFogAdjTable* table)
{
    u32 i;
    u32 range_adj;
    u32 range_c;

    if (enable) {
        for (i = 0; i < 10; i += 2) {
            range_adj = 0;
            SET_REG_FIELD(0x10D, range_adj, 12, 0, table->r[i]);
            SET_REG_FIELD(0x10E, range_adj, 12, 12, table->r[i + 1]);
            SET_REG_FIELD(0x10F, range_adj, 8, 24, (i >> 1) + 0xE9);
            GX_WRITE_RAS_REG(range_adj);
        }
    }
    range_c = 0;
    SET_REG_FIELD(0x115, range_c, 10, 0, center + 342);
    SET_REG_FIELD(0x116, range_c, 1, 10, enable);
    SET_REG_FIELD(0x117, range_c, 8, 24, 0xE8);
    GX_WRITE_RAS_REG(range_c);
    gx->bpSentNot = 0;
}

void GXSetBlendMode(int type, int src_factor, int dst_factor, int op)
{
    u32 reg;

    reg = gx->cmode0;
    SET_REG_FIELD2(reg, 1, 11, (type == 3));
    SET_REG_FIELD2(reg, 1, 0, type);
    SET_REG_FIELD2(reg, 1, 1, (type == 2));
    SET_REG_FIELD2(reg, 4, 12, op);
    SET_REG_FIELD2(reg, 3, 8, src_factor);
    SET_REG_FIELD2(reg, 3, 5, dst_factor);
    GX_WRITE_RAS_REG(reg);
    gx->cmode0 = reg;
    gx->bpSentNot = 0;
}

void GXSetColorUpdate(GXBool update_enable)
{
    u32 reg;

    reg = gx->cmode0;
    SET_REG_FIELD2(reg, 1, 3, update_enable);
    GX_WRITE_RAS_REG(reg);
    gx->cmode0 = reg;
    gx->bpSentNot = 0;
}

void GXSetAlphaUpdate(GXBool update_enable)
{
    u32 reg;

    reg = gx->cmode0;
    SET_REG_FIELD2(reg, 1, 4, update_enable);
    GX_WRITE_RAS_REG(reg);
    gx->cmode0 = reg;
    gx->bpSentNot = 0;
}

void GXSetZMode(GXBool compare_enable, int func, GXBool update_enable)
{
    u32 reg;

    reg = gx->zmode;
    SET_REG_FIELD2(reg, 1, 0, compare_enable);
    SET_REG_FIELD2(reg, 3, 1, func);
    SET_REG_FIELD2(reg, 1, 4, update_enable);
    GX_WRITE_RAS_REG(reg);
    gx->zmode = reg;
    gx->bpSentNot = 0;
}

#define GX_SET_REG(reg, x, st, end) \
    ((reg) = __rlwimi((reg), (x), 31 - (end), (st), (end)))

void GXSetZCompLoc(GXBool before_tex)
{
    SET_REG_FIELD(0x17D, gx->peCtrl, 1, 6, before_tex);
    GX_WRITE_RAS_REG(gx->peCtrl);
    gx->bpSentNot = 0;
}

#define GX_SET_REG(reg, x, st, end) \
    ((reg) = __rlwimi((reg), (x), 31 - (end), (st), (end)))
static u32 p2f[8] = { 0, 1, 2, 3, 4, 4, 4, 5 };

void GXSetPixelFmt(int pix_fmt, int z_fmt)
{
    u32 oldPeCtrl;
    u8 aa;

    oldPeCtrl = gx->peCtrl;
    SET_REG_FIELD(0x1A7, gx->peCtrl, 3, 0, p2f[pix_fmt]);
    SET_REG_FIELD(0x1A8, gx->peCtrl, 3, 3, z_fmt);
    if (oldPeCtrl != gx->peCtrl) {
        GX_WRITE_RAS_REG(gx->peCtrl);
        if (pix_fmt == 2) {
            aa = 1;
        } else {
            aa = 0;
        }
        SET_REG_FIELD(0x1B1, gx->genMode, 1, 9, aa);
        gx->dirtyState |= 4;
    }
    if (p2f[pix_fmt] == 4) {
        SET_REG_FIELD(0x1B8, gx->cmode1, 2, 9, (pix_fmt - 4) & 0x3);
        SET_REG_FIELD(0x1B9, gx->cmode1, 8, 24, 0x42);
        GX_WRITE_RAS_REG(gx->cmode1);
    }
    gx->bpSentNot = 0;
}

void GXSetDither(GXBool dither)
{
    u32 reg;

    reg = gx->cmode0;
    SET_REG_FIELD2(reg, 1, 2, dither);
    GX_WRITE_RAS_REG(reg);
    gx->cmode0 = reg;
    gx->bpSentNot = 0;
}

void GXSetDstAlpha(GXBool enable, u8 alpha)
{
    u32 reg;

    reg = gx->cmode1;
    SET_REG_FIELD2(reg, 8, 0, alpha);
    SET_REG_FIELD2(reg, 1, 8, enable);
    GX_WRITE_RAS_REG(reg);
    gx->cmode1 = reg;
    gx->bpSentNot = 0;
}

#define GX_SET_REG(reg, x, st, end) \
    ((reg) = __rlwimi((reg), (x), 31 - (end), (st), (end)))

void GXSetFieldMask(GXBool odd_mask, GXBool even_mask)
{
    u32 reg;

    reg = 0;
    SET_REG_FIELD(0x1FB, reg, 1, 0, even_mask);
    SET_REG_FIELD(0x1FC, reg, 1, 1, odd_mask);
    SET_REG_FIELD(0x1FD, reg, 8, 24, 0x44);
    GX_WRITE_RAS_REG(reg);
    gx->bpSentNot = 0;
}

#define GX_SET_REG(reg, x, st, end) \
    ((reg) = __rlwimi((reg), (x), 31 - (end), (st), (end)))

void GXSetFieldMode(GXBool field_mode, GXBool half_aspect_ratio)
{
    u32 reg;

    SET_REG_FIELD(0x21A, gx->lpSize, 1, 22, half_aspect_ratio);
    GX_WRITE_RAS_REG(gx->lpSize);
    __GXFlushTextureState();
    reg = field_mode | 0x68000000;
    GX_WRITE_RAS_REG(reg);
    __GXFlushTextureState();
}

