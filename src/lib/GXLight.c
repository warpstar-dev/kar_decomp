#include "types.h"
#include "dolphin/gx/__gx.h"
#include "dolphin/gxcolor.h"
#include "msl/math.h"
#include "dolphin/gx.h"

void GXInitLightAttn(GXLightObj* lt_obj, f32 a0, f32 a1, f32 a2, f32 k0, f32 k1, f32 k2)
{
    GXLightObjInt* obj;

    obj = (GXLightObjInt*)lt_obj;
    obj->a[0] = a0;
    obj->a[1] = a1;
    obj->a[2] = a2;
    obj->k[0] = k0;
    obj->k[1] = k1;
    obj->k[2] = k2;
}

#define F_0 0.0f
#define F_90 90.0f
#define F_PI 3.1415927f
#define F_180 180.0f
#define F_1 1.0f
#define F_2 2.0f
#define F_M4 -4.0f
#define F_4 4.0f
#define F_M2 -2.0f
#define F_HALF 0.5f

void GXInitLightSpot(GXLightObj* lt_obj, f32 cutoff, int spot_func)
{
    f32 a0, a1, a2;
    f32 r;
    f32 d;
    f32 cr;
    GXLightObjInt* obj;

    obj = (GXLightObjInt*)lt_obj;

    if (cutoff <= F_0 || cutoff > F_90) {
        spot_func = 0;
    }

    r = (F_PI * cutoff) / F_180;
    cr = cosf(r);
    switch (spot_func) {
    case 1:
        a0 = -1000.0f * cr;
        a1 = 1000.0f;
        a2 = F_0;
        break;
    case 2:
        d = F_1 / (F_1 - cr);
        a0 = -cr * d;
        a1 = d;
        a2 = F_0;
        break;
    case 3:
        d = F_1 / (F_1 - cr);
        a0 = F_0;
        a1 = -cr * d;
        a2 = d;
        break;
    case 4:
        d = F_1 / ((F_1 - cr) * (F_1 - cr));
        a0 = (cr * (cr - F_2)) * d;
        a1 = F_2 * d;
        a2 = -d;
        break;
    case 5:
        d = F_1 / ((F_1 - cr) * (F_1 - cr));
        a0 = F_M4 * d * cr;
        a1 = (F_4 * (F_1 + cr)) * d;
        a2 = F_M4 * d;
        break;
    case 6:
        d = F_1 / ((F_1 - cr) * (F_1 - cr));
        a0 = F_2 * cr * cr * d;
        a0 = F_1 - a0;
        a1 = (F_4 * cr) * d;
        a2 = F_M2 * d;
        break;
    case 0:
    default:
        a0 = F_1;
        a1 = F_0;
        a2 = F_0;
        break;
    }
    obj->a[0] = a0;
    obj->a[1] = a1;
    obj->a[2] = a2;
}

void GXInitLightDistAttn(GXLightObj* lt_obj, f32 ref_dist, f32 ref_br, int dist_func)
{
    f32 k0, k1, k2;
    GXLightObjInt* obj;

    obj = (GXLightObjInt*)lt_obj;

    if (ref_dist < F_0) {
        dist_func = 0;
    }
    if (ref_br <= F_0 || ref_br >= F_1) {
        dist_func = 0;
    }

    switch (dist_func) {
    case 1:
        k0 = F_1;
        k1 = (F_1 - ref_br) / (ref_br * ref_dist);
        k2 = F_0;
        break;
    case 2:
        k0 = F_1;
        k1 = (F_HALF * (F_1 - ref_br)) / (ref_br * ref_dist);
        k2 = (F_HALF * (F_1 - ref_br)) / (ref_br * ref_dist * ref_dist);
        break;
    case 3:
        k0 = F_1;
        k1 = F_0;
        k2 = (F_1 - ref_br) / (ref_br * ref_dist * ref_dist);
        break;
    case 0:
    default:
        k0 = F_1;
        k1 = F_0;
        k2 = F_0;
        break;
    }

    obj->k[0] = k0;
    obj->k[1] = k1;
    obj->k[2] = k2;
}

void GXInitLightPos(GXLightObj* lt_obj, f32 x, f32 y, f32 z)
{
    GXLightObjInt* obj;

    obj = (GXLightObjInt*)lt_obj;
    obj->lpos[0] = x;
    obj->lpos[1] = y;
    obj->lpos[2] = z;
}

void GXInitLightDir(GXLightObj* lt_obj, f32 nx, f32 ny, f32 nz)
{
    GXLightObjInt* obj;

    obj = (GXLightObjInt*)lt_obj;
    obj->ldir[0] = -nx;
    obj->ldir[1] = -ny;
    obj->ldir[2] = -nz;
}

void GXInitLightColor(GXLightObj* lt_obj, GXColor color)
{
    GXLightObjInt* obj;

    obj = (GXLightObjInt*)lt_obj;
    obj->Color = *(u32*)&color;
}

