#include "types.h"
#include "dolphin/gx/__gx.h"
#include "dolphin/gxcolor.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/gx.h"

void GXSetTevIndirect(int tev_stage, int ind_stage, int format, int bias_sel, int matrix_sel, int wrap_s, int wrap_t, GXBool add_prev, GXBool utc_lod, int alpha_sel)
{
    u32 reg;

    reg = 0;
    SET_REG_FIELD(0x81, reg, 2, 0, ind_stage);
    SET_REG_FIELD(0x82, reg, 2, 2, format);
    SET_REG_FIELD(0x83, reg, 3, 4, bias_sel);
    SET_REG_FIELD(0x84, reg, 2, 7, alpha_sel);
    SET_REG_FIELD(0x85, reg, 4, 9, matrix_sel);
    SET_REG_FIELD(0x86, reg, 3, 13, wrap_s);
    SET_REG_FIELD(0x87, reg, 3, 16, wrap_t);
    SET_REG_FIELD(0x88, reg, 1, 19, utc_lod);
    SET_REG_FIELD(0x89, reg, 1, 20, add_prev);
    SET_REG_FIELD(0x8A, reg, 8, 24, tev_stage + 16);
    GX_WRITE_RAS_REG(reg);
    gx->bpSentNot = 0;
}


void GXSetIndTexMtx(int mtx_id, const f32 offset[2][3], s8 scale_exp)
{
    s32 mtx[6];
    u32 reg;
    u32 id;

    switch (mtx_id) {
    case 1:
    case 2:
    case 3:
        id = mtx_id - 1;
        break;
    case 5:
    case 6:
    case 7:
        id = mtx_id - 5;
        break;
    case 9:
    case 10:
    case 11:
        id = mtx_id - 9;
        break;
    default:
        id = 0;
        break;
    }

    mtx[0] = (int)(1024.0f * offset[0][0]) & 0x7FF;
    mtx[1] = (int)(1024.0f * offset[1][0]) & 0x7FF;
    scale_exp += 0x11;
    reg = mtx[0];
    SET_REG_FIELD(0, reg, 11, 11, mtx[1]);
    SET_REG_FIELD(0, reg, 2, 22, scale_exp & 3);
    SET_REG_FIELD(0, reg, 8, 24, id * 3 + 6);
    GX_WRITE_RAS_REG(reg);

    mtx[2] = (int)(1024.0f * offset[0][1]) & 0x7FF;
    mtx[3] = (int)(1024.0f * offset[1][1]) & 0x7FF;
    reg = mtx[2];
    SET_REG_FIELD(0, reg, 11, 11, mtx[3]);
    SET_REG_FIELD(0, reg, 2, 22, (scale_exp >> 2) & 3);
    SET_REG_FIELD(0, reg, 8, 24, id * 3 + 7);
    GX_WRITE_RAS_REG(reg);

    mtx[4] = (int)(1024.0f * offset[0][2]) & 0x7FF;
    mtx[5] = (int)(1024.0f * offset[1][2]) & 0x7FF;
    reg = mtx[4];
    SET_REG_FIELD(0, reg, 11, 11, mtx[5]);
    SET_REG_FIELD(0, reg, 2, 22, (scale_exp >> 4) & 3);
    SET_REG_FIELD(0, reg, 8, 24, id * 3 + 8);
    GX_WRITE_RAS_REG(reg);

    gx->bpSentNot = 0;
}

