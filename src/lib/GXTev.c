#include "types.h"
#include "dolphin/gx/GXEnum.h"
#include "dolphin/gx/__gx.h"
#include "dolphin/gxcolor.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/gx.h"

/* Ported from pikmin2 src/Dolphin/gx/GXTev.c (GXSetTevOp) */
#define __GXData gx

typedef enum _GXFifoCmd {
    GX_FIFO_CMD_NOOP = 0x00,
    GX_FIFO_CMD_LOAD_BP_REG = 0x61,
    GX_FIFO_CMD_LOAD_CP_REG = 0x08,
    GX_FIFO_CMD_LOAD_XF_REG = 0x10,
    GX_FIFO_CMD_LOAD_INDX_A = 0x20,
    GX_FIFO_CMD_LOAD_INDX_B = 0x28,
    GX_FIFO_CMD_LOAD_INDX_C = 0x30,
    GX_FIFO_CMD_LOAD_INDX_D = 0x38,
    GX_FIFO_CMD_CALL_DL = 0x40,
    GX_FIFO_CMD_INVAL_VTX = 0x48,
} GXFifoCmd;
extern GXData* const __GXData;
static u32 TEVCOpTableST0[] = { 0xC008F8AF, 0xC008A89F, 0xC008AC8F, 0xC008FFF8, 0xC008FFFA };
static u32 TEVCOpTableST1[] = { 0xC008F80F, 0xC008089F, 0xC0080C8F, 0xC008FFF8, 0xC008FFF0 };
static u32 TEVAOpTableST0[] = { 0xC108F2F0, 0xC108FFD0, 0xC108F2F0, 0xC108FFC0, 0xC108FFD0 };
static u32 TEVAOpTableST1[] = { 0xC108F070, 0xC108FF80, 0xC108F070, 0xC108FFC0, 0xC108FF80 };

void GXSetTevOp(int stage, int mode)
{
    u32* color;
    u32* alpha;
    u32 tevReg;
    if (stage == GX_TEVSTAGE0) {
        color = &TEVCOpTableST0[mode];
        alpha = &TEVAOpTableST0[mode];
    } else {
        color = &TEVCOpTableST1[mode];
        alpha = &TEVAOpTableST1[mode];
    }
    tevReg = __GXData->tevc[stage];
    tevReg = (*color & ~0xFF000000) | (tevReg & 0xFF000000);
    GXWGFifo.s8 = GX_FIFO_CMD_LOAD_BP_REG;
    GXWGFifo.s32 = (tevReg);
    ;
    __GXData->tevc[stage] = tevReg;
    tevReg = __GXData->teva[stage];
    tevReg = (*alpha & ~0xFF00000F) | (tevReg & 0xFF00000F);
    GXWGFifo.s8 = GX_FIFO_CMD_LOAD_BP_REG;
    GXWGFifo.s32 = (tevReg);
    ;
    __GXData->teva[stage] = tevReg;
    __GXData->bpSentNot = ((GXBool)0);
}

#define GX_SET_REG(reg, x, st, end) \
    ((reg) = __rlwimi((reg), (x), 31 - (end), (st), (end)))

void GXSetTevColorIn(int stage, int a, int b, int c, int d)
{
    u32 reg;

    reg = gx->tevc[stage];
    GX_SET_REG(reg, a, 16, 19);
    GX_SET_REG(reg, b, 20, 23);
    GX_SET_REG(reg, c, 24, 27);
    GX_SET_REG(reg, d, 28, 31);

    GX_WRITE_RAS_REG(reg);
    gx->tevc[stage] = reg;
    gx->bpSentNot = 0;
}

void GXSetTevAlphaIn(int stage, int a, int b, int c, int d)
{
    u32 reg;

    reg = gx->teva[stage];
    GX_SET_REG(reg, a, 16, 18);
    GX_SET_REG(reg, b, 19, 21);
    GX_SET_REG(reg, c, 22, 24);
    GX_SET_REG(reg, d, 25, 27);

    GX_WRITE_RAS_REG(reg);
    gx->teva[stage] = reg;
    gx->bpSentNot = 0;
}

void GXSetTevColorOp(int stage, int op, int bias, int scale, GXBool clamp, int out_reg)
{
    u32 tevReg;

    tevReg = gx->tevc[stage];
    GX_SET_REG(tevReg, op & 1, 13, 13);
    if (op <= 1) {
        GX_SET_REG(tevReg, scale, 10, 11);
        GX_SET_REG(tevReg, bias, 14, 15);
    } else {
        GX_SET_REG(tevReg, (op >> 1) & 3, 10, 11);
        GX_SET_REG(tevReg, 3, 14, 15);
    }
    GX_SET_REG(tevReg, clamp & 0xFF, 12, 12);
    GX_SET_REG(tevReg, out_reg, 8, 9);

    GX_WRITE_RAS_REG(tevReg);
    gx->tevc[stage] = tevReg;
    gx->bpSentNot = 0;
}

