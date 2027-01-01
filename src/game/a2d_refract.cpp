/* RTTI records, class names, base lists and virtual tables of the classes this file is the first to use. */
namespace a2d_refract_rtti {
extern "C" {
extern void* RefractDisplay_RefractTObjDesc[];
void* StructWithStructs_14[1] = { RefractDisplay_RefractTObjDesc };
}
}

/* The refraction render class trio a2d_kirbydisp.cpp installs (MObj setup RefractMObj_Setup, DObj disp RefractDObj_Disp,
 * PObj load refractPObjLoad), and RefractDisplay: the ctor builds the 32x32 IA8 refraction map, CaptureScreen copies the
 * screen into the refraction TObj's image and scales the indirect matrix. The loop constants are loaded once before the
 * loops into named locals (k0..k128) so they are coloured with the named locals; they are function statics read through
 * their address so they stay loads, and every float constant of the ctor is such a static so the pool keeps its order
 * (named statics are emitted in first-reference order, the `pin = &c` lines only place a static's first reference). */
#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "dolphin/mtx.h"
#include "dolphin/gx.h"
#include "dolphin/os.h"
#include "msl/math.h"
#include "msl/runtime.h"
#include "sysdolphin/baselib/state.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/tobj.h"
#include "sysdolphin/baselib/dobj.h"
#include "sysdolphin/baselib/pobj.h"
#include "dolphin/gx/GXEnum.h"
#include "game/a2d_game_lib.h"
#include "game/singleton.h"
#include "game/a2d_refract.h"

/* the texture matrix leads the file's data: the ctor addresses the block from it */
/* the texture matrix of the refraction map coordinates (RefractMObj_Setup, texgen 0x40) */
Mtx var_refractMapTexMtx = { { 0.5f, 0.0f, 0.0f, 0.5f }, { 0.0f, -0.5f, 0.0f, 0.5f }, { 0.0f, 0.0f, 0.0f, 1.0f } };
/* the indirect texture matrix (RefractMObj_Setup GXSetIndTexMtx; RefractDisplay::CaptureScreen scales it to the screen copy) */
f32 var_refractIndTexMtx[2][3] = { { -0.5f, 0.0f, 0.0f }, { 0.0f, -0.5f, 0.0f } };
HSD_ImageDesc RefractDisplay_ScreenImageDesc = { NULL, 0, 0, GX_TF_RGB565 };   /* the screen copy (GX_TF_RGB565 from the ctor; RefractDisplay::CaptureScreen copies the EFB into it) */
HSD_TexLODDesc RefractDisplay_ScreenLODDesc = { 1, 0.0f, 1, 1, 0 };

/* the screen copy's TObj desc (blend_flags 0x83) */
HSD_TObjDesc RefractDisplay_ScreenTObjDesc = {
    0, 0, 0, 0, { 0.0f, 0.0f, 0.0f }, { 1.0f, 1.0f, 1.0f }, { 0.0f, 0.0f, 0.0f }, 0, 0, 1, 1, 0x83, 1.0f, 1,
    &RefractDisplay_ScreenImageDesc,
    0,
    &RefractDisplay_ScreenLODDesc,
    0,
};

HSD_ImageDesc RefractDisplay_RefractImageDesc = { NULL, 0, 0, GX_TF_IA8 };   /* the refraction map (GX_TF_IA8) */
HSD_TexLODDesc RefractDisplay_RefractLODDesc = { 1, 0.0f, 1, 1, 0 };

/* the refraction map's TObj desc (id 1, src 1, blend_flags 0x81), chained to the screen copy's */
HSD_TObjDesc RefractDisplay_RefractTObjDesc = {
    0, &RefractDisplay_ScreenTObjDesc, 1, 1, { 0.0f, 0.0f, 0.0f }, { 1.0f, 1.0f, 1.0f }, { 0.0f, 0.0f, 0.0f }, 0, 0, 1, 1, 0x81, 1.0f, 1,
    &RefractDisplay_RefractImageDesc,
    0,
    &RefractDisplay_RefractLODDesc,
    0,
};

char String__a2d_refract_cpp[0x10] = "a2d_refract.cpp";

/* the refraction pass state RefractDisplay::CaptureScreen fills: its TObj (RefractMObj_Setup: HSD_TObjSetup) and the light projection matrix */
typedef struct ShadowState {
    struct HSD_TObj* tobj;
    f32 mtx[3][4];
} ShadowState;

ShadowState var_refractState;

