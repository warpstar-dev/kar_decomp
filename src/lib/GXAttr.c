#include "types.h"

#include "dolphin/os.h"

#include "dolphin/gx/__gx.h"

#include "dolphin/os/OSContext.h"

#include "dolphin/gx/GXStruct.h"

#include "dolphin/gx/GXFifo.h"

#include "dolphin/gx.h"

#include "dolphin/gx/GXEnum.h"

static void __GXXfVtxSpecs(void)
{
    u32 nCols = 0;
    u32 nNrm;
    u32 nTex;
    u32 reg;

    nCols = GET_REG_FIELD(gx->vcdLo, 2, 13) ? 1 : 0;
    nCols += GET_REG_FIELD(gx->vcdLo, 2, 15) ? 1 : 0;
    nNrm = gx->hasBiNrms ? 2 : gx->hasNrms ? 1 : 0;
    nTex = 0;
    nTex += GET_REG_FIELD(gx->vcdHi, 2, 0) ? 1 : 0;
    nTex += GET_REG_FIELD(gx->vcdHi, 2, 2) ? 1 : 0;
    nTex += GET_REG_FIELD(gx->vcdHi, 2, 4) ? 1 : 0;
    nTex += GET_REG_FIELD(gx->vcdHi, 2, 6) ? 1 : 0;
    nTex += GET_REG_FIELD(gx->vcdHi, 2, 8) ? 1 : 0;
    nTex += GET_REG_FIELD(gx->vcdHi, 2, 10) ? 1 : 0;
    nTex += GET_REG_FIELD(gx->vcdHi, 2, 12) ? 1 : 0;
    nTex += GET_REG_FIELD(gx->vcdHi, 2, 14) ? 1 : 0;
    reg = (nCols) | (nNrm << 2) | (nTex << 4);
    GX_WRITE_XF_REG(8, reg);
    gx->bpSentNot = 1;
}

static inline void SETVCDATTR(int Attr, int Type)
{
    switch (Attr) {
    case 0:
        SET_REG_FIELD(0xA8, gx->vcdLo, 1, 0, Type);
        break;
    case 1:
        SET_REG_FIELD(0xA9, gx->vcdLo, 1, 1, Type);
        break;
    case 2:
        SET_REG_FIELD(0xAA, gx->vcdLo, 1, 2, Type);
        break;
    case 3:
        SET_REG_FIELD(0xAB, gx->vcdLo, 1, 3, Type);
        break;
    case 4:
        SET_REG_FIELD(0xAC, gx->vcdLo, 1, 4, Type);
        break;
    case 5:
        SET_REG_FIELD(0xAD, gx->vcdLo, 1, 5, Type);
        break;
    case 6:
        SET_REG_FIELD(0xAE, gx->vcdLo, 1, 6, Type);
        break;
    case 7:
        SET_REG_FIELD(0xAf, gx->vcdLo, 1, 7, Type);
        break;
    case 8:
        SET_REG_FIELD(0xB0, gx->vcdLo, 1, 8, Type);
        break;
    case 9:
        SET_REG_FIELD(0xB1, gx->vcdLo, 2, 9, Type);
        break;
    case 10:
        if (Type != 0) {
            gx->hasNrms = 1;
            gx->hasBiNrms = 0;
            gx->nrmType = Type;
        } else {
            gx->hasNrms = 0;
        }
        break;
    case 25:
        if (Type != 0) {
            gx->hasBiNrms = 1;
            gx->hasNrms = 0;
            gx->nrmType = Type;
        } else {
            gx->hasBiNrms = 0;
        }
        break;
    case 11:
        SET_REG_FIELD(0xBA, gx->vcdLo, 2, 13, Type);
        break;
    case 12:
        SET_REG_FIELD(0xBB, gx->vcdLo, 2, 15, Type);
        break;
    case 13:
        SET_REG_FIELD(0xBC, gx->vcdHi, 2, 0, Type);
        break;
    case 14:
        SET_REG_FIELD(0xBD, gx->vcdHi, 2, 2, Type);
        break;
    case 15:
        SET_REG_FIELD(0xBE, gx->vcdHi, 2, 4, Type);
        break;
    case 16:
        SET_REG_FIELD(0xBF, gx->vcdHi, 2, 6, Type);
        break;
    case 17:
        SET_REG_FIELD(0xC0, gx->vcdHi, 2, 8, Type);
        break;
    case 18:
        SET_REG_FIELD(0xC1, gx->vcdHi, 2, 10, Type);
        break;
    case 19:
        SET_REG_FIELD(0xC2, gx->vcdHi, 2, 12, Type);
        break;
    case 20:
        SET_REG_FIELD(0xC3, gx->vcdHi, 2, 14, Type);
        break;
    }
}