void GXSetIndTexCoordScale(int ind_state, int scale_s, int scale_t)
{
    switch (ind_state) {
    case 0:
        SET_REG_FIELD(0xEA, gx->IndTexScale0, 4, 0, scale_s);
        SET_REG_FIELD(0xEB, gx->IndTexScale0, 4, 4, scale_t);
        SET_REG_FIELD(0xEC, gx->IndTexScale0, 8, 24, 0x25);
        GX_WRITE_RAS_REG(gx->IndTexScale0);
        break;
    case 1:
        SET_REG_FIELD(0xF0, gx->IndTexScale0, 4, 8, scale_s);
        SET_REG_FIELD(0xF1, gx->IndTexScale0, 4, 12, scale_t);
        SET_REG_FIELD(0xF2, gx->IndTexScale0, 8, 24, 0x25);
        GX_WRITE_RAS_REG(gx->IndTexScale0);
        break;
    case 2:
        SET_REG_FIELD(0xF6, gx->IndTexScale1, 4, 0, scale_s);
        SET_REG_FIELD(0xF7, gx->IndTexScale1, 4, 4, scale_t);
        SET_REG_FIELD(0xF8, gx->IndTexScale1, 8, 24, 0x26);
        GX_WRITE_RAS_REG(gx->IndTexScale1);
        break;
    case 3:
        SET_REG_FIELD(0xFC, gx->IndTexScale1, 4, 8, scale_s);
        SET_REG_FIELD(0xFD, gx->IndTexScale1, 4, 12, scale_t);
        SET_REG_FIELD(0xFE, gx->IndTexScale1, 8, 24, 0x26);
        GX_WRITE_RAS_REG(gx->IndTexScale1);
        break;
    default:
        break;
    }
    gx->bpSentNot = 0;
}

void GXSetIndTexOrder(int ind_stage, int tex_coord, int tex_map)
{
    switch (ind_stage) {
    case 0:
        SET_REG_FIELD(0x122, gx->iref, 3, 0, tex_map);
        SET_REG_FIELD(0x123, gx->iref, 3, 3, tex_coord);
        break;
    case 1:
        SET_REG_FIELD(0x126, gx->iref, 3, 6, tex_map);
        SET_REG_FIELD(0x127, gx->iref, 3, 9, tex_coord);
        break;
    case 2:
        SET_REG_FIELD(0x12A, gx->iref, 3, 12, tex_map);
        SET_REG_FIELD(0x12B, gx->iref, 3, 15, tex_coord);
        break;
    case 3:
        SET_REG_FIELD(0x12E, gx->iref, 3, 18, tex_map);
        SET_REG_FIELD(0x12F, gx->iref, 3, 21, tex_coord);
        break;
    default:
        break;
    }
    GX_WRITE_RAS_REG(gx->iref);
    gx->dirtyState |= 3;
    gx->bpSentNot = 0;
}

void GXSetNumIndStages(u8 nIndStages)
{
    SET_REG_FIELD(0, gx->genMode, 3, 16, nIndStages);
    gx->dirtyState |= 6;
}

void GXSetTevDirect(int tev_stage)
{
    GXSetTevIndirect(tev_stage, 0, 0, 0, 0, 0, 0, 0, 0, 0);
}

void __GXUpdateBPMask(void)
{
    u32 nIndStages;
    u32 i;
    u32 tmap;
    u32 new_imask;
    u32 nStages;
    u32 new_dmask;

    new_imask = 0;
    new_dmask = 0;
    nIndStages = GET_REG_FIELD(gx->genMode, 3, 16);
    for (i = 0; i < nIndStages; i++) {
        switch (i) {
        case 0:
            tmap = GET_REG_FIELD(gx->iref, 3, 0);
            break;
        case 1:
            tmap = GET_REG_FIELD(gx->iref, 3, 6);
            break;
        case 2:
            tmap = GET_REG_FIELD(gx->iref, 3, 12);
            break;
        case 3:
            tmap = GET_REG_FIELD(gx->iref, 3, 18);
            break;
        }
        new_imask |= 1 << tmap;
    }

    if ((u8)gx->bpMask != new_imask) {
        SET_REG_FIELD(0x26E, gx->bpMask, 8, 0, new_imask);
        GX_WRITE_RAS_REG(gx->bpMask);
        gx->bpSentNot = 0;
    }
}

void __GXFlushTextureState(void)
{
    GX_WRITE_RAS_REG(gx->bpMask);
    gx->bpSentNot = 0;
}
