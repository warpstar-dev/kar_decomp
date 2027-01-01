/*
 * sysdolphin baselib psdisptev.c: the particle TEV setup (psSetupTevCommon, psSetupTevInvalidState, psSetupTev),
 * Melee psdisptev.c's three functions in its order; prevTev is its .sbss (8-aligned after psdisp.c's statics).
 */
#include "types.h"
#include "dolphin/gx.h"
#include "sysdolphin/baselib/psdisptev.h"
#include "sysdolphin/baselib/psstructs.h"

u32 prevTev[2];

void psSetupTevCommon(void)
{
    GXSetTevOrder(0, 0, 0, 4);
    GXSetTevColorOp(0, 0, 0, 0, 1, 0);
    GXSetTevAlphaOp(0, 0, 0, 0, 1, 0);
    GXSetTevOrder(1, 0, 0, 4);
    GXSetTevColorOp(1, 0, 0, 0, 1, 0);
    GXSetTevAlphaOp(1, 0, 0, 0, 1, 0);
    GXSetTevOrder(2, 0, 0, 4);
    GXSetTevColorOp(2, 0, 0, 0, 1, 0);
    GXSetTevAlphaOp(2, 0, 0, 0, 1, 0);
    GXSetTevSwapMode(0, 0, 0);
    GXSetTevSwapMode(1, 0, 0);
    GXSetTevSwapMode(2, 0, 0);
}

void psSetupTevInvalidState(void)
{
    prevTev[0] = -1;
}

/* psSetupTev (Melee psdisptev.c): pp->kind is read twice (the mask test and the bit clear), as through a volatile view */
void psSetupTev(volatile HSD_Particle* p)
{
    u32 temp = p->kind;
    temp &= 0x80100480;
    if (temp == prevTev[0]) {
        return;
    }
    prevTev[0] = temp;
    switch (temp) {
    case 0x80000080:
        p->kind &= 0xFFFFFF7F;
        prevTev[0] &= 0xFFFFFF7F;
    case 0x80000000:
        GXSetNumTevStages(2);
        GXSetNumTexGens(0);
        GXSetTevOrder(0, 0xff, 0xff, 4);
        GXSetTevColorIn(0, 0xf, 6, 0xa, 0xf);
        GXSetTevAlphaIn(0, 3, 7, 7, 7);
        GXSetTevColorIn(1, 0xf, 2, 0, 0xf);
        GXSetTevAlphaIn(1, 7, 1, 0, 7);
        break;

    case 0x80:
        p->kind &= 0xFFFFFF7F;
        prevTev[0] &= 0xFFFFFF7F;
    case 0x0:
        GXSetNumTevStages(1);
        GXSetNumTexGens(0);
        GXSetTevOrder(0, 0xff, 0xff, 4);
        GXSetTevColorIn(0, 2, 0xf, 0xf, 0xf);
        GXSetTevAlphaIn(0, 1, 7, 7, 7);
        break;

    case 0x80000480:
        GXSetNumTevStages(3);
        GXSetNumTexGens(1);
        GXSetTevOrder(0, 0, 0, 4);
        GXSetTevColorIn(0, 4, 2, 8, 0xf);
        GXSetTevAlphaIn(0, 2, 1, 4, 7);
        GXSetTevColorIn(1, 0xf, 6, 0, 0xf);
        GXSetTevAlphaIn(1, 7, 3, 0, 7);
        GXSetTevColorIn(2, 0xf, 0xa, 0, 0xf);
        GXSetTevAlphaIn(2, 0, 7, 7, 7);
        break;

    case 0x80000400:
        GXSetNumTevStages(2);
        GXSetNumTexGens(1);
        GXSetTevOrder(0, 0, 0, 4);
        GXSetTevColorIn(0, 0xf, 6, 0xa, 0xf);
        GXSetTevAlphaIn(0, 3, 7, 7, 7);
        GXSetTevColorIn(1, 0xf, 8, 0, 0xf);
        GXSetTevAlphaIn(1, 7, 4, 0, 7);
        break;

    case 0x400:
    case 0x480:
        GXSetNumTevStages(1);
        GXSetNumTexGens(1);
        GXSetTevOrder(0, 0, 0, 4);
        GXSetTevColorIn(0, 4, 2, 8, 0xf);
        GXSetTevAlphaIn(0, 2, 1, 4, 7);
        break;

    case 0x100400:
        GXSetNumTevStages(1);
        GXSetNumTexGens(1);
        GXSetTevOrder(0, 0, 0, 4);
        GXSetTevOp(0, 0);
        break;

    case 0x100480:
        GXSetNumTevStages(2);
        GXSetNumTexGens(1);
        GXSetTevOrder(0, 0, 0, 4);
        GXSetTevColorIn(0, 4, 2, 8, 0xf);
        GXSetTevAlphaIn(0, 2, 1, 4, 7);
        GXSetTevColorIn(1, 0, 0xf, 0xf, 0xf);
        GXSetTevAlphaIn(1, 7, 5, 0, 7);
        break;

    case 0x80100400:
        GXSetNumTevStages(2);
        GXSetNumTexGens(1);
        GXSetTevOrder(0, 0, 0, 4);
        GXSetTevColorIn(0, 0xf, 6, 0xa, 0xf);
        GXSetTevAlphaIn(0, 7, 3, 5, 7);
        GXSetTevColorIn(1, 0xf, 8, 0, 0xf);
        GXSetTevAlphaIn(1, 7, 4, 0, 7);
        break;

    case 0x80100480:
        GXSetNumTevStages(3);
        GXSetNumTexGens(1);
        GXSetTevOrder(0, 0, 0, 4);
        GXSetTevColorIn(0, 4, 2, 8, 0xf);
        GXSetTevAlphaIn(0, 2, 1, 4, 7);
        GXSetTevColorIn(1, 0xf, 6, 0, 0xf);
        GXSetTevAlphaIn(1, 7, 3, 0, 7);
        GXSetTevColorIn(2, 0xf, 0xa, 0, 0xf);
        GXSetTevAlphaIn(2, 7, 5, 0, 7);
        break;

    case 0x100080:
        p->kind &= 0xFFFFFF7F;
        prevTev[0] &= 0xFFFFFF7F;
    case 0x100000:
        GXSetNumTevStages(1);
        GXSetNumTexGens(0);
        GXSetTevOrder(0, 0xff, 0xff, 4);
        GXSetTevColorIn(0, 0xa, 0xf, 0xf, 0xf);
        GXSetTevAlphaIn(0, 5, 7, 7, 7);
        break;

    case 0x80100080:
        p->kind &= 0xFFFFFF7F;
        prevTev[0] &= 0xFFFFFF7F;
    case 0x80100000:
        GXSetNumTevStages(2);
        GXSetNumTexGens(0);
        GXSetTevOrder(0, 0xff, 0xff, 4);
        GXSetTevColorIn(0, 0xf, 6, 0xa, 0xf);
        GXSetTevAlphaIn(0, 7, 3, 5, 7);
        GXSetTevColorIn(1, 0xf, 2, 0, 0xf);
        GXSetTevAlphaIn(1, 7, 1, 0, 7);
        break;
    }
}