void GXSetVtxDesc(GXAttr attr, GXAttrType type)
{
    SETVCDATTR(attr, type);
    if (gx->hasNrms || gx->hasBiNrms) {
        SET_REG_FIELD(0, gx->vcdLo, 2, 11, gx->nrmType);
    } else {
        SET_REG_FIELD(0, gx->vcdLo, 2, 11, 0);
    }
    gx->dirtyState |= 8;
}

void GXSetVtxDescv(const GXVtxDescList* attrPtr)
{
    while (attrPtr->attr != 0xFF) {
        SETVCDATTR(*(volatile int*)&attrPtr->attr, attrPtr->type);
        attrPtr++;
    }
    if (gx->hasNrms || gx->hasBiNrms) {
        SET_REG_FIELD(0x107, gx->vcdLo, 2, 11, gx->nrmType);
    } else {
        SET_REG_FIELD(0x107, gx->vcdLo, 2, 11, 0);
    }
    gx->dirtyState |= 8;
}

void __GXSetVCD(void)
{
    GX_WRITE_SOME_REG4(8, 0x50, gx->vcdLo, -12);
    GX_WRITE_SOME_REG4(8, 0x60, gx->vcdHi, -12);
    __GXXfVtxSpecs();
}

/* Ported from ac-decomp src/static/dolphin/gx/GXAttr.c (__GXCalculateVLim) */

/* __GXCalculateVLim's attribute size tables (the SDK has them as function statics) */
static u8 tbl1[] = { 0, 4, 1, 2 };
static u8 tbl2[] = { 0, 8, 1, 2 };
static u8 tbl3[] = { 0, 12, 1, 2 };

void __GXCalculateVLim(void)
{
    unsigned long vlm;
    s32 b;
    unsigned long vl;
    unsigned long vh;
    if (gx->vNum != 0) {
        vl = gx->vcdLo;
        vh = gx->vcdHi;
        vlm = ((int)((vl) >> (0)) & ((1 << (1)) - 1));
        vlm += (u8)((int)((vl) >> (1)) & ((1 << (1)) - 1));
        vlm += (u8)((int)((vl) >> (2)) & ((1 << (1)) - 1));
        vlm += (u8)((int)((vl) >> (3)) & ((1 << (1)) - 1));
        vlm += (u8)((int)((vl) >> (4)) & ((1 << (1)) - 1));
        vlm += (u8)((int)((vl) >> (5)) & ((1 << (1)) - 1));
        vlm += (u8)((int)((vl) >> (6)) & ((1 << (1)) - 1));
        vlm += (u8)((int)((vl) >> (7)) & ((1 << (1)) - 1));
        vlm += (u8)((int)((vl) >> (8)) & ((1 << (1)) - 1));
        vlm += tbl3[(u8)((int)((vl) >> (9)) & ((1 << (2)) - 1))];
        b = gx->vatA[GX_VTXFMT0];
        b = (b & 0x200) >> 9;
        vlm += tbl3[(u8)((int)((vl) >> (11)) & ((1 << (2)) - 1))] * (b == GX_NRM_NBT ? 3 : 1);
        vlm += tbl1[(u8)((int)((vl) >> (13)) & ((1 << (2)) - 1))];
        vlm += tbl1[(u8)((int)((vl) >> (15)) & ((1 << (2)) - 1))];
        vlm += tbl2[(u8)((int)((vh) >> (0)) & ((1 << (2)) - 1))];
        vlm += tbl2[(u8)((int)((vh) >> (2)) & ((1 << (2)) - 1))];
        vlm += tbl2[(u8)((int)((vh) >> (4)) & ((1 << (2)) - 1))];
        vlm += tbl2[(u8)((int)((vh) >> (6)) & ((1 << (2)) - 1))];
        vlm += tbl2[(u8)((int)((vh) >> (8)) & ((1 << (2)) - 1))];
        vlm += tbl2[(u8)((int)((vh) >> (10)) & ((1 << (2)) - 1))];
        vlm += tbl2[(u8)((int)((vh) >> (12)) & ((1 << (2)) - 1))];
        vlm += tbl2[(u8)((int)((vh) >> (14)) & ((1 << (2)) - 1))];
        gx->vLim = vlm;
    }
}