/* the refraction MObj setup (a2d_kirbydisp.cpp refractMObjSetup, kinds 2 / 3): amb / dif to TEV colour 1 / 2 */
extern "C" void RefractMObj_Setup(struct HSD_MObj* mobj, u32 rendermode, GXColor amb, GXColor dif)
{
    GXSetTevColor(1, amb);
    GXSetTevColor(2, dif);
    HSD_TObjSetup(var_refractState.tobj);
    GXSetNumTexGens(2);
    GXSetTexCoordGen2(0, 0, 1, 0x1e, 1, 0x40);
    GXSetTexCoordGen2(1, 0, 0, 0, 0, 0x43);
    GXLoadTexMtxImm(var_refractMapTexMtx, 0x40, 0);
    GXLoadTexMtxImm(var_refractState.mtx, 0x43, 0);
    GXSetNumChans(0);
    GXSetNumTevStages(1);
    GXSetTevOrder(0, 1, 1, 0xff);
    GXSetTevColorIn(0, 0xf, 8, 2, 4);
    GXSetTevAlphaIn(0, 7, 7, 7, 4);
    GXSetTevColorOp(0, 0, 0, 0, 1, 0);
    GXSetTevAlphaOp(0, 0, 0, 0, 0, 0);
    GXSetNumIndStages(1);
    GXSetIndTexOrder(0, 0, 0);
    GXSetIndTexCoordScale(0, 0, 0);
    GXSetIndTexMtx(1, var_refractIndTexMtx, 1);
    GXSetTevIndirect(0, 0, 0, 3, 1, 0, 0, 0, 0, 0);
    GXSetColorUpdate(1);
    GXSetAlphaUpdate(0);
    /* HSD rendermode bits: 1 << 27 RENDER_ZMODE_ALWAYS, 1 << 29 RENDER_NO_ZUPDATE (refs/melee mobj.h) */
    GXSetZMode(1, (rendermode & 0x08000000) ? 7 : 3, (rendermode & 0x20000000) ? GX_FALSE : GX_TRUE);
    GXSetZCompLoc(1);
    GXSetBlendMode(0, 1, 0, 0xf);
    GXSetAlphaCompare(7, 0, 1, 7, 0);
    GXSetDither(0);
}

extern "C" void RefractDObj_Disp(HSD_DObj* dobj, Mtx vmtx, Mtx pmtx, u32 rendermode)
{
    hsdDObj.disp(dobj, vmtx, pmtx, rendermode);
    GXSetTevDirect(0);
    GXSetNumIndStages(0);
    HSD_StateInvalidate(-1);
}

/* the refract PObj class's load (a2d_kirbydisp.cpp: refractPObj.load): the parent load, then for a PObj with flag 0x2000 copy
 * each vertex's position-matrix index byte over its texture-matrix index byte in the display list */
extern "C" int refractPObjLoad(HSD_PObj* pobj, HSD_PObjDesc* desc) {
    s32 pn;
    u8* dl;
    u8* dst;
    HSD_VtxDescList* v;
    s32 r;
    s32 stride;
    s32 i;
    s32 len;
    u8* src;
    s32 j;
    s32 n;
    s32 a;
    s32 tex;

    r = hsdPObj.load(pobj, desc);
    if (r != 0) {
        return r;
    }
    if (!(HSD_PObjGetFlags(pobj) & 0x2000)) {
        return 0;
    }
    stride = 0;
    pn = -1;
    tex = -1;
    for (v = pobj->verts; v != NULL && (a = v->attr) != 0xFF; v++) {
        switch (a) {
        case 1: case 2: case 3: case 4: case 5: case 6: case 7: case 8:
            tex = stride++;
            break;
        case 0:
            pn = stride++;
            break;
        case 9: case 10:
        case 13: case 14: case 15: case 16: case 17: case 18: case 19: case 20:
            if (v->attr_type == 3) {
                stride += 2;
            } else {
                stride += 1;
            }
            break;
        case 11: case 12:
            switch (v->attr_type) {
            case 3:
                stride += 2;
                break;
            case 2:
                stride += 1;
                break;
            default:
                switch (v->comp_type) {
                case 0: case 3:
                    stride += 2;
                    break;
                case 1: case 4:
                    stride += 3;
                    break;
                case 2:
                    stride += 4;
                    break;
                }
                break;
            }
            break;
        }
    }
    if (pn == -1 || tex == -1) {
        return 0;
    }
    dl = pobj->display;
    i = 0;
    src = dl + pn;
    dst = dl + tex;
    len = pobj->n_display << 5;
    while (i < len) {
        u8* p;
        if (!(dl[i++] & 0xF8)) {
            break;
        }
        p = dl + i;
        i += 2;
        n = (p[0] << 8) | p[1];
        for (j = 0; j < n; j++) {
            dl[tex + i] = dl[pn + i];
            i += stride;
        }
    }
    DCFlushRange(dl, len);
    return 0;
}

extern "C" {
extern HSD_TObjDesc* StructWithStructs_14;
}

static inline void setImage(HSD_TObjDesc* d, void* buf, GXTexFmt fmt, u16 width, u16 height) {
    d->imagedesc->image_ptr = buf;
    d->imagedesc->format = fmt;
    d->imagedesc->width = width;
    d->imagedesc->height = height;
}

