#include "types.h"
#include "dolphin/gx.h"
#include "game/fl_texture.h"
#include "dolphin/gx/GXStruct.h"
#include "dolphin/gx/GXEnum.h"
#include "dolphin/gx/GXVert.h"
#include "game/heap.h"

void FL_SetupTexObjTev(void)
{
    GXSetBlendMode(1, 4, 5, 0);
    GXSetNumTexGens(1);
    GXSetChanCtrl(4, 0, 0, 0, 0, 0, 2);
    GXSetNumChans(1);
    GXSetTexCoordGen2(0, 1, 4, 0x3c, 0, 0x7d);
    GXSetNumTevStages(1);
    GXSetTevOrder(0, 0, 0, 0xff);
    GXSetTevColorIn(0, 0xf, 0xf, 0xc, 8);
    GXSetTevColorOp(0, 0, 0, 0, 1, 0);
    GXSetTevAlphaIn(0, 7, 7, 6, 4);
    GXSetTevAlphaOp(0, 0, 0, 0, 1, 0);
}

void FL_LoadTexObj(u32 width, u32 height, GXTexFmt fmt, void* image) {
    GXTexObj obj;
    GXInitTexObj((struct _GXTexObj*)&obj, image, width, height, fmt, 0, 0, 0);
    GXLoadTexObj((struct _GXTexObj*)&obj, 0);
}

void FL_LoadTexObjCI(u32 width, u32 height, GXTexFmt fmt, void* image, s32 tlutFmt, void* lut) {
    GXTlutObj tlut;
    GXTexObj tex;

    GXInitTlutObj(&tlut, lut, tlutFmt, 0);
    GXLoadTlut(&tlut, 0);
    GXInitTexObjCI(&tex, image, (u16)width, (u16)height, fmt, 0, 0, 0, 0);
    GXLoadTexObj(&tex, 0);
}

/* Draws the image as one textured quad with its top-left corner at (x, y). The object is
 * read-only here: the width / height loads do not alias the FIFO stores. */
void FL_Texture2DBase::draw(s32 x, s32 y) const
{
    f32 zero = 0.0f;
    f32 one = 1.0f;

    load();
    GXInvalidateVtxCache();
    GXClearVtxDesc();
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XY, GX_F32, 0);
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition2f32(x, y);
    GXTexCoord2f32(zero, zero);
    GXPosition2f32(x + width_, y);
    GXTexCoord2f32(one, zero);
    GXPosition2f32(x + width_, y + height_);
    GXTexCoord2f32(one, one);
    GXPosition2f32(x, y + height_);
    GXTexCoord2f32(zero, one);
}