void GXGetVtxDesc(int attr, int* type)
{
    u32 cpType;

    switch (attr) {
    case 0:
        cpType = GET_REG_FIELD(gx->vcdLo, 1, 0);
        break;
    case 1:
        cpType = GET_REG_FIELD(gx->vcdLo, 1, 1);
        break;
    case 2:
        cpType = GET_REG_FIELD(gx->vcdLo, 1, 2);
        break;
    case 3:
        cpType = GET_REG_FIELD(gx->vcdLo, 1, 3);
        break;
    case 4:
        cpType = GET_REG_FIELD(gx->vcdLo, 1, 4);
        break;
    case 5:
        cpType = GET_REG_FIELD(gx->vcdLo, 1, 5);
        break;
    case 6:
        cpType = GET_REG_FIELD(gx->vcdLo, 1, 6);
        break;
    case 7:
        cpType = GET_REG_FIELD(gx->vcdLo, 1, 7);
        break;
    case 8:
        cpType = GET_REG_FIELD(gx->vcdLo, 1, 8);
        break;
    case 9:
        cpType = GET_REG_FIELD(gx->vcdLo, 2, 9);
        break;
    case 10:
        cpType = gx->hasNrms ? GET_REG_FIELD(gx->vcdLo, 2, 11) : 0;
        break;
    case 25:
        cpType = gx->hasBiNrms ? GET_REG_FIELD(gx->vcdLo, 2, 11) : 0;
        break;
    case 11:
        cpType = GET_REG_FIELD(gx->vcdLo, 2, 13);
        break;
    case 12:
        cpType = GET_REG_FIELD(gx->vcdLo, 2, 15);
        break;
    case 13:
        cpType = GET_REG_FIELD(gx->vcdHi, 2, 0);
        break;
    case 14:
        cpType = GET_REG_FIELD(gx->vcdHi, 2, 2);
        break;
    case 15:
        cpType = GET_REG_FIELD(gx->vcdHi, 2, 4);
        break;
    case 16:
        cpType = GET_REG_FIELD(gx->vcdHi, 2, 6);
        break;
    case 17:
        cpType = GET_REG_FIELD(gx->vcdHi, 2, 8);
        break;
    case 18:
        cpType = GET_REG_FIELD(gx->vcdHi, 2, 10);
        break;
    case 19:
        cpType = GET_REG_FIELD(gx->vcdHi, 2, 12);
        break;
    case 20:
        cpType = GET_REG_FIELD(gx->vcdHi, 2, 14);
        break;
    default:
        cpType = 0;
        break;
    }
    *type = cpType;
}

/* Ported from smstrikers-decomp src/Dolphin/gx/GXAttr.c (GXGetVtxDescv) */

void GXGetVtxDescv(GXVtxDescList* vcd)
{
    GXAttr attr;
    (void)0;
    (void)0;
    for (attr = GX_VA_PNMTXIDX; attr <= GX_VA_TEX7; attr++) {
        vcd[attr].attr = attr;
        GXGetVtxDesc(attr, &vcd[attr].type);
    }
    vcd[attr].attr = GX_VA_NBT;
    GXGetVtxDesc(GX_VA_NBT, &vcd[attr].type);
    attr++;
    vcd[attr].attr = GX_VA_NULL;
}

void GXClearVtxDesc(void)
{
    gx->vcdLo = 0;
    SET_REG_FIELD(0x00, gx->vcdLo, 2, 9, 1);
    gx->vcdHi = 0;
    gx->hasNrms = 0;
    gx->hasBiNrms = 0;
    gx->dirtyState |= 8;
}

