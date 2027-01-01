#include "types.h"
#include "game/a2d_game_lib.h"
#include "game/lbvector.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/tobj.h"
#include "sysdolphin/baselib/cobj.h"
#include "dolphin/gxcolor.h"
#include "dolphin/mtx.h"
#include "dolphin/gx.h"
#include "dolphin/gx/GXStruct.h"
#include "game/a2d_postdrawlist.h"
#include "sysdolphin/baselib/state.h"
#include "game/a2d_postdraw.h"
extern "C" {

GXTexObj var_postDrawScreenTexObj;
GXTexObj var_postDrawIndTexObj;
GXTexObj var_postDrawMaskTexObj;

/* the post-draw quad: d0 the EFB copy (GX_TEXMAP0), d1 the indirect texture (map 1, slot 9 GetIndTex), d2 the alpha
 * mask (map 2, texcoord TEXMTX2; TEV stage 1 alpha = its alpha - 255 * alpha: slot 8 GetMaskTex); t1 / s1 the slot 13
 * GetUVScale factors, which FL_DrawScreenQuad multiplies into the quad's texcoords */
void PostDrawEffect_DrawQuad(HSD_ImageDesc* d0, HSD_ImageDesc* d1, HSD_ImageDesc* d2, f32 alpha, f32 x, f32 y, f32 t1, f32 s1)
{
    s32 numTexGens;
    GXColor color;
    u16 width;
    f32 rows;

    numTexGens = 1;
    color.a = 255.0f * alpha;
    GXInitTexObj(&var_postDrawScreenTexObj, d0->image_ptr, d0->width, d0->height, d0->format, 0, 0, d0->mipmap);
    GXLoadTexObj(&var_postDrawScreenTexObj, 0);
    if (d1 != NULL) {
        GXInitTexObj(&var_postDrawIndTexObj, d1->image_ptr, d1->width, d1->height, d1->format, 2, 2, d1->mipmap);
        GXLoadTexObj(&var_postDrawIndTexObj, 1);
        numTexGens += 1;
        GXSetNumIndStages(1);
        GXSetIndTexOrder(0, 1, 1);
        GXSetTevIndirect(0, 0, 0, 7, 1, 0, 0, 0, 0, 0);
        GXSetTevOrder(0, 0, 0, 0xFF);
    } else {
        GXSetTevDirect(0);
        GXSetNumIndStages(0);
    }
    if (d2 != NULL) {
        GXInitTexObj(&var_postDrawMaskTexObj, d2->image_ptr, d2->width, d2->height, d2->format, 0, 0, d2->mipmap);
        GXLoadTexObj(&var_postDrawMaskTexObj, 2);
        GXSetTexCoordGen2(2, 1, 4, 0x24, 0, 0x7D);
        GXSetNumTexGens(numTexGens + 1);
        GXSetNumTevStages(2);
        GXSetTevKColor(0, color);
        GXSetTevKAlphaSel(1, 0x1C);
        GXSetTevOrder(1, 2, 2, 0xFF);
        GXSetTevColorIn(1, 0xF, 0xF, 0xC, 0);
        GXSetTevColorOp(1, 0, 0, 0, 1, 0);
        GXSetTevAlphaIn(0, 7, 7, 7, 7);
        GXSetTevAlphaOp(0, 0, 0, 0, 1, 0);
        GXSetTevAlphaIn(1, 6, 7, 7, 4);
        GXSetTevAlphaOp(1, 1, 0, 0, 1, 0);
    } else {
        GXSetNumTexGens(numTexGens);
        GXSetNumTevStages(1);
        GXSetTevColor(1, color);
        GXSetTevAlphaIn(0, 1, 7, 7, 6);
        GXSetTevAlphaOp(0, 1, 0, 0, 1, 0);
    }
    GXClearVtxDesc();
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XY, GX_F32, 0);
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    width = d0->width;
    rows = d0->height / GXGetTexObjHeight(&var_postDrawScreenTexObj);
    FL_DrawScreenQuad(x, y, width, d0->height, width / GXGetTexObjWidth(&var_postDrawScreenTexObj), rows, s1, t1);
}

void PostDrawEffect::GetIndMtx(f32 (*m)[3])
{
    m[0][0] = 0.5f;
    m[0][1] = 0.0f;
    m[0][2] = 1.0f;
    m[1][0] = 0.0f;
    m[1][1] = 0.5f;
    m[1][2] = 1.0f;
}

static inline void setSize(PostDrawEffectContainer* e, s32 w, s32 h)
{
    if (w > e->maxWidth) w = e->maxWidth;
    if (h > e->maxHeight) h = e->maxHeight;
    e->efbImage->width = w;
    e->efbImage->height = h;
}

/* xmax / ymax are assigned inside the reject test and tw / th are used twice (clip limit, then unclipped size): that
 * and the order of the locals give the original's registers. */