#define K(c) (*(const f32*)&c)
#define KD(c) (*(const double*)&c)
RefractDisplay::RefractDisplay() {
    RefractDisplay* self = this;
    f32 k128;
    f32 k127;
    f32 k075;
    f32 k5;
    f32 k1;
    f32 k0;
    f32 d;
    f32 stepx;
    f32 stepy;
    f32 y;
    f32 x;
    f32 yy;
    u32 j;
    u32 sub;
    u32 stride;
    u32 i;
    u32 row;
    f32 v;
    u8* p;
    double guess;
    const void* pin;
    static const f32 c2 = 2.0f;
    static const f32 cm1 = -1.0f;
    static const f32 c0 = 0.0f;
    static const double c05 = 0.5;
    static const double c3 = 3.0;
    static const f32 c1 = 1.0f;
    static const double c02 = 0.2f;
    static const f32 c5 = 5.0f;
    static const f32 c075 = 0.75f;
    static const f32 c128 = 128.0f;
    static const f32 c127 = 127.0f;
    FL_ImageAlloc(&self->screen, 0x280, 0x1E0, GX_TF_RGB565);
    FL_ImageAlloc(&self->refract, 0x20, 0x20, GX_TF_IA8);
    stride = ((u32)self->refract.width >> 2) << 5;
    stepx = K(c2) / (f32)(self->refract.width - 1);
    stepy = K(c2) / (f32)(self->refract.height - 1);
    y = K(cm1);
    k0 = *(const f32*)&c0;
    pin = &c05;
    pin = &c3;
    k1 = *(const f32*)&c1;
    pin = &c02;
    k5 = *(const f32*)&c5;
    k075 = *(const f32*)&c075;
    pin = &c128;
    k127 = *(const f32*)&c127;
    k128 = *(const f32*)&c128;
    for (j = 0; j < self->refract.height; j++) {
        yy = y * y;
        x = K(cm1);
        row = (j >> 2) * stride;
        sub = (j & 3) << 2;
        for (i = 0; i < self->refract.width; i++) {
            d = x * x + yy;
            if (d > k0) {
                guess = __frsqrte((double)d);
                volatile f32 vy;
                guess = KD(c05) * guess * (KD(c3) - guess * guess * d);
                guess = KD(c05) * guess * (KD(c3) - guess * guess * d);
                guess = KD(c05) * guess * (KD(c3) - guess * guess * d);
                vy = (f32)(d * guess);
                d = vy;
            }
            if (d > k1) {
                d = k1;
            }
            v = k5 * (d * (f32)fmod(d, KD(c02)));
            v *= k075;
            p = (u8*)self->refract.image_ptr + row + ((i >> 2) << 5) + ((i & 3) + sub) * 2;
            p[0] = k127 * (x * v) + k128;
            p[1] = k127 * (y * v) + k128;
            x += stepx;
        }
        y += stepy;
    }
    DCFlushRange(self->refract.image_ptr, GXGetTexBufferSize(self->refract.width, self->refract.height, self->refract.format, 0, 0));
    setImage(&RefractDisplay_RefractTObjDesc, self->refract.image_ptr, self->refract.format, self->refract.width, self->refract.height);
    setImage(&RefractDisplay_ScreenTObjDesc, self->screen.image_ptr, self->screen.format, self->screen.width, self->screen.height);
    self->tobj_ = HSD_TObjLoadDesc(StructWithStructs_14);
    if (self->tobj_ == NULL) {
        __assert(String__a2d_refract_cpp, 0x1C3, "tobj_");
    }
}

inline RefractDisplay* GetRefractDisplay() { return dynamic_cast<RefractDisplay*>(Singleton<RefractDisplay>::instance); }

static const f32 lit_half = 0.5f;
#define HALF (*(const f32*)&lit_half)

/* KirbyDisplayMgr::CaptureScreen passes &KirbyDisplayMgr::refract */
void RefractDisplay::CaptureScreen(HSD_CObj* cobj)
{
    HSD_ImageDesc* desc;

    var_refractState.tobj = tobj_;
    var_refractIndTexMtx[0][0] = (-0.5f * screen.width) / 640.0f;
    var_refractIndTexMtx[1][1] = (-0.5f * screen.height) / 480.0f;
    HSD_StateInvalidate(-1);
    switch (HSD_CObjGetProjectionType(cobj)) {
    case 1:
        C_MTXLightPerspective(var_refractState.mtx, cobj->projection_param.perspective.fov, cobj->projection_param.perspective.aspect, HALF, -0.5f, HALF, HALF);
        break;
    case 2:
        C_MTXLightFrustum(var_refractState.mtx, cobj->projection_param.frustum.top, cobj->projection_param.frustum.bottom, cobj->projection_param.frustum.left, cobj->projection_param.frustum.right, cobj->near, HALF, -0.5f, HALF, HALF);
        break;
    case 3:
    default:
        C_MTXLightOrtho(var_refractState.mtx, cobj->projection_param.ortho.top, cobj->projection_param.ortho.bottom, cobj->projection_param.ortho.left, cobj->projection_param.ortho.right, HALF, -0.5f, HALF, HALF);
        break;
    }
    desc = RefractDisplay_ScreenTObjDesc.imagedesc;
    GXSetTexCopySrc(0, 0, desc->width, desc->height);
    GXSetTexCopyDst(desc->width, desc->height, desc->format, 0);
    GXCopyTex(desc->image_ptr, 0);
    GXPixModeSync();
    GXInvalidateTexAll();
}