static inline void SETVAT(u32* va, u32* vb, u32* vc, int attr, int cnt, int type, u8 shft)
{
    switch (attr) {
    case 9:
        SET_REG_FIELD(511, *va, 1, 0, cnt);
        SET_REG_FIELD(512, *va, 3, 1, type);
        SET_REG_FIELD(513, *va, 5, 4, shft);
        break;
    case 10:
    case 25:
        SET_REG_FIELD(521, *va, 3, 10, type);
        if (cnt == 2) {
            SET_REG_FIELD(0, *va, 1, 9, 1);
            SET_REG_FIELD(0, *va, 1, 31, 1);
        } else {
            SET_REG_FIELD(527, *va, 1, 9, cnt);
            SET_REG_FIELD(528, *va, 1, 31, 0);
        }
        break;
    case 11:
        SET_REG_FIELD(0x215, *va, 1, 13, cnt);
        SET_REG_FIELD(0x216, *va, 3, 14, type);
        break;
    case 12:
        SET_REG_FIELD(0x219, *va, 1, 0x11, cnt);
        SET_REG_FIELD(0x21A, *va, 3, 18, type);
        break;
    case 13:
        SET_REG_FIELD(0x21D, *va, 1, 0x15, cnt);
        SET_REG_FIELD(0x21E, *va, 3, 0x16, type);
        SET_REG_FIELD(0x21F, *va, 5, 0x19, shft);
        break;
    case 14:
        SET_REG_FIELD(0x222, *vb, 1, 0, cnt);
        SET_REG_FIELD(0x223, *vb, 3, 1, type);
        SET_REG_FIELD(0x224, *vb, 5, 4, shft);
        break;
    case 15:
        SET_REG_FIELD(0x227, *vb, 1, 9, cnt);
        SET_REG_FIELD(0x228, *vb, 3, 10, type);
        SET_REG_FIELD(0x229, *vb, 5, 13, shft);
        break;
    case 16:
        SET_REG_FIELD(0x22C, *vb, 1, 18, cnt);
        SET_REG_FIELD(0x22D, *vb, 3, 19, type);
        SET_REG_FIELD(0x22E, *vb, 5, 22, shft);
        break;
    case 17:
        SET_REG_FIELD(0x231, *vb, 1, 27, cnt);
        SET_REG_FIELD(0x232, *vb, 3, 28, type);
        SET_REG_FIELD(0x233, *vc, 5, 0, shft);
        break;
    case 18:
        SET_REG_FIELD(0x236, *vc, 1, 5, cnt);
        SET_REG_FIELD(0x237, *vc, 3, 6, type);
        SET_REG_FIELD(0x238, *vc, 5, 9, shft);
        break;
    case 19:
        SET_REG_FIELD(0x23B, *vc, 1, 14, cnt);
        SET_REG_FIELD(0x23C, *vc, 3, 15, type);
        SET_REG_FIELD(0x23D, *vc, 5, 18, shft);
        break;
    case 20:
        SET_REG_FIELD(0x240, *vc, 1, 23, cnt);
        SET_REG_FIELD(0x241, *vc, 3, 24, type);
        SET_REG_FIELD(0x242, *vc, 5, 27, shft);
        break;
    }
}

void GXSetVtxAttrFmt(int vtxfmt, GXAttr attr, int cnt, int type, u8 frac)
{
    u32* va;
    u32* vb;
    u32* vc;

    va = &gx->vatA[vtxfmt];
    vb = &gx->vatB[vtxfmt];
    vc = &gx->vatC[vtxfmt];
    SETVAT(va, vb, vc, attr, cnt, type, frac);
    gx->dirtyState |= 0x10;
    gx->dirtyVAT |= (u8)(1 << (u8)vtxfmt);
}

void GXSetVtxAttrFmtv(int vtxfmt, const GXVtxAttrFmtList* list)
{
    u32* va;
    u32* vb;
    u32* vc;

    va = &gx->vatA[vtxfmt];
    vb = &gx->vatB[vtxfmt];
    vc = &gx->vatC[vtxfmt];
    while (list->attr != 0xFF) {
        SETVAT(va, vb, vc, *(volatile int*)&list->attr, list->cnt, list->type, list->frac);
        list++;
    }
    gx->dirtyState |= 0x10;
    gx->dirtyVAT |= (u8)(1 << (u8)vtxfmt);
}

void __GXSetVAT(void)
{
    u8 i;

    for (i = 0; i < 8; i++) {
        if (gx->dirtyVAT & (1 << (u8)i)) {
            GX_WRITE_SOME_REG4(8, i | 0x70, gx->vatA[i], i - 12);
            GX_WRITE_SOME_REG4(8, i | 0x80, gx->vatB[i], i - 12);
            GX_WRITE_SOME_REG4(8, i | 0x90, gx->vatC[i], i - 12);
        }
    }
    gx->dirtyVAT = 0;
}