void GXSetTevAlphaOp(int stage, int op, int bias, int scale, GXBool clamp, int out_reg)
{
    u32 tevReg;

    tevReg = gx->teva[stage];
    GX_SET_REG(tevReg, op & 1, 13, 13);
    if (op <= 1) {
        GX_SET_REG(tevReg, scale, 10, 11);
        GX_SET_REG(tevReg, bias, 14, 15);
    } else {
        GX_SET_REG(tevReg, (op >> 1) & 3, 10, 11);
        GX_SET_REG(tevReg, 3, 14, 15);
    }
    GX_SET_REG(tevReg, clamp & 0xFF, 12, 12);
    GX_SET_REG(tevReg, out_reg, 8, 9);

    GX_WRITE_RAS_REG(tevReg);
    gx->teva[stage] = tevReg;
    gx->bpSentNot = 0;
}

void GXSetTevColor(u32 id, GXColor color)
{
    u32 regRA;
    u32 regBG;

    regRA = 0;
    SET_REG_FIELD(0x185, regRA, 11, 0, color.r);
    SET_REG_FIELD(0x186, regRA, 11, 12, color.a);
    SET_REG_FIELD(0x187, regRA, 8, 24, 224 + id * 2);

    regBG = 0;
    SET_REG_FIELD(0x18A, regBG, 11, 0, color.b);
    SET_REG_FIELD(0x18B, regBG, 11, 12, color.g);
    SET_REG_FIELD(0x18C, regBG, 8, 24, 225 + id * 2);

    GX_WRITE_RAS_REG(regRA);
    GX_WRITE_RAS_REG(regBG);
    GX_WRITE_RAS_REG(regBG);
    GX_WRITE_RAS_REG(regBG);
    gx->bpSentNot = 0;
}

void GXSetTevColorS10(u32 id, GXColorS10 color)
{
    u32 regRA;
    u32 regBG;

    regRA = 0;
    SET_REG_FIELD(0x1AF, regRA, 11, 0, color.r & 0x7FF);
    SET_REG_FIELD(0x1B0, regRA, 11, 12, color.a & 0x7FF);
    SET_REG_FIELD(0x1B1, regRA, 8, 24, 224 + id * 2);

    regBG = 0;
    SET_REG_FIELD(0x1B4, regBG, 11, 0, color.b & 0x7FF);
    SET_REG_FIELD(0x1B5, regBG, 11, 12, color.g & 0x7FF);
    SET_REG_FIELD(0x1B6, regBG, 8, 24, 225 + id * 2);

    GX_WRITE_RAS_REG(regRA);
    GX_WRITE_RAS_REG(regBG);
    GX_WRITE_RAS_REG(regBG);
    GX_WRITE_RAS_REG(regBG);
    gx->bpSentNot = 0;
}

void GXSetTevKColor(u32 id, GXColor color)
{
    u32 regRA;
    u32 regBG;

    regRA = 0;
    SET_REG_FIELD(0x1E0, regRA, 8, 0, color.r);
    SET_REG_FIELD(0x1E1, regRA, 8, 12, color.a);
    SET_REG_FIELD(0x1E2, regRA, 4, 20, 8);
    SET_REG_FIELD(0x1E3, regRA, 8, 24, 224 + id * 2);

    regBG = 0;
    SET_REG_FIELD(0x1E6, regBG, 8, 0, color.b);
    SET_REG_FIELD(0x1E7, regBG, 8, 12, color.g);
    SET_REG_FIELD(0x1E8, regBG, 4, 20, 8);
    SET_REG_FIELD(0x1E9, regBG, 8, 24, 225 + id * 2);

    GX_WRITE_RAS_REG(regRA);
    GX_WRITE_RAS_REG(regBG);
    gx->bpSentNot = 0;
}

void GXSetTevKColorSel(int stage, u32 sel)
{
    u32* Kreg;

    Kreg = &gx->tevKsel[stage >> 1];
    if (stage & 1) {
        SET_REG_FIELD(0x20A, *Kreg, 5, 14, sel);
    } else {
        SET_REG_FIELD(0x20C, *Kreg, 5, 4, sel);
    }

    GX_WRITE_RAS_REG(*Kreg);
    gx->bpSentNot = 0;
}

void GXSetTevKAlphaSel(int stage, u32 sel)
{
    u32* Kreg;

    Kreg = &gx->tevKsel[stage >> 1];
    if (stage & 1) {
        SET_REG_FIELD(0x22B, *Kreg, 5, 19, sel);
    } else {
        SET_REG_FIELD(0x22D, *Kreg, 5, 9, sel);
    }

    GX_WRITE_RAS_REG(*Kreg);
    gx->bpSentNot = 0;
}