void PostDrawEffect::Draw(HSD_CObj* cobj, ProjParams* proj, HSD_RectS16* rect)
{
    PostDrawEffectContainer* efb;
    HSD_ImageDesc* desc;
    s16 xlo, ylo;
    s32 w, h;
    s16 padL, padT, padR, padB;
    s16 xhi, yhi;
    s16 xmax, ymax;
    s32 tw; /* right limit, then the unclipped width */
    s32 th; /* bottom limit, then the unclipped height */
    HSD_ImageDesc* mask;
    HSD_ImageDesc* indTex;
    f32 tx, ty, sx, sy;
    Mtx m;
    f32 u, v;
    Mtx m3;
    Mtx m2;
    Mtx m4;
    Mtx m5;

    if (!enabled) return;
    switch (type) {
    case 3: {
        Vec3 p = joint->translate;
        Vec3 o;
        f32 hh, ww;
        p.x += offset[0];
        p.y = p.y + offset[1];
        p.z += offset[2];
        lbvector_ProjectWorldToScreenPV(cobj, &p, &o, 1, proj);
        FL_ProjectExtentToScreen(cobj, proj, &p, &ww, &hh, width, height);
        ww *= scale[0];
        hh *= scale[1];
        xlo = o.x - ww;
        ylo = o.y - hh;
        xhi = o.x + ww;
        yhi = o.y + hh;
        break;
    }
    case 2: {
        Vec3 p = pos;
        Vec3 o;
        f32 hh, ww;
        p.x = p.x + offset[0];
        p.y = p.y + offset[1];
        p.z = p.z + offset[2];
        lbvector_ProjectWorldToScreenPV(cobj, &p, &o, 1, proj);
        FL_ProjectExtentToScreen(cobj, proj, &p, &ww, &hh, width, height);
        ww *= scale[0];
        hh *= scale[1];
        xlo = o.x - ww;
        ylo = o.y - hh;
        xhi = o.x + ww;
        yhi = o.y + hh;
        break;
    }
    case 1: {
        long cx;
        long cy;
        int hw;
        cx = pos.x + offset[0];
        cy = pos.y + offset[1];
        hw = (width * scale[0]) * 0.5f;
        int hh = 0.5f * (height * scale[1]);
        xlo = cx - hw;
        ylo = cy - hh;
        xhi = cx + hw;
        yhi = cy + hh;
        break;
    }
    }
    if (xhi < rect->xmin || yhi < rect->ymin || xlo > (xmax = rect->xmax) || ylo > (ymax = rect->ymax)) return;
    if (xhi >= xmax) {
        tw = xmax + 1;
        padR = xhi;
        padR -= tw;
        xhi = tw;
    } else padR = 0;
    if (yhi >= ymax) {
        th = ymax + 1;
        padB = yhi;
        padB -= th;
        yhi = th;
    } else padB = 0;
    if (xlo < 0) {
        padL = -xlo;
        xlo = 0;
    } else padL = 0;
    if (ylo < 0) {
        padT = -ylo;
        ylo = 0;
    } else padT = 0;
    xlo = xlo & ~1;
    xhi = xhi & ~1;
    ylo = ylo & ~1;
    yhi = yhi & ~1;
    w = xhi - xlo;
    h = yhi - ylo;
    if (w <= 0 || h <= 0) return;
    efb = dynamic_cast<PostDrawEffectContainer*>(Singleton<PostDrawEffectContainer>::instance);
    setSize(efb, w, h);
    desc = efb->efbImage;
    mask = GetMaskTex();
    indTex = GetIndTex();
    HSD_ImageDescCopyFromEFB(desc, xlo, ylo, 0, 1);
    GXGetTexBufferSize(desc->width, desc->height, desc->format, 0, 0);
    tw = padL + padR + w;
    th = padT + padB + h;
    tx = (f32)padL / (f32)tw;
    ty = (f32)padT / (f32)th;
    sx = (f32)w / (f32)tw;
    sy = (f32)h / (f32)th;
    PSMTXScale(m, sx, sy, 0.0f);
    if (indTex != NULL) {
        GetIndTexMtx(m2);
        PSMTXConcat(m2, m, m2);
        PSMTXTrans(m3, tx / sx, ty / sy, 0.0f);
        PSMTXConcat(m2, m3, m2);
        GetIndMtx(indMtx);
        GXLoadTexMtxImm(m2, 0x21, 1);
        GXSetIndTexMtx(1, indMtx, 1);
    }
    if (mask != NULL) {
        PSMTXTrans(m4, tx / sx, ty / sy, 0.0f);
        PSMTXConcat(m, m4, m4);
        GXLoadTexMtxImm(m4, 0x24, 1);
    }
    GetTexMtx(m5);
    GXLoadTexMtxImm(m5, 0x1E, 1);
    GetUVScale(&u, &v);
    PostDrawEffect_DrawQuad(desc, indTex, mask, alpha, xlo, ylo, u, v);
}

}

/* PostDrawEffectContainer */

extern "C" void PostDrawEffectContainer_Draw(PostDrawEffectContainer* self, s32 pass) {
    HSD_RectS16 vp;
    ProjParams proj;
    PostDrawEffect* node;

    if ((s32)HSD_CObjSetCurrent(self->orthoCObj) != 0) {
        lbvector_GetPVParam(self->cobj, &proj);
        FL_SetupScreenDraw(self->orthoCObj);
        HSD_CObjGetViewport(self->orthoCObj, &vp);
        GXSetCullMode(2);
        GXSetZMode(0, 7, 0);
        GXSetTexCoordGen2(0, 1, 4, 0x1E, 0, 0x7D);
        GXSetTexCoordGen2(1, 1, 4, 0x21, 0, 0x7D);
        GXSetTevColorIn(0, 0xF, 0xF, 0xC, 8);
        GXSetTevColorOp(0, 0, 0, 0, 1, 0);
        GXSetBlendMode(1, 4, 5, 0);
        node = FirstPostDrawEffect();
        while (node != NULL) {
            if (node->pass == pass) {
                node->Draw(self->cobj, &proj, &vp);
            }
            node = node->nextT();
        }
        GXSetTevDirect(0);
        GXSetNumIndStages(0);
        HSD_StateInvalidate(-1);
        HSD_CObjEndCurrent();
    }
}