void GXGetVtxAttrFmt(int fmt, int attr, int* cnt, int* type, u8* frac)
{
    u32* va;
    u32* vb;
    u32* vc;
    u8 f;

    va = &gx->vatA[fmt];
    vb = &gx->vatB[fmt];
    vc = &gx->vatC[fmt];
    switch (attr) {
    case 9:
        *cnt = GET_REG_FIELD(*va, 1, 0);
        *type = GET_REG_FIELD(*va, 3, 1);
        *frac = (u8)(*va >> 4) & 0x1F;
        return;
    case 10:
    case 25:
        *cnt = GET_REG_FIELD(*va, 1, 9);
        if (*cnt == 1 && (u8)(*va >> 0x1F) != 0) {
            *cnt = 2;
        }
        *type = GET_REG_FIELD(*va, 3, 10);
        switch (*type) {
        case 1:
            f = 6;
            break;
        case 3:
            f = 14;
            break;
        default:
            f = 0;
            break;
        }
        *frac = f;
        return;
    case 11:
        *cnt = GET_REG_FIELD(*va, 1, 13);
        *type = GET_REG_FIELD(*va, 3, 14);
        *frac = 0;
        return;
    case 12:
        *cnt = GET_REG_FIELD(*va, 1, 17);
        *type = GET_REG_FIELD(*va, 3, 18);
        *frac = 0;
        return;
    case 13:
        *cnt = GET_REG_FIELD(*va, 1, 21);
        *type = GET_REG_FIELD(*va, 3, 22);
        *frac = (u8)(*va >> 0x19U) & 0x1F;
        return;
    case 14:
        *cnt = GET_REG_FIELD(*vb, 1, 0);
        *type = GET_REG_FIELD(*vb, 3, 1);
        *frac = (u8)(*vb >> 4U) & 0x1F;
        return;
    case 15:
        *cnt = GET_REG_FIELD(*vb, 1, 9);
        *type = GET_REG_FIELD(*vb, 3, 10);
        *frac = (u8)(*vb >> 0xDU) & 0x1F;
        return;
    case 16:
        *cnt = GET_REG_FIELD(*vb, 1, 18);
        *type = GET_REG_FIELD(*vb, 3, 19);
        *frac = (u8)(*vb >> 0x16U) & 0x1F;
        return;
    case 17:
        *cnt = GET_REG_FIELD(*vb, 1, 27);
        *type = GET_REG_FIELD(*vb, 3, 28);
        *frac = GET_REG_FIELD(*vc, 5, 0);
        return;
    case 18:
        *cnt = GET_REG_FIELD(*vc, 1, 5);
        *type = GET_REG_FIELD(*vc, 3, 6);
        *frac = (u8)(*vc >> 9U) & 0x1F;
        return;
    case 19:
        *cnt = GET_REG_FIELD(*vc, 1, 14);
        *type = GET_REG_FIELD(*vc, 3, 15);
        *frac = (u8)(*vc >> 0x12) & 0x1F;
        return;
    case 20:
        *cnt = GET_REG_FIELD(*vc, 1, 23);
        *type = GET_REG_FIELD(*vc, 3, 24);
        *frac = (int)(*vc >> 0x1BU);
        return;
    default:
        *cnt = 1;
        *type = 0;
        *frac = 0;
        return;
    }
}

void GXGetVtxAttrFmtv(int fmt, GXVtxAttrFmtList* vat)
{
    int attr;

    for (attr = 9; attr <= 20; attr++) {
        vat->attr = attr;
        GXGetVtxAttrFmt(fmt, attr, &vat->cnt, &vat->type, &vat->frac);
        vat++;
    }
    vat->attr = 0xFF;
}

void GXSetArray(GXAttr attr, const void* base_ptr, u8 stride)
{
    int cpAttr;
    unsigned long phyAddr;

    attr;
    if (attr == 25) {
        attr = 10;
    }
    cpAttr = attr - 9;
    phyAddr = (u32)base_ptr & 0x3FFFFFFF;
    GX_WRITE_SOME_REG2(8, cpAttr | 0xA0, phyAddr, cpAttr - 12);
    GX_WRITE_SOME_REG3(8, cpAttr | 0xB0, stride, cpAttr - 12);
}

void GXInvalidateVtxCache(void)
{
    GX_WRITE_U8(0x48);
}