void GXSetTevSwapMode(u32 stage, u32 ras_sel, u32 tex_sel)
{
    u32* pTevReg;

    pTevReg = &gx->teva[stage];
    SET_REG_FIELD(0x24E, *pTevReg, 2, 0, ras_sel);
    SET_REG_FIELD(0x24F, *pTevReg, 2, 2, tex_sel);

    GX_WRITE_RAS_REG(*pTevReg);
    gx->bpSentNot = 0;
}

void GXSetTevSwapModeTable(u32 table, u32 red, u32 green, u32 blue, u32 alpha)
{
    u32* Kreg;
    int index = table * 2;

    Kreg = &gx->tevKsel[index];
    SET_REG_FIELD(0x272, *Kreg, 2, 0, red);
    SET_REG_FIELD(0x273, *Kreg, 2, 2, green);

    GX_WRITE_RAS_REG(*Kreg);

    Kreg = &gx->tevKsel[table * 2 + 1];
    SET_REG_FIELD(0x277, *Kreg, 2, 0, blue);
    SET_REG_FIELD(0x278, *Kreg, 2, 2, alpha);

    GX_WRITE_RAS_REG(*Kreg);
    gx->bpSentNot = 0;
}

void GXSetTevClampMode(int stage, int mode)
{
}

void GXSetAlphaCompare(int comp0, u8 ref0, int op, int comp1, u8 ref1)
{
    u32 reg = 0xF3000000;

    SET_REG_FIELD(0x2B4, reg, 8, 0, ref0);
    SET_REG_FIELD(0x2B5, reg, 8, 8, ref1);
    SET_REG_FIELD(0x2B6, reg, 3, 16, comp0);
    SET_REG_FIELD(0x2B7, reg, 3, 19, comp1);
    SET_REG_FIELD(0x2B8, reg, 2, 22, op);

    GX_WRITE_RAS_REG(reg);
    gx->bpSentNot = 0;
}

void GXSetZTexture(u32 op, u32 fmt, u32 bias)
{
    u32 zenv0;
    u32 zenv1;
    u32 type;

    zenv0 = 0;
    SET_REG_FIELD(0x2D4, zenv0, 24, 0, bias);
    SET_REG_FIELD(0x2D5, zenv0, 8, 24, 0xF4);

    zenv1 = 0;
    switch (fmt) {
    case 0x11:
        type = 0;
        break;
    case 0x13:
        type = 1;
        break;
    case 0x16:
        type = 2;
        break;
    default:
        type = 2;
        break;
    }
    SET_REG_FIELD(0x2E0, zenv1, 2, 0, type);
    SET_REG_FIELD(0x2E1, zenv1, 2, 2, op);
    SET_REG_FIELD(0x2E2, zenv1, 8, 24, 0xF5);

    GX_WRITE_RAS_REG(zenv0);
    GX_WRITE_RAS_REG(zenv1);
    gx->bpSentNot = 0;
}

static int c2r[10] = { 0, 1, 0, 1, 0, 1, 7, 5, 6, 0 };

void GXSetTevOrder(int stage, int coord, int map, int color)
{
    u32* ptref;
    u32 tmap;
    u32 tcoord;

    ptref = &gx->tref[stage / 2];
    gx->texmapId[stage] = map;

    tmap = map & ~0x100;
    tmap = (tmap >= 8) ? 0 : tmap;

    if (coord >= 8) {
        tcoord = 0;
        gx->tevTcEnab = gx->tevTcEnab & ~(1 << stage);
    } else {
        tcoord = coord;
        gx->tevTcEnab = gx->tevTcEnab | (1 << stage);
    }

    if (stage & 1) {
        SET_REG_FIELD(0x314, *ptref, 3, 12, tmap);
        SET_REG_FIELD(0x315, *ptref, 3, 15, tcoord);
        SET_REG_FIELD(0x317, *ptref, 3, 19, (color == 0xFF) ? 7 : c2r[color]);
        SET_REG_FIELD(0x319, *ptref, 1, 18, (map != 0xFF && !(map & 0x100)));
    } else {
        SET_REG_FIELD(0x31C, *ptref, 3, 0, tmap);
        SET_REG_FIELD(0x31D, *ptref, 3, 3, tcoord);
        SET_REG_FIELD(0x31F, *ptref, 3, 7, (color == 0xFF) ? 7 : c2r[color]);
        SET_REG_FIELD(0x321, *ptref, 1, 6, (map != 0xFF && !(map & 0x100)));
    }

    GX_WRITE_RAS_REG(*ptref);
    gx->bpSentNot = 0;
    gx->dirtyState |= 1;
}

void GXSetNumTevStages(u8 nStages)
{
    SET_REG_FIELD(0x334, gx->genMode, 4, 10, nStages - 1);
    gx->dirtyState |= 4;
}