static inline void PushLight(register const GXLightObjInt* lt_obj, register void* dest)
{
    register u32 zero, color;
    register f32 a0_a1, a2_k0, k1_k2;
    register f32 px_py, pz_dx, dy_dz;

    asm {
        lwz     color, 12(lt_obj)
        xor     zero, zero, zero
        psq_l   a0_a1, 16(lt_obj), 0, 0
        psq_l   a2_k0, 24(lt_obj), 0, 0
        psq_l   k1_k2, 32(lt_obj), 0, 0
        psq_l   px_py, 40(lt_obj), 0, 0
        psq_l   pz_dx, 48(lt_obj), 0, 0
        psq_l   dy_dz, 56(lt_obj), 0, 0

        stw     zero,  0(dest)
        stw     zero,  0(dest)
        stw     zero,  0(dest)
        stw     color, 0(dest)
        psq_st  a0_a1, 0(dest), 0, 0
        psq_st  a2_k0, 0(dest), 0, 0
        psq_st  k1_k2, 0(dest), 0, 0
        psq_st  px_py, 0(dest), 0, 0
        psq_st  pz_dx, 0(dest), 0, 0
        psq_st  dy_dz, 0(dest), 0, 0
    }
}

void GXLoadLightObjImm(GXLightObj* lt_obj, u32 light)
{
    u32 addr;
    u32 idx;
    GXLightObjInt* obj;

    obj = (GXLightObjInt*)lt_obj;
    idx = 31 - __cntlzw(light);
    idx &= 7;
    addr = idx * 0x10 + 0x600;
    GX_WRITE_U8(0x10);
    GX_WRITE_U32(addr | 0xF0000);
    PushLight(obj, (void*)0xCC008000);
    gx->bpSentNot = 1;
}

void GXSetChanAmbColor(int chan, GXColor color)
{
    u32 reg;
    u32 rgb;
    u32 colIdx;

    switch (chan) {
    case 0:
        reg = gx->ambColor[0];
        rgb = *(u32*)&color >> 8;
        SET_REG_FIELD(0, reg, 24, 8, rgb);
        colIdx = 0;
        break;
    case 1:
        reg = gx->ambColor[1];
        rgb = *(u32*)&color >> 8;
        SET_REG_FIELD(0, reg, 24, 8, rgb);
        colIdx = 1;
        break;
    case 2:
        reg = gx->ambColor[0];
        SET_REG_FIELD(0, reg, 8, 0, color.a);
        colIdx = 0;
        break;
    case 3:
        reg = gx->ambColor[1];
        SET_REG_FIELD(0, reg, 8, 0, color.a);
        colIdx = 1;
        break;
    case 4:
        reg = *(u32*)&color;
        colIdx = 0;
        break;
    case 5:
        reg = *(u32*)&color;
        colIdx = 1;
        break;
    default:
        return;
    }

    GX_WRITE_XF_REG(colIdx + 10, reg);
    gx->bpSentNot = 1;
    gx->ambColor[colIdx] = reg;
}

void GXSetChanMatColor(int chan, GXColor color)
{
    u32 reg;
    u32 rgb;
    u32 colIdx;

    switch (chan) {
    case 0:
        reg = gx->matColor[0];
        rgb = *(u32*)&color >> 8;
        SET_REG_FIELD(0, reg, 24, 8, rgb);
        colIdx = 0;
        break;
    case 1:
        reg = gx->matColor[1];
        rgb = *(u32*)&color >> 8;
        SET_REG_FIELD(0, reg, 24, 8, rgb);
        colIdx = 1;
        break;
    case 2:
        reg = gx->matColor[0];
        SET_REG_FIELD(0, reg, 8, 0, color.a);
        colIdx = 0;
        break;
    case 3:
        reg = gx->matColor[1];
        SET_REG_FIELD(0, reg, 8, 0, color.a);
        colIdx = 1;
        break;
    case 4:
        reg = *(u32*)&color;
        colIdx = 0;
        break;
    case 5:
        reg = *(u32*)&color;
        colIdx = 1;
        break;
    default:
        return;
    }

    GX_WRITE_XF_REG(colIdx + 12, reg);
    gx->bpSentNot = 1;
    gx->matColor[colIdx] = reg;
}

void GXSetNumChans(u8 nChans)
{
    SET_REG_FIELD(0x2D8, gx->genMode, 3, 4, nChans);
    GX_WRITE_XF_REG(9, nChans);
    gx->dirtyState |= 4;
}

void GXSetChanCtrl(int chan, GXBool enable, int amb_src, int mat_src, u32 light_mask, int diff_fn, int attn_fn)
{
    u32 reg;
    u32 idx;

    idx = chan & 0x3;
    reg = 0;
    SET_REG_FIELD(0x254, reg, 1, 1, enable);
    SET_REG_FIELD(0x255, reg, 1, 0, mat_src);
    SET_REG_FIELD(0x256, reg, 1, 6, amb_src);
    SET_REG_FIELD(0x25B, reg, 2, 7, (attn_fn == 0) ? 0 : diff_fn);
    SET_REG_FIELD(0x25C, reg, 1, 9, (attn_fn != 2));
    SET_REG_FIELD(0x25D, reg, 1, 10, (attn_fn != 0));
    SET_REG_FIELD(0x25F, reg, 4, 2, light_mask & 0xF);
    SET_REG_FIELD(0x260, reg, 4, 11, (light_mask >> 4) & 0xF);
    GX_WRITE_XF_REG(idx + 14, reg);
    if (chan == 4) {
        GX_WRITE_XF_REG(16, reg);
    } else if (chan == 5) {
        GX_WRITE_XF_REG(17, reg);
    }
    gx->bpSentNot = 1;
}