void GXSetTexCoordGen2(int dst_coord, int func, int src_param, u32 mtx, GXBool normalize, u32 pt_texmtx)
{
    u32 reg = 0;
    u32 row;
    u32 bumprow;
    u32 form;
    int mtxIdAttr;

    form = 0;
    row = 5;
    switch (src_param) {
    case 0:
        row = 0;
        form = 1;
        break;
    case 1:
        row = 1;
        form = 1;
        break;
    case 2:
        row = 3;
        form = 1;
        break;
    case 3:
        row = 4;
        form = 1;
        break;
    case 19:
        row = 2;
        break;
    case 20:
        row = 2;
        break;
    case 4:
        row = 5;
        break;
    case 5:
        row = 6;
        break;
    case 6:
        row = 7;
        break;
    case 7:
        row = 8;
        break;
    case 8:
        row = 9;
        break;
    case 9:
        row = 10;
        break;
    case 10:
        row = 11;
        break;
    case 11:
        row = 12;
        break;
    case 12:
        bumprow;
        break;
    case 13:
        bumprow;
        break;
    case 14:
        bumprow;
        break;
    case 15:
        bumprow;
        break;
    case 16:
        bumprow;
        break;
    case 17:
        bumprow;
        break;
    case 18:
        bumprow;
        break;
    default:
        break;
    }
    switch (func) {
    case 1:
        SET_REG_FIELD(0x3B8, reg, 1, 1, 0);
        SET_REG_FIELD(0x3B9, reg, 1, 2, form);
        SET_REG_FIELD(0x3BA, reg, 3, 4, 0);
        SET_REG_FIELD(0x3BB, reg, 5, 7, row);
        break;
    case 0:
        SET_REG_FIELD(0x3BF, reg, 1, 1, 1);
        SET_REG_FIELD(0x3C0, reg, 1, 2, form);
        SET_REG_FIELD(0x3C1, reg, 3, 4, 0);
        SET_REG_FIELD(0x3C2, reg, 5, 7, row);
        break;
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
        SET_REG_FIELD(0x3D0, reg, 1, 1, 0);
        SET_REG_FIELD(0x3D1, reg, 1, 2, form);
        SET_REG_FIELD(0x3D2, reg, 3, 4, 1);
        SET_REG_FIELD(0x3D3, reg, 5, 7, row);
        SET_REG_FIELD(0x3D4, reg, 3, 12, src_param - 12);
        SET_REG_FIELD(0x3D5, reg, 3, 15, func - 2);
        break;
    case 10:
        SET_REG_FIELD(0x3D9, reg, 1, 1, 0);
        SET_REG_FIELD(0x3DA, reg, 1, 2, form);
        if (src_param == 19) {
            SET_REG_FIELD(0, reg, 3, 4, 2);
        } else {
            SET_REG_FIELD(0, reg, 3, 4, 3);
        }
        SET_REG_FIELD(0, reg, 5, 7, 2);
        break;
    default:
        break;
    }
    GX_WRITE_XF_REG(dst_coord + 0x40, reg);
    reg = 0;
    SET_REG_FIELD(0x3F8, reg, 6, 0, pt_texmtx - 64);
    SET_REG_FIELD(0x3F9, reg, 1, 8, normalize);
    GX_WRITE_XF_REG(dst_coord + 0x50, reg);
    switch (dst_coord) {
    case 0:
        SET_REG_FIELD(0x402, gx->matIdxA, 6, 6, mtx);
        break;
    case 1:
        SET_REG_FIELD(0x403, gx->matIdxA, 6, 12, mtx);
        break;
    case 2:
        SET_REG_FIELD(0x404, gx->matIdxA, 6, 18, mtx);
        break;
    case 3:
        SET_REG_FIELD(0x405, gx->matIdxA, 6, 24, mtx);
        break;
    case 4:
        SET_REG_FIELD(0x406, gx->matIdxB, 6, 0, mtx);
        break;
    case 5:
        SET_REG_FIELD(0x407, gx->matIdxB, 6, 6, mtx);
        break;
    case 6:
        SET_REG_FIELD(0x408, gx->matIdxB, 6, 12, mtx);
        break;
    default:
        SET_REG_FIELD(0x409, gx->matIdxB, 6, 18, mtx);
        break;
    }
    mtxIdAttr = dst_coord + 1;
    __GXSetMatrixIndex(mtxIdAttr);
}

void GXSetNumTexGens(u8 nTexGens)
{
    SET_REG_FIELD(0x41D, gx->genMode, 4, 0, nTexGens);
    GX_WRITE_XF_REG(0x3F, nTexGens);
    gx->dirtyState |= 4;
}
