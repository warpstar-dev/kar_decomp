#include "types.h"
#include "msl/math_ppc.h"
#include "msl/float.h"

#include "sysdolphin/baselib/debug.h"

#include "sysdolphin/baselib/hsdtypes.h"

#include "sysdolphin/baselib/class.h"
#include "sysdolphin/baselib/object.h"

#include "dolphin/gxcolor.h"

#include "dolphin/mtxtypes.h"

#include "msl/math_inline.h"
#include "sysdolphin/baselib/psstructs.h"

#include "sysdolphin/baselib/psdisp.h"

#include "dolphin/mtx.h"

#include "sysdolphin/baselib/particle.h"

#include "dolphin/os/OSError.h"

#include "sysdolphin/baselib/cobj.h"

#include "sysdolphin/baselib/state.h"

#include "msl/runtime.h"

#include "dolphin/gx.h"

#include "sysdolphin/baselib/lobj.h"

#include "dolphin/gx/GXVert.h"
#include "sysdolphin/baselib/fog.h"
#include "sysdolphin/baselib/tobj.h"
#include "sysdolphin/baselib/mtx.h"
#include "msl/trig_inline.h"

static inline void vtxColor4u8(u8 r, u8 g, u8 b, u8 a)
{
    GXWGFifo.u8 = r;
    GXWGFifo.u8 = g;
    GXWGFifo.u8 = b;
    GXWGFifo.u8 = a;
}

u8 psFrameNum = 0x7B;

static inline void HSD_FogRef(HSD_Fog* fog)
{
    if (fog != NULL) {
        ref_INC(fog);
    }
}

static inline void HSD_FogUnref(HSD_Fog* fog)
{
    if (fog != NULL && ref_DEC(fog)) {
        hsdDelete(fog);
    }
}

static s32 prevPointSize;
static s32 prevLineWidth;
static f32 rightPlusUpX;
static f32 rightMinusUpX;
static f32 rightPlusUpY;
static f32 rightMinusUpY;
static f32 rightPlusUpZ;
static f32 rightMinusUpZ;
static s32 prevBlendMode;
static s32 prevChanCtrl;
static GXColor prevChanMat;
static GXColor prevChanAmb;
static GXColor prevColorPrim;
static GXColor prevColorEnv;
static GXColor prevColorMat;
static s32 prevCurrentMtx;
static HSD_Fog* particleFog;

void psSetFog(HSD_Fog* fog)
{
    if (particleFog != NULL) {
        HSD_FogUnref(particleFog);
    }
    if (fog != NULL) {
        HSD_FogRef(fog);
    }
    particleFog = fog;
}

void psRemoveFog(void)
{
    if (particleFog != NULL) {
        HSD_FogUnref(particleFog);
        particleFog = NULL;
    }
}

static inline void getColorPrimEnv(HSD_Particle* pp, GXColor* primCol,
                                   GXColor* envCol)
{
    if (pp->primColCount) {
        int scale = 65536 * pp->primColRemain / pp->primColCount;
        primCol->r = ((pp->primColTarget.r << 16) +
                      (pp->primCol.r - pp->primColTarget.r) * scale) >>
                     16;
        primCol->g = ((pp->primColTarget.g << 16) +
                      (pp->primCol.g - pp->primColTarget.g) * scale) >>
                     16;
        primCol->b = ((pp->primColTarget.b << 16) +
                      (pp->primCol.b - pp->primColTarget.b) * scale) >>
                     16;
        primCol->a = ((pp->primColTarget.a << 16) +
                      (pp->primCol.a - pp->primColTarget.a) * scale) >>
                     16;
    } else {
        *primCol = pp->primCol;
    }
    if (pp->envColCount) {
        int scale = 65536 * pp->envColRemain / pp->envColCount;
        envCol->r = ((pp->envColTarget.r << 16) +
                     (pp->envCol.r - pp->envColTarget.r) * scale) >>
                    16;
        envCol->g = ((pp->envColTarget.g << 16) +
                     (pp->envCol.g - pp->envColTarget.g) * scale) >>
                    16;
        envCol->b = ((pp->envColTarget.b << 16) +
                     (pp->envCol.b - pp->envColTarget.b) * scale) >>
                    16;
        envCol->a = ((pp->envColTarget.a << 16) +
                     (pp->envCol.a - pp->envColTarget.a) * scale) >>
                    16;
    } else {
        *envCol = pp->envCol;
    }
}

static inline void getColorMatAmb(HSD_Particle* pp, GXColor* matCol,
                                  GXColor* ambCol)
{
    if (pp->matColCount) {
        int scale = 65536 * pp->matColRemain / pp->matColCount;
        u8 rgb = ((pp->matRGBTarget << 16) +
                  (pp->matRGB - pp->matRGBTarget) * scale) >>
                 16;
        matCol->r = matCol->g = matCol->b = rgb;
        matCol->a =
            ((pp->matATarget << 16) + (pp->matA - pp->matATarget) * scale) >>
            16;
    } else {
        matCol->r = matCol->g = matCol->b = pp->matRGB;
        matCol->a = pp->matA;
    }
    if (pp->ambColCount) {
        int scale = 65536 * pp->ambColRemain / pp->ambColCount;
        u8 rgb = ((pp->ambRGBTarget << 16) +
                  (pp->ambRGB - pp->ambRGBTarget) * scale) >>
                 16;
        ambCol->r = ambCol->g = ambCol->b = rgb;
        ambCol->a =
            ((pp->ambATarget << 16) + (pp->ambA - pp->ambATarget) * scale) >>
            16;
    } else {
        ambCol->r = ambCol->g = ambCol->b = pp->ambRGB;
        ambCol->a = pp->ambA;
    }
}

#define ABS(x) ((x) < 0.0f ? -(x) : (x))

void calcTornadoLastPos(HSD_Particle* pp, f32* x, f32* y, f32* z)
{
    f32 radius;
    f32 px, py, pz;
    f32 sina, sinb, cosa, cosb;
    f32 vx0, vz0;
    HSD_Generator* gp;

    gp = pp->gen;
    if (gp == NULL) {
        *x = pp->pos.x;
        *y = pp->pos.y;
        *z = pp->pos.z;
        return;
    }

    sina = psdisp_sin(pp->grav);
    sinb = psdisp_sin(pp->fric);
    cosa = psdisp_cos(pp->grav);
    cosb = psdisp_cos(pp->fric);

    vz0 = pp->vel.z - gp->aux.tornado.vel;
    vx0 = pp->vel.x - gp->grav;

    radius = ABS(gp->radius);
    radius += vz0 * (f32) tan(ABS(gp->angle));
    radius *= pp->vel.y;
    px = radius * psdisp_cos(vx0);
    py = radius * psdisp_sin(vx0);
    pz = vz0;

    *x = px * cosb + pz * sinb + gp->pos.x;
    *y = -px * sina * sinb + py * cosa + pz * sina * cosb + gp->pos.y;
    *z = -px * cosa * sinb - py * sina + pz * cosa * cosb + gp->pos.z;
}

f32 psdisp_cos(f32 x)
{
    if (x) {
        x += 1.5707963267948966;
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 1.0f;
}

f32 psdisp_sin(f32 x)
{
    if (x) {
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 0.0f;
}

void psCalcTornadoLastPosAppSRT(HSD_Particle* pp, f32* x, f32* y, f32* z)
{
    Vec3 v;
    Mtx mtx;
    HSD_psAppSRT* srt;

    calcTornadoLastPos(pp, x, y, z);
    srt = pp->appsrt;
    HSD_MtxSRT(mtx, &srt->scale, &srt->rot, &srt->translate, NULL);
    v.x = *x;
    v.y = *y;
    v.z = *z;
    PSMTXMultVec(mtx, &v, &v);
    *x = v.x;
    *y = v.y;
    *z = v.z;
}

#include "dolphin/gx/GXEnum.h"
#include "dolphin/gx/GXStruct.h"
#include "sysdolphin/baselib/pslist.h"
#include "sysdolphin/baselib/psdisptev.h"
#include "sysdolphin/baselib/util.h"

static u8 billboard_tex0_u8[] __attribute__((aligned(32))) = {
    0, 1, 0, 0, 1, 0, 1, 1, 1, 1, 1, 0, 0, 0, 0, 1,
    0, 0, 0, 1, 1, 1, 1, 0, 1, 0, 1, 1, 0, 1, 0, 0,
};

static Mtx vmtx;
static f32 prj[7];
static Mtx pvmtx;
static Mtx rvmtx;
static Mtx bbmtx; /* the billboard rotation (HSD_MtxGetRotationMtx of rvmtx) */

/* psUpdateBillboardAxes: the camera's right +/- up axes (rvmtx columns 0 / 1), scaled per particle by psDispSub */

static inline void psSetColor(GXColor* color, u8 value)
{
    color->r = value;
    color->g = value;
    color->b = value;
    color->a = value;
}

static inline void psSetupVtxFormat(int format, int has_color, int has_texture, int texture_type)
{
    GXSetVtxAttrFmt(format, GX_VA_POS, GX_TEX_ST, GX_RGBA6, 0U);
    if (has_color) {
        GXSetVtxAttrFmt(format, GX_VA_CLR0, GX_TEX_ST, GX_RGBA8, 0U);
    }
    if (has_texture) {
        GXSetVtxAttrFmt(format, GX_VA_TEX0, GX_TEX_ST, texture_type, 0U);
    }
}

static inline void setupChanCtrl(HSD_Particle* pp)
{
    u32 chan_state = pp->kind & 0x80100000;

    if (chan_state != (u32) prevChanCtrl) {
        prevChanCtrl = chan_state;
        GXSetNumChans(1);
        switch (prevChanCtrl) {
        case 0x100000:
            GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, 0, GX_DF_NONE, GX_AF_NONE);
            break;
        case 0x80000000:
            GXSetChanCtrl(GX_COLOR0, GX_TRUE, GX_SRC_REG, GX_SRC_REG, HSD_LObjGetLightMaskDiffuse(),
                          GX_DF_NONE, HSD_LObjGetLightMaskAttnFunc() ? GX_AF_SPOT : GX_AF_NONE);
            GXSetChanCtrl(GX_ALPHA0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_NONE, GX_AF_NONE);
            break;
        case 0x80100000:
            GXSetChanCtrl(GX_COLOR0, GX_TRUE, GX_SRC_REG, GX_SRC_REG, HSD_LObjGetLightMaskDiffuse(),
                          GX_DF_NONE, HSD_LObjGetLightMaskAttnFunc() ? GX_AF_SPOT : GX_AF_NONE);
            GXSetChanCtrl(GX_ALPHA0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, 0, GX_DF_NONE, GX_AF_NONE);
            break;
        default:
            GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_NONE, GX_AF_NONE);
            break;
        }
        GXSetChanCtrl(GX_COLOR1A1, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_NONE, GX_AF_NONE);
    }
}

static inline void setBlendMode(int blend_mode)
{
    if (prevBlendMode != blend_mode) {
        prevBlendMode = blend_mode;
        switch (blend_mode) {
        case 0:
            GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
            break;
        case 1:
            GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_CLEAR);
            break;
        case 2:
            GXSetBlendMode(GX_BM_SUBTRACT, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
            break;
        case 3:
            GXSetBlendMode(GX_BM_BLEND, GX_BL_DSTCLR, GX_BL_ZERO, GX_LO_CLEAR);
            break;
        default:
            OSReport("Particle:setBlendMode:Unknown mode\n");
            break;
        }
    }
}

static inline void psSetCurrentMtx(int idx)
{
    if (prevCurrentMtx != idx) {
        prevCurrentMtx = idx;
        GXSetCurrentMtx(idx);
    }
}

static inline void psUpdateBillboardAxes(const Mtx inv_view)
{
    rightPlusUpX = inv_view[0][0] + inv_view[0][1];
    rightMinusUpX = inv_view[0][0] - inv_view[0][1];
    rightPlusUpY = inv_view[1][0] + inv_view[1][1];
    rightMinusUpY = inv_view[1][0] - inv_view[1][1];
    rightPlusUpZ = inv_view[2][0] + inv_view[2][1];
    rightMinusUpZ = inv_view[2][0] - inv_view[2][1];
}

static inline void psPosition3f32(f32 x, f32 y, f32 z)
{
    GXWGFifo.f32 = x;
    GXWGFifo.f32 = y;
    GXWGFifo.f32 = z;
}

static inline void psTexCoord1x8(u8 s)
{
    GXWGFifo.u8 = s;
}

static inline void psLOD(GXTexObj* o, GXTexFilter mn, GXTexFilter mag) { GXInitTexObjLOD(o, mn, mag, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1); }
void psDispParticles(u32 target_link, u32 sw)
{
    s32 linkNo;
    s32 alpha_compare_mode;
    u8 prevACmpParam1;
    u8 prevACmpParam2;
    s32 needs_setup;
    HSD_Particle* pp;
    u8* prevTex;
    u32 prevTexEdge;
    u32 prevMirror;
    u16* prevLut;
    HSD_TlutDesc tlutdesc;
    HSD_TlutDesc* td = &tlutdesc;
    GXTexObj texObj;
    HSD_Particle* sorted_particles;
    HSD_Particle* non_edge_particles;
    psdisp_Mtx billboard_mtx;
    f32 y2;
    GXTlutObj gx_tlut_obj;
    s32 prev_tex_interp_near;
    u32 prev_kind;

    alpha_compare_mode = 0;
    prev_tex_interp_near = 0;
    prevACmpParam1 = 0;
    prevACmpParam2 = 0xFF;
    needs_setup = 1;
    if (sw == 0) {
        u8 n = 1;
        if (psFrameNum < 0xFF) {
            n = psFrameNum + 1;
        }
        psFrameNum = n;
        return;
    }
    for (linkNo = 0; linkNo < 32; linkNo++) {
        if (target_link & (1 << linkNo)) {
            psSortParticleList(linkNo, &sorted_particles, &non_edge_particles);
            switch (sw) {
            case 1:
                pp = sorted_particles;
                break;
            case 2:
                pp = non_edge_particles;
                break;
            default:
                continue;
            }
            while (pp != NULL) {
                u8* form = NULL;
                HSD_PSTexGroup* tex_group = NULL;
                HSD_PSFormGroup* form_group = NULL;
                int fmt;
                u8** tex_table;
                u32 width;
                u32 height;
                void* image;
                int blend_mode;
                u8 alpha0;
                u8 alpha1;
                int wrap_s;
                int wrap_t;
                f32 scale_s;
                f32 scale_t;

                if ((sw == 1) && !(pp->kind & 8)) {
                    break;
                }
                if (!(pp->size < FLT_EPSILON)) {
                    if (needs_setup != 0) {
                        prevLut = NULL;
                        prevPointSize = -1;
                        prevTex = NULL;
                        prevLineWidth = -1;
                        prevChanCtrl = -1;
                        psSetupTevInvalidState();
                        prevMirror = (u32) -1;
                        prev_kind &= 0xFEFFFFFF;
                        prevTexEdge = (u32) -1;
                        HSD_FogSet(NULL);
                        prevChanMat.r = prevChanMat.g =
                            prevChanMat.b = 0xFF;
                        prevChanAmb.r = prevChanAmb.g =
                            prevChanAmb.b = 0xFF;
                        prevChanMat.a = prevChanAmb.a = 0xFF;
                        GXSetChanMatColor(GX_COLOR0A0, prevChanMat);
                        GXSetChanAmbColor(GX_COLOR0A0, prevChanAmb);
                        psSetupTevInvalidState();
                        psSetupTevCommon();
                        psSetColor(&prevColorPrim, 0xFF);
                        psSetColor(&prevColorEnv, 0);
                        psSetColor(&prevColorMat, 0xFF);
                        GXSetTevColor(GX_TEVREG0, prevColorPrim);
                        GXSetTevColor(GX_TEVREG1, prevColorEnv);
                        GXSetTevColor(GX_TEVREG2, prevColorMat);
                        prevBlendMode = -1;
                        GXSetZCompLoc(GX_FALSE);
                        HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), vmtx);
                        PSMTXInverse(vmtx, rvmtx);
                        {
                            f32 w0;
                            f32 x_offset;
                            f32 x_scale;
                            f32 w1;
                            f32 y_offset;
                            f32 y_scale;
                            f32 w2;
                            f32 w3;
                            f32 y0;
                            f32 y1;

                            GXGetProjectionv(prj);
                            if (0.0f == prj[0]) {
                                pvmtx[0][0] = prj[1] * vmtx[0][0] + prj[2] * vmtx[2][0];
                                pvmtx[0][1] = prj[1] * vmtx[0][1] + prj[2] * vmtx[2][1];
                                pvmtx[0][2] = prj[1] * vmtx[0][2] + prj[2] * vmtx[2][2];
                                pvmtx[0][3] = prj[1] * vmtx[0][3] + prj[2] * vmtx[2][3];
                                pvmtx[1][0] = prj[3] * vmtx[1][0] + prj[4] * vmtx[2][0];
                                pvmtx[1][1] = prj[3] * vmtx[1][1] + prj[4] * vmtx[2][1];
                                pvmtx[1][2] = prj[3] * vmtx[1][2] + prj[4] * vmtx[2][2];
                                pvmtx[1][3] = prj[3] * vmtx[1][3] + prj[4] * vmtx[2][3];
                            } else {
                                pvmtx[0][0] = prj[1] * vmtx[0][0] + prj[2];
                                pvmtx[0][1] = prj[1] * vmtx[0][1] + prj[2];
                                pvmtx[0][2] = prj[1] * vmtx[0][2] + prj[2];
                                pvmtx[0][3] = prj[1] * vmtx[0][3] + prj[2];
                                pvmtx[1][0] = prj[3] * vmtx[1][0] + prj[4];
                                pvmtx[1][1] = prj[3] * vmtx[1][1] + prj[4];
                                pvmtx[1][2] = prj[3] * vmtx[1][2] + prj[4];
                                pvmtx[1][3] = prj[3] * vmtx[1][3] + prj[4];
                            }
                            psUpdateBillboardAxes(*(const Mtx*) rvmtx);
                        }
                        GXLoadPosMtxImm(vmtx, GX_PNMTX0);
                        {
                            psdisp_Mtx ident = { { { 1.0f, 0.0f, 0.0f, 0.0f },
                                                   { 0.0f, 1.0f, 0.0f, 0.0f },
                                                   { 0.0f, 0.0f, 1.0f, 0.0f } } };
                            billboard_mtx = ident;
                        }
                        GXLoadPosMtxImm(billboard_mtx.mtx, GX_PNMTX1);
                        prevCurrentMtx = GX_PNMTX1;
                        psSetCurrentMtx(GX_PNMTX0);
                        GXEnableTexOffsets(GX_TEXCOORD0, GX_TRUE, GX_TRUE);
                        HSD_MtxGetRotationMtx(rvmtx, bbmtx, 'z', 'x');
                        GXSetCullMode(GX_CULL_BACK);
                        GXSetArray(GX_VA_TEX0, billboard_tex0_u8, 2);
                        psSetupVtxFormat(GX_VTXFMT0, 0, 1, GX_RGB565);
                        psSetupVtxFormat(GX_VTXFMT1, 0, 0, GX_RGB565);
                        psSetupVtxFormat(GX_VTXFMT2, 1, 1, GX_RGB565);
                        psSetupVtxFormat(GX_VTXFMT3, 1, 0, GX_RGB565);
                        psSetupVtxFormat(GX_VTXFMT4, 0, 1, GX_RGBA6);
                        psSetupVtxFormat(GX_VTXFMT5, 1, 1, GX_RGBA6);
                        needs_setup = 0;
                    }

                    blend_mode = (pp->kind >> 0x16U) & 3;
                    setBlendMode(blend_mode);

                    if (pp->aCmpCount != 0) {
                        s32 scale = (65536 * pp->aCmpRemain) / pp->aCmpCount;
                        alpha0 = ((pp->aCmpParam1Target << 16) +
                                  scale * (pp->aCmpParam1 - pp->aCmpParam1Target)) >> 16;
                        alpha1 = ((pp->aCmpParam2Target << 16) +
                                  scale * (pp->aCmpParam2 - pp->aCmpParam2Target)) >> 16;
                    } else {
                        alpha0 = pp->aCmpParam1;
                        alpha1 = pp->aCmpParam2;
                    }
                    if ((alpha_compare_mode != pp->aCmpMode) || (prevACmpParam1 != alpha0) ||
                        (prevACmpParam2 != alpha1))
                    {
                        alpha_compare_mode = pp->aCmpMode;
                        prevACmpParam1 = alpha0;
                        prevACmpParam2 = alpha1;
                        GXSetAlphaCompare((alpha_compare_mode >> 3) & 7, prevACmpParam1,
                                          (alpha_compare_mode >> 6) & 3, alpha_compare_mode & 7,
                                          prevACmpParam2);
                    }

                    psSetupTev(pp);
                    setupChanCtrl(pp);
                    setupChanReg(pp);
                    setupTevReg(pp);
                    if ((pp->kind & 0x10000008) != prevTexEdge) {
                        prevTexEdge = pp->kind & 0x10000008;
                        if (prevTexEdge & 8) {
                            GXSetZMode((pp->kind & 0x10000000) ? GX_FALSE : GX_TRUE, GX_LEQUAL, GX_TRUE);
                        } else {
                            GXSetZMode((pp->kind & 0x10000000) ? GX_FALSE : GX_TRUE, GX_LEQUAL, GX_FALSE);
                        }
                    }
                    if (((pp->kind ^ prev_kind) & 0x01000000) != 0) {
                        if (pp->kind & 0x01000000) {
                            HSD_FogSet(particleFog);
                        } else {
                            HSD_FogSet(NULL);
                        }
                    }

                    if (psFormGroupArray[pp->bank] != NULL &&
                        (form_group = psFormGroupArray[pp->bank][pp->texGroup]) != NULL &&
                        form_group->formTable != NULL)
                    {
                        form = form_group->formTable[pp->poseNum];
                    } else {
                        form = NULL;
                    }

                    if (pp->kind & 0x400) {
                        if (pp->kind & 0x20) {
                            scale_s = 2.0f;
                            wrap_s = GX_MIRROR;
                        } else {
                            scale_s = 1.0f;
                            wrap_s = GX_CLAMP;
                        }
                        if (pp->kind & 0x40) {
                            scale_t = 2.0f;
                            wrap_t = GX_MIRROR;
                        } else {
                            scale_t = 1.0f;
                            wrap_t = GX_CLAMP;
                        }
                        if ((pp->kind & 0x60) != prevMirror) {
                            Mtx temp_mtx;

                            prevMirror = pp->kind & 0x60;
                            prevTex = NULL;
                            PSMTXScale(temp_mtx, scale_s, scale_t, 1.0f);
                            if (pp->kind & 0x40) {
                                temp_mtx[1][3] = 1.0f;
                            }
                            GXLoadTexMtxImm(temp_mtx, GX_TEXMTX0, GX_MTX2x4);
                            GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0,
                                              GX_FALSE, GX_PTIDENTITY);
                        }
                        tex_group = psTexGroupArray[pp->bank][pp->texGroup];
                        if (tex_group != NULL) {
                            fmt = tex_group->fmt;
                            tex_table = tex_group->texTable;
                            width = tex_group->width;
                            height = tex_group->height;
                        } else {
                            fmt = 0;
                            height = 0;
                            width = 0;
                            tex_table = NULL;
                        }
                        if (tex_table != NULL) {
                            image = tex_table[pp->poseNum];
                        } else {
                            image = NULL;
                        }
                        if ((fmt == GX_TF_C4) || (fmt == GX_TF_C8)) {
                            if (tex_table != NULL) {
                                void** palettes = (void**) &tex_table[tex_group->num];
                                if (palettes != NULL) {
                                    void* lut;
                                    if (pp->palNum != 0xFF) {
                                        lut = palettes[pp->palNum];
                                    } else if (!(pp->kind & 0x10)) {
                                        lut = palettes[pp->poseNum];
                                    } else {
                                        lut = palettes[0];
                                    }
                                    if (lut != prevLut) {
                                        tlutdesc.fmt = tex_group->tlutfmt;
                                        tlutdesc.tlut_name = GX_TLUT0;
                                        tlutdesc.n_entries = (fmt == GX_TF_C4) ? 16 : 256;
                                        GXInitTlutObj(&gx_tlut_obj, lut, tlutdesc.fmt,
                                                      tlutdesc.n_entries);
                                        GXLoadTlut(&gx_tlut_obj, tlutdesc.tlut_name);
                                    }
                                    prevTex = NULL;
                                }
                            }
                        }
                        if ((prevTex != image) && (image != NULL)) {
                            prevTex = image;
                            switch (fmt) {
                            case GX_TF_C4:
                            case GX_TF_C8:
                                GXInitTexObjCI(&texObj, image, width, height, fmt, wrap_s, wrap_t,
                                               GX_FALSE, GX_TLUT0);
                                break;
                            case GX_TF_I4:
                            case GX_TF_I8:
                            case GX_TF_IA4:
                            case GX_TF_IA8:
                            case GX_TF_RGB565:
                            case GX_TF_RGB5A3:
                            case GX_TF_RGBA8:
                            case GX_TF_CMPR:
                                GXInitTexObj(&texObj, image, width, height, fmt, wrap_s, wrap_t,
                                             GX_FALSE);
                                break;
                            default:
                                __assert("psdisp.c", 0x76E, "0");
                                break;
                            }
                            prev_tex_interp_near = pp->kind & 0x200;
                            psLOD(&texObj, prev_tex_interp_near == 0, ((pp->kind >> 9) & 1) ^ 1);
                            GXLoadTexObj(&texObj, GX_TEXMAP0);
                        }
                        if ((u32) prev_tex_interp_near != (pp->kind & 0x200)) {
                            prev_tex_interp_near = pp->kind & 0x200;
                            GXInitTexObjLOD(&texObj, (prev_tex_interp_near != 0) ? GX_NEAR : GX_LINEAR,
                                            (s32) (pp->kind & 0x200) != 0 ? GX_NEAR : GX_LINEAR,
                                            0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
                            GXLoadTexObj(&texObj, GX_TEXMAP0);
                        }
                    }

                    if (pp->kind & 0x40000000) {
                        if (pp->appsrt != NULL) {
                            psDispSubAPPSRTPoint(pp);
                        } else if (pp->kind & 0x100000) {
                            pp = psDispSubPointTrail(pp);
                        } else {
                            u8 w;

                            psSetCurrentMtx(GX_PNMTX0);
                            w = (pp->size > 42.5) ? 255.0f : 6.0f * pp->size;
                            if (prevPointSize != (s32) w) {
                                prevPointSize = w;
                                GXSetPointSize(w, GX_TO_ONE);
                            }
                            if (pp->kind & 0x400) {
                                GXClearVtxDesc();
                                GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
                                GXSetVtxDesc(GX_VA_TEX0, GX_INDEX8);
                                GXBegin(GX_POINTS, GX_VTXFMT0, 1);
                            } else {
                                GXClearVtxDesc();
                                GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
                                GXBegin(GX_POINTS, GX_VTXFMT1, 1);
                            }
                            psPosition3f32(pp->pos.x, pp->pos.y, pp->pos.z);
                            if (pp->kind & 0x400) {
                                psTexCoord1x8(1);
                            }
                        }
                    } else if (pp->appsrt != NULL) {
                        psDispSubAppSRT(pp, form);
                    } else {
                        psDispSub(pp, form);
                    }
                }

                prev_kind = pp->kind;
                pp = pp->next;
            }
        }
    }
    if (needs_setup == 0) {
        HSD_StateInvalidate(-1);
    }
}

static inline f32 psAtan2f(f32 y, f32 x)
{
    return atan2(y, x);
}

static inline int psDispSubAbsLtF32(f32 value, f32 limit)
{
    return fabs(value) < limit;
}

void psDispSub(HSD_Particle* pp, u8* texform)
{
    f32 x;
    f32 y;
    f32 z;
    f32 right_x;
    f32 up_x;
    f32 right_y;
    f32 up_y;
    f32 right_z;
    f32 up_z;
    f32 angle;

    x = pp->pos.x;
    y = pp->pos.y;
    z = pp->pos.z;
    if (texform != NULL) {
        right_x = rvmtx[0][0] * pp->size;
        up_x = -rvmtx[0][1] * pp->size;
        right_y = rvmtx[1][0] * pp->size;
        up_y = -rvmtx[1][1] * pp->size;
        right_z = rvmtx[2][0] * pp->size;
        up_z = -rvmtx[2][1] * pp->size;
    } else {
        right_x = rightPlusUpX * pp->size;
        up_x = rightMinusUpX * pp->size;
        right_y = rightPlusUpY * pp->size;
        up_y = rightMinusUpY * pp->size;
        right_z = rightPlusUpZ * pp->size;
        up_z = rightMinusUpZ * pp->size;
    }
    if ((pp->kind & 0x100000) || (pp->kind & 0x200000)) {
        f32 x;
        f32 y;

        if (0.0f == prj[0]) {
            f32 prev_x;
            f32 prev_y;
            f32 prev_z;
            f32 w0;
            f32 w1;
            f32 w1inv;
            f32 w0inv;

            if (pp->kind & 4) {
                calcTornadoLastPos(pp, &prev_x, &prev_y, &prev_z);
            } else {
                prev_x = pp->pos.x - pp->vel.x;
                prev_y = pp->pos.y - pp->vel.y;
                prev_z = pp->pos.z - pp->vel.z;
            }
            w0 = vmtx[2][3] + (vmtx[2][2] * pp->pos.z + (vmtx[2][0] * pp->pos.x + vmtx[2][1] * pp->pos.y));
            if (0.0f == w0) {
                goto norot;
            }
            w0inv = -1.0f / w0;
            w1 = vmtx[2][3] + (vmtx[2][2] * prev_z + (vmtx[2][0] * prev_x + vmtx[2][1] * prev_y));
            if (0.0f == w1) {
                goto norot;
            }
            w1inv = -1.0f / w1;
            x = w0inv * (pvmtx[0][3] + (pvmtx[0][2] * pp->pos.z + (pvmtx[0][0] * pp->pos.x + pvmtx[0][1] * pp->pos.y))) -
                w1inv * (pvmtx[0][3] + (pvmtx[0][2] * prev_z + (pvmtx[0][0] * prev_x + pvmtx[0][1] * prev_y)));
            y = w0inv * (pvmtx[1][3] + (pvmtx[1][2] * pp->pos.z + (pvmtx[1][0] * pp->pos.x + pvmtx[1][1] * pp->pos.y))) -
                w1inv * (pvmtx[1][3] + (pvmtx[1][2] * prev_z + (pvmtx[1][0] * prev_x + pvmtx[1][1] * prev_y)));
        } else if (pp->kind & 4) {
            f32 prev_x;
            f32 prev_y;
            f32 prev_z;
            f32 dx;
            f32 dy;
            f32 dz;

            calcTornadoLastPos(pp, &prev_x, &prev_y, &prev_z);
            dx = pp->pos.x - prev_x;
            dy = pp->pos.y - prev_y;
            dz = pp->pos.z - prev_z;
            x = pvmtx[0][2] * dz + (pvmtx[0][0] * dx + pvmtx[0][1] * dy);
            y = pvmtx[1][2] * dz + (pvmtx[1][0] * dx + pvmtx[1][1] * dy);
        } else {
            x = pvmtx[0][2] * pp->vel.z + (pvmtx[0][0] * pp->vel.x + pvmtx[0][1] * pp->vel.y);
            y = pvmtx[1][2] * pp->vel.z + (pvmtx[1][0] * pp->vel.x + pvmtx[1][1] * pp->vel.y);
        }
        if (psDispSubAbsLtF32(y, FLT_MIN)) {
            angle = (x >= 0.0f) ? 1.5707964f : -1.5707964f;
        } else {
            angle = psAtan2f(x, y);
        }
        if (pp->kind & 0x200000) {
            angle += pp->rotate;
        }
    } else {
    norot:
        angle = pp->rotate;
    }
    if (__fabs(angle) > 0.01) {
        Mtx mtx;
        Vec3 axis;
        f32 rx = right_x;
        f32 ry = right_y;
        f32 rz = right_z;
        f32 ux = up_x;
        f32 uz = up_z;
        f32 uy = up_y;

        axis.x = ry * uz - rz * uy;
        axis.y = rz * ux - rx * uz;
        axis.z = rx * uy - ry * ux;
        PSMTXRotAxisRad(mtx, &axis, angle);
        right_x = mtx[0][2] * rz + (mtx[0][0] * rx + mtx[0][1] * ry);
        right_y = mtx[1][2] * rz + (mtx[1][0] * rx + mtx[1][1] * ry);
        right_z = mtx[2][2] * rz + (mtx[2][0] * rx + mtx[2][1] * ry);
        up_x = mtx[0][2] * uz + (mtx[0][0] * ux + mtx[0][1] * uy);
        up_y = mtx[1][2] * uz + (mtx[1][0] * ux + mtx[1][1] * uy);
        up_z = mtx[2][2] * uz + (mtx[2][0] * ux + mtx[2][1] * uy);
    }
    psDispSubMakePolygon(pp, texform, x, y, z, pp->vel.x, pp->vel.y, pp->vel.z, right_x, right_y, right_z, up_x, up_y, up_z);
}

static inline void GXTexCoord1x8(u8 s)
{
    GXWGFifo.u8 = s;
}

static inline void getClrTrail(HSD_Particle* pp, GXColor* color)
{
    GXColor env_color;

    switch (pp->kind & 0x80000080) {
    case 0:
    case 0x80000000:
        getColorPrimEnv(pp, color, &env_color);
        break;
    case 0x80:
    case 0x80000080:
        color->r = color->g = color->b = color->a = 0xFF;
        break;
    }
}

static inline void getColorPrim(HSD_Particle* pp, GXColor* primCol)
{
    if (pp->primColCount) {
        int scale = 65536 * pp->primColRemain / pp->primColCount;
        primCol->r = ((pp->primColTarget.r << 16) +
                      (pp->primCol.r - pp->primColTarget.r) * scale) >> 16;
        primCol->g = ((pp->primColTarget.g << 16) +
                      (pp->primCol.g - pp->primColTarget.g) * scale) >> 16;
        primCol->b = ((pp->primColTarget.b << 16) +
                      (pp->primCol.b - pp->primColTarget.b) * scale) >> 16;
        primCol->a = ((pp->primColTarget.a << 16) +
                      (pp->primCol.a - pp->primColTarget.a) * scale) >> 16;
    } else {
        *primCol = pp->primCol;
    }
}

/* The sine / cosine clone is in the quatlib spelling (one-expression polynomials, `x += pi/2`, float truth tests). */

void psDispSubMakePolygon(HSD_Particle* pp, u8* p, f32 curX, f32 curY, f32 curZ,
                 f32 prevX, f32 prevY, f32 prevZ, f32 rightX, f32 rightY,
                 f32 rightZ, f32 upX, f32 upY, f32 upZ)
{
    u8 cb;
    u8 cg;
    u16 cr;
    int ta;
    GXColor col;
    f32 dx;
    f32 dy;
    f32 dz;
    u32 stripCount;
    s32 vtxCount;
    f32 dist;
    f32 half;
    f32 hueScale;

    if (prevCurrentMtx != 0) {
        prevCurrentMtx = 0;
        GXSetCurrentMtx(0);
    }

    if (pp->kind & 0x100000) {
        if (pp->kind & 4) {
            if (pp->appsrt != NULL) {
                psCalcTornadoLastPosAppSRT(pp, &dx, &dy, &dz);
            } else {
                calcTornadoLastPos(pp, &dx, &dy, &dz);
            }
        } else {
            dx = curX - prevX;
            dy = curY - prevY;
            dz = curZ - prevZ;
        }

        switch (pp->kind & 0x80000080) {
        case 0:
        case 0x80000000:
            if (pp->primColCount) {
                col.r = ((pp->primColTarget.r << 16) +
                      (65536 * pp->primColRemain / pp->primColCount) * (pp->primCol.r - pp->primColTarget.r)) >> 16;
                col.g = ((pp->primColTarget.g << 16) +
                      (65536 * pp->primColRemain / pp->primColCount) * (pp->primCol.g - pp->primColTarget.g)) >> 16;
                col.b = ((pp->primColTarget.b << 16) +
                      (65536 * pp->primColRemain / pp->primColCount) * (pp->primCol.b - pp->primColTarget.b)) >> 16;
                ta = pp->primColTarget.a;
                col.a = ((ta << 16) + (65536 * pp->primColRemain / pp->primColCount) * (pp->primCol.a - ta)) >> 16;
            } else {
                col = pp->primCol;
            }
            break;
        case 0x80:
        case 0x80000080:
            col.r = col.g = col.b = col.a = 0xFF;
            break;
        }

        if (p == NULL) {
            u8 b;
            u8 g;
            u16 r;
            u8 a;
            if (pp->kind & 0x400) {
                GXClearVtxDesc();
                GXSetVtxDesc(9, 1);
                GXSetVtxDesc(11, 1);
                GXSetVtxDesc(13, 2);
                GXBegin(0x80, 2, 4);
            } else {
                GXClearVtxDesc();
                GXSetVtxDesc(9, 1);
                GXSetVtxDesc(11, 1);
                GXBegin(0x80, 3, 4);
            }
            a = col.a;
            b = col.b;
            g = col.g;
            r = col.r;
            GXWGFifo.f32 = dx - rightX;
            GXWGFifo.f32 = dy - rightY;
            GXWGFifo.f32 = dz - rightZ;
            vtxColor4u8(r, g, b, (u8)((f32)a * pp->trail));
            if (pp->kind & 0x400) {
                GXTexCoord1x8((pp->kind >> 16) & 0xC);
            }
            GXWGFifo.f32 = curX - upX;
            GXWGFifo.f32 = curY - upY;
            GXWGFifo.f32 = curZ - upZ;
            vtxColor4u8(r, g, b, a);
            if (pp->kind & 0x400) {
                GXTexCoord1x8(((pp->kind >> 16) & 0xC) + 1);
            }
            GXWGFifo.f32 = curX + rightX;
            GXWGFifo.f32 = curY + rightY;
            GXWGFifo.f32 = curZ + rightZ;
            vtxColor4u8(r, g, b, a);
            if (pp->kind & 0x400) {
                GXTexCoord1x8(((pp->kind >> 16) & 0xC) + 2);
            }
            GXWGFifo.f32 = dx + upX;
            GXWGFifo.f32 = dy + upY;
            GXWGFifo.f32 = dz + upZ;
            vtxColor4u8(r, g, b, (u8)((f32)a * pp->trail));
            if (pp->kind & 0x400) {
                GXTexCoord1x8(((pp->kind >> 16) & 0xC) + 3);
            }
        } else {
            hueScale = 255.0f * (1.0f - pp->trail);
            dist = sqrtf((upX * upX) + (upY * upY) + (upZ * upZ));
            if (!(fabs(dist) < FLT_MIN)) {
                f32 ex = curX - dx;
                f32 ey = curY - dy;
                f32 ez = curZ - dz;
                f32 xx = ex * ex;
                f32 yy = ey * ey;
                f32 zz = ez * ez;
                f32 len = sqrtf(zz + (xx + yy));
                half = len / dist;
                if (half < 1.0f) {
                    half = 1.0f;
                }

                stripCount = *(u32*) p;
                p += 4;
                upX *= half;
                upY *= half;
                upZ *= half;
                cr = col.r;
                cg = col.g;
                cb = col.b;
                while (stripCount != 0) {
                    u8 kind = ((TrailStripHdr*) p)->kind;
                    u8 cnt = ((TrailStripHdr*) p)->count;
                    p += 4;
                    if (pp->kind & 0x400) {
                        GXClearVtxDesc();
                        GXSetVtxDesc(9, 1);
                        GXSetVtxDesc(11, 1);
                        GXSetVtxDesc(13, 1);
                        GXBegin(kind, 5, cnt);
                    } else {
                        GXClearVtxDesc();
                        GXSetVtxDesc(9, 1);
                        GXSetVtxDesc(11, 1);
                        GXBegin(kind, 3, cnt);
                    }

                    for (vtxCount = 0; vtxCount < cnt; vtxCount++) {
                        {
                            f32 uu;
                            f32 vv;
                            f32 su;
                            f32 sv;
                            u32 fl;
                            s32 clr;

                            uu = ((TrailStripVtx*) p)->u;
                            su = 2.0f * (uu - 0.5f);
                            fl = pp->kind;
                            if (fl & 0x40000) {
                                uu = 1.0f - uu;
                            }
                            vv = ((TrailStripVtx*) p)->v;
                            p += sizeof(TrailStripVtx);
                            clr = (s32) -((vv * hueScale) - 255.0f);
                            if (clr < 0) {
                                clr = 0;
                            }
                            if (clr > 0xFF) {
                                clr = 0xFF;
                            }
                            sv = 2.0f * (vv - 0.5f);
                            if (fl & 0x80000) {
                                vv = 1.0f - vv;
                            }

                            GXWGFifo.f32 = (upX * sv) + ((rightX * su) + curX);
                            GXWGFifo.f32 = (upY * sv) + ((rightY * su) + curY);
                            GXWGFifo.f32 = (upZ * sv) + ((rightZ * su) + curZ);
                            vtxColor4u8(cr, cg, cb, clr);
                            if (pp->kind & 0x400) {
                                GXWGFifo.f32 = uu;
                                GXWGFifo.f32 = vv;
                            }
                        }
                    }
                    stripCount--;
                }
            }
        }
    } else if (p == NULL) {
        if (pp->kind & 0x400) {
            GXClearVtxDesc();
            GXSetVtxDesc(9, 1);
            GXSetVtxDesc(13, 2);
            GXBegin(0x80, 0, 4);
        } else {
            GXClearVtxDesc();
            GXSetVtxDesc(9, 1);
            GXBegin(0x80, 1, 4);
        }
        GXPosition3f32(curX - rightX, curY - rightY, curZ - rightZ);
        if (pp->kind & 0x400) {
            GXTexCoord1x8((pp->kind >> 16) & 0xC);
        }
        GXPosition3f32(curX - upX, curY - upY, curZ - upZ);
        if (pp->kind & 0x400) {
            GXTexCoord1x8(((pp->kind >> 16) & 0xC) + 1);
        }
        GXPosition3f32(curX + rightX, curY + rightY, curZ + rightZ);
        if (pp->kind & 0x400) {
            GXTexCoord1x8(((pp->kind >> 16) & 0xC) + 2);
        }
        GXPosition3f32(curX + upX, curY + upY, curZ + upZ);
        if (pp->kind & 0x400) {
            GXTexCoord1x8(((pp->kind >> 16) & 0xC) + 3);
        }
    } else {
        u32 n2 = *(u32*) p;
        p += 4;
        while (n2 != 0) {
            u8 kind = ((TrailStripHdr*) p)->kind;
            u8 cnt = ((TrailStripHdr*) p)->count;
            p += 4;
            if (pp->kind & 0x400) {
                GXClearVtxDesc();
                GXSetVtxDesc(9, 1);
                GXSetVtxDesc(13, 1);
                GXBegin(kind, 4, cnt);
            } else {
                GXClearVtxDesc();
                GXSetVtxDesc(9, 1);
                GXBegin(kind, 1, cnt);
            }

            for (vtxCount = 0; vtxCount < cnt; vtxCount++) {
                {
                    f32 uu;
                    f32 vv;
                    f32 su;
                    f32 sv;
                    u32 fl;

                    uu = ((TrailStripVtx*) p)->u;
                    su = 2.0f * (uu - 0.5f);
                    fl = pp->kind;
                    if (fl & 0x40000) {
                        uu = 1.0f - uu;
                    }
                    vv = ((TrailStripVtx*) p)->v;
                    p += sizeof(TrailStripVtx);
                    sv = 2.0f * (vv - 0.5f);
                    if (fl & 0x80000) {
                        vv = 1.0f - vv;
                    }

                    GXWGFifo.f32 = (upX * sv) + ((rightX * su) + curX);
                    GXWGFifo.f32 = (upY * sv) + ((rightY * su) + curY);
                    GXWGFifo.f32 = (upZ * sv) + ((rightZ * su) + curZ);
                    if (pp->kind & 0x400) {
                        GXWGFifo.f32 = uu;
                        GXWGFifo.f32 = vv;
                    }
                }
            }
            n2--;
        }
    }
}

void psDispSubAppSRT(HSD_Particle* pp, u8* texform)
{
    f32 right_x;
    f32 up_x;
    f32 right_y;
    f32 up_y;
    f32 right_z;
    f32 up_z;
    f32 cx;
    f32 cy;
    f32 cz;
    f32 px;
    f32 py;
    f32 pz;
    f32 angle;
    HSD_psAppSRT* srt;
    Mtx worldMtx;
    Vec3 v;
    Vec3 a;
    Vec3 b;

    srt = pp->appsrt;
    if (srt->frameNum != psFrameNum) {
        if (srt->status != 2) {
            Vec3 t = srt->translate;
            t.x += srt->translate_ofs.x;
            t.y += srt->translate_ofs.y;
            t.z += srt->translate_ofs.z;
            HSD_MtxSRT(srt->mmtx, &srt->scale, &srt->rot, &t, NULL);
        }
        srt = pp->appsrt;
        if (srt->status == 1) {
            srt->status = 2;
        }
    }
    pp->appsrt->frameNum = psFrameNum;

    PSMTXCopy(pp->appsrt->mmtx, worldMtx);
    srt = pp->appsrt;
    worldMtx[0][3] -= srt->translate.x;
    worldMtx[1][3] -= srt->translate.y;
    worldMtx[2][3] -= srt->translate.z;

    v.x = pp->vel.x;
    v.y = pp->vel.y;
    v.z = pp->vel.z;
    PSMTXMultVec(worldMtx, &v, &v);
    if (pp->appsrt->var_billboard != 0 && !(pp->kind & 4)) {
        PSMTXMultVec(bbmtx, &v, &v);
    }
    px = v.x;
    py = v.y;
    pz = v.z;

    v.x = pp->pos.x;
    v.y = pp->pos.y;
    v.z = pp->pos.z;
    if (pp->appsrt->var_billboard != 0) {
        PSMTXMultVec(worldMtx, &v, &v);
        PSMTXMultVec(bbmtx, &v, &v);
        srt = pp->appsrt;
        v.x += srt->translate.x;
        v.y += srt->translate.y;
        v.z += srt->translate.z;
    } else {
        PSMTXMultVec(pp->appsrt->mmtx, &v, &v);
    }
    cx = v.x;
    cy = v.y;
    cz = v.z;

    if (texform != NULL) {
        Mtx m;

        srt = pp->appsrt;
        PSMTXScale(m, srt->scale.x, srt->scale.y, 1.0f);
        PSMTXConcat(rvmtx, m, m);
        right_x = m[0][0] * pp->size;
        up_x = -m[0][1] * pp->size;
        right_y = m[1][0] * pp->size;
        up_y = -m[1][1] * pp->size;
        right_z = m[2][0] * pp->size;
        up_z = -m[2][1] * pp->size;
    } else {

        srt = pp->appsrt;
        a.x = srt->scale.x + vmtx[0][3];
        a.y = srt->scale.y + vmtx[1][3];
        a.z = vmtx[2][3];
        b.x = srt->scale.x + vmtx[0][3];
        b.y = -srt->scale.y + vmtx[1][3];
        b.z = vmtx[2][3];
        PSMTXMultVec(rvmtx, &a, &a);
        right_x = a.x * pp->size;
        right_y = a.y * pp->size;
        right_z = a.z * pp->size;
        PSMTXMultVec(rvmtx, &b, &b);
        up_x = b.x * pp->size;
        up_y = b.y * pp->size;
        up_z = b.z * pp->size;
    }

    if ((pp->kind & 0x100000) || (pp->kind & 0x200000)) {
        f32 x;
        f32 y;

        if (0.0f == prj[0]) {
            f32 prev_x;
            f32 prev_y;
            f32 prev_z;
            f32 w0;
            f32 w1;
            f32 w1inv;
            f32 w0inv;

            if (pp->kind & 4) {
                calcTornadoLastPos(pp, &prev_x, &prev_y, &prev_z);
                v.x = prev_x;
                v.y = prev_y;
                v.z = prev_z;
                if (pp->appsrt->var_billboard != 0) {
                    PSMTXMultVec(worldMtx, &v, &v);
                    PSMTXMultVec(bbmtx, &v, &v);
                    srt = pp->appsrt;
                    v.x += srt->translate.x;
                    v.y += srt->translate.y;
                    v.z += srt->translate.z;
                } else {
                    PSMTXMultVec(pp->appsrt->mmtx, &v, &v);
                }
                prev_x = v.x;
                prev_y = v.y;
                prev_z = v.z;
            } else {
                prev_x = cx - px;
                prev_y = cy - py;
                prev_z = cz - pz;
            }
            w0 = vmtx[2][3] + (vmtx[2][2] * cz + (vmtx[2][0] * cx + vmtx[2][1] * cy));
            if (0.0f == w0) {
                goto norot;
            }
            w0inv = -1.0f / w0;
            w1 = vmtx[2][3] + (vmtx[2][2] * prev_z + (vmtx[2][0] * prev_x + vmtx[2][1] * prev_y));
            if (0.0f == w1) {
                goto norot;
            }
            w1inv = -1.0f / w1;
            x = w0inv * (pvmtx[0][3] + (pvmtx[0][2] * cz + (pvmtx[0][0] * cx + pvmtx[0][1] * cy))) -
                w1inv * (pvmtx[0][3] + (pvmtx[0][2] * prev_z + (pvmtx[0][0] * prev_x + pvmtx[0][1] * prev_y)));
            y = w0inv * (pvmtx[1][3] + (pvmtx[1][2] * cz + (pvmtx[1][0] * cx + pvmtx[1][1] * cy))) -
                w1inv * (pvmtx[1][3] + (pvmtx[1][2] * prev_z + (pvmtx[1][0] * prev_x + pvmtx[1][1] * prev_y)));
        } else if (pp->kind & 4) {
            f32 prev_x;
            f32 prev_y;
            f32 prev_z;

            calcTornadoLastPos(pp, &prev_x, &prev_y, &prev_z);
            v.x = prev_x;
            v.y = prev_y;
            v.z = prev_z;
            if (pp->appsrt->var_billboard != 0) {
                PSMTXMultVec(worldMtx, &v, &v);
                PSMTXMultVec(bbmtx, &v, &v);
                srt = pp->appsrt;
                v.x += srt->translate.x;
                v.y += srt->translate.y;
                v.z += srt->translate.z;
            } else {
                PSMTXMultVec(pp->appsrt->mmtx, &v, &v);
            }
            prev_x = cx - v.x;
            prev_y = cy - v.y;
            prev_z = cz - v.z;
            x = pvmtx[0][2] * prev_z + (pvmtx[0][0] * prev_x + pvmtx[0][1] * prev_y);
            y = pvmtx[1][2] * prev_z + (pvmtx[1][0] * prev_x + pvmtx[1][1] * prev_y);
        } else {
            x = pvmtx[0][2] * pz + (pvmtx[0][0] * px + pvmtx[0][1] * py);
            y = pvmtx[1][2] * pz + (pvmtx[1][0] * px + pvmtx[1][1] * py);
        }
        if (fabs(y) < FLT_MIN) {
            angle = (x >= 0.0f) ? 1.5707964f : -1.5707964f;
        } else {
            angle = psAtan2f(x, y);
        }
        if (pp->kind & 0x200000) {
            angle += pp->rotate;
        }
    } else {
    norot:
        angle = pp->rotate;
    }
    if (__fabs(angle) > 0.01) {
        Mtx mtx;
        Vec3 axis;
        f32 rx = right_x;
        f32 ry = right_y;
        f32 rz = right_z;
        f32 ux = up_x;
        f32 uz = up_z;
        f32 uy = up_y;

        axis.x = ry * uz - rz * uy;
        axis.y = rz * ux - rx * uz;
        axis.z = rx * uy - ry * ux;
        PSMTXRotAxisRad(mtx, &axis, angle);
        right_x = mtx[0][2] * rz + (mtx[0][0] * rx + mtx[0][1] * ry);
        right_y = mtx[1][2] * rz + (mtx[1][0] * rx + mtx[1][1] * ry);
        right_z = mtx[2][2] * rz + (mtx[2][0] * rx + mtx[2][1] * ry);
        up_x = mtx[0][2] * uz + (mtx[0][0] * ux + mtx[0][1] * uy);
        up_y = mtx[1][2] * uz + (mtx[1][0] * ux + mtx[1][1] * uy);
        up_z = mtx[2][2] * uz + (mtx[2][0] * ux + mtx[2][1] * uy);
    }
    psDispSubMakePolygon(pp, texform, cx, cy, cz, px, py, pz, right_x, right_y, right_z, up_x, up_y, up_z);
}

HSD_Particle* psDispSubPointTrail(HSD_Particle* pp)
{
    f32 dx;
    f32 dy;
    f32 dz;
    GXColor col;
    f32 width;
    u8 lineWidth;

    if (prevCurrentMtx != 0) {
        prevCurrentMtx = 0;
        GXSetCurrentMtx(0);
    }

    width = pp->size;
    if (width > 42.5) {
        width = 255.0f;
    } else {
        width = 6.0f * width;
    }
    lineWidth = (u8)width;
    if (prevLineWidth != (s32)lineWidth) {
        prevLineWidth = lineWidth;
        GXSetLineWidth(lineWidth, 5);
    }

    if (pp->kind & 4) {
        calcTornadoLastPos(pp, &dx, &dy, &dz);
    } else {
        dx = pp->pos.x - pp->vel.x;
        dy = pp->pos.y - pp->vel.y;
        dz = pp->pos.z - pp->vel.z;
    }

    switch (pp->kind & 0x80000080) {
    case 0:
    case 0x80000000:
        getColorPrim(pp, &col);
        break;
    case 0x80:
    case 0x80000080:
        col.r = col.g = col.b = col.a = 0xFF;
        break;
    }

    if (pp->kind & 0x400) {
        GXClearVtxDesc();
        GXSetVtxDesc(9, 1);
        GXSetVtxDesc(11, 1);
        GXSetVtxDesc(13, 2);
        GXBegin(0xA8, 2, 2);
    } else {
        GXClearVtxDesc();
        GXSetVtxDesc(9, 1);
        GXSetVtxDesc(11, 1);
        GXBegin(0xA8, 3, 2);
    }

    {
    u8 b;
    u8 g;
    u16 r;
    u8 a;
    GXWGFifo.f32 = dx;
    GXWGFifo.f32 = dy;
    GXWGFifo.f32 = dz;
    a = col.a;
    b = col.b;
    g = col.g;
    r = col.r;
    vtxColor4u8(r, g, b, (u8)((f32)a * pp->trail));
    if (pp->kind & 0x400) {
        GXTexCoord1x8(0);
    }
    GXPosition3f32(pp->pos.x, pp->pos.y, pp->pos.z);
    vtxColor4u8(r, g, b, a);
    if (pp->kind & 0x400) {
        GXTexCoord1x8(1);
    }
    }
    return pp;
}

void psDispSubAPPSRTPoint(HSD_Particle* pp)
{
    HSD_psAppSRT* srt;
    Mtx worldMtx;
    Vec3 v;
    f32 cx, cy, cz, px, py, pz;
    f32 dx;
    f32 dy;
    f32 dz;
    GXColor col;
    f32 width;
    u8 lineWidth;

    if (prevCurrentMtx != 0) {
        prevCurrentMtx = 0;
        GXSetCurrentMtx(0);
    }

    srt = pp->appsrt;
    if (srt->frameNum != psFrameNum) {
        if (srt->status != 2) {
            Vec3 t = srt->translate;
            t.x += srt->translate_ofs.x;
            t.y += srt->translate_ofs.y;
            t.z += srt->translate_ofs.z;
            HSD_MtxSRT(srt->mmtx, &srt->scale, &srt->rot, &t, NULL);
        }
        srt = pp->appsrt;
        if (srt->status == 1) {
            srt->status = 2;
        }
    }
    pp->appsrt->frameNum = psFrameNum;

    PSMTXCopy(pp->appsrt->mmtx, worldMtx);
    srt = pp->appsrt;
    worldMtx[0][3] -= srt->translate.x;
    worldMtx[1][3] -= srt->translate.y;
    worldMtx[2][3] -= srt->translate.z;

    v.x = pp->vel.x;
    v.y = pp->vel.y;
    v.z = pp->vel.z;
    PSMTXMultVec(worldMtx, &v, &v);
    if (pp->appsrt->var_billboard != 0) {
        PSMTXMultVec(bbmtx, &v, &v);
    }
    px = v.x;
    py = v.y;
    pz = v.z;

    v.x = pp->pos.x;
    v.y = pp->pos.y;
    v.z = pp->pos.z;
    if (pp->appsrt->var_billboard != 0) {
        PSMTXMultVec(worldMtx, &v, &v);
        PSMTXMultVec(bbmtx, &v, &v);
        srt = pp->appsrt;
        v.x += srt->translate.x;
        v.y += srt->translate.y;
        v.z += srt->translate.z;
    } else {
        PSMTXMultVec(pp->appsrt->mmtx, &v, &v);
    }
    cx = v.x;
    cy = v.y;
    cz = v.z;

    if (pp->kind & 4) {
        psCalcTornadoLastPosAppSRT(pp, &dx, &dy, &dz);
    } else {
        dx = cx - px;
        dy = cy - py;
        dz = cz - pz;
    }

    width = pp->size;
    if (width > 42.5) {
        width = 255.0f;
    } else {
        width = 6.0f * width;
    }
    lineWidth = (u8)width;

    if (pp->kind & 0x100000) {
        if (prevLineWidth != (s32)lineWidth) {
            prevLineWidth = lineWidth;
            GXSetLineWidth(lineWidth, 5);
        }

        getClrTrail(pp, &col);

        if (pp->kind & 0x400) {
            GXClearVtxDesc();
            GXSetVtxDesc(9, 1);
            GXSetVtxDesc(11, 1);
            GXSetVtxDesc(13, 2);
            GXBegin(0xA8, 2, 2);
        } else {
            GXClearVtxDesc();
            GXSetVtxDesc(9, 1);
            GXSetVtxDesc(11, 1);
            GXBegin(0xA8, 3, 2);
        }

        {
        u8 b;
        u8 g;
        u16 r;
        u8 a;
        GXWGFifo.f32 = dx;
        GXWGFifo.f32 = dy;
        GXWGFifo.f32 = dz;
        a = col.a;
        b = col.b;
        g = col.g;
        r = col.r;
        vtxColor4u8(r, g, b, (u8)((f32)a * pp->trail));
        if (pp->kind & 0x400) {
            GXTexCoord1x8(0);
        }
        GXPosition3f32(cx, cy, cz);
        vtxColor4u8(r, g, b, a);
        if (pp->kind & 0x400) {
            GXTexCoord1x8(1);
        }
        }
    } else {
        if (prevPointSize != (s32)lineWidth) {
            prevPointSize = lineWidth;
            GXSetPointSize(lineWidth, 5);
        }

        if (pp->kind & 0x400) {
            GXClearVtxDesc();
            GXSetVtxDesc(9, 1);
            GXSetVtxDesc(13, 2);
            GXBegin(0xB8, 0, 1);
        } else {
            GXClearVtxDesc();
            GXSetVtxDesc(9, 1);
            GXBegin(0xB8, 1, 1);
        }

        GXPosition3f32(cx, cy, cz);
        if (pp->kind & 0x400) {
            GXTexCoord1x8(1);
        }
    }
}

#define PrimEnv (1 << 7)
#define Trail (1 << 20)
#define DispLighting (1 << 31)

void setupTevReg(HSD_Particle* pp)
{
    GXColor prim_color;
    GXColor env_color;
    GXColor mat_color;
    GXColor amb_color;

    getColorPrimEnv(pp, &prim_color, &env_color);
    if ((pp->kind & PrimEnv) ||
        (!(pp->kind & DispLighting) && !(pp->kind & Trail)))
    {
        if (prevColorPrim.r != prim_color.r ||
            prevColorPrim.g != prim_color.g ||
            prevColorPrim.b != prim_color.b || prevColorPrim.a != prim_color.a)
        {
            prevColorPrim = prim_color;
            GXSetTevColor(1, prevColorPrim);
        }
        if (pp->kind & PrimEnv) {
            if (prevColorEnv.r != env_color.r ||
                prevColorEnv.g != env_color.g ||
                prevColorEnv.b != env_color.b || prevColorEnv.a != env_color.a)
            {
                prevColorEnv = env_color;
                GXSetTevColor(2, prevColorEnv);
            }
        } else if (prevColorEnv.r != 0 || prevColorEnv.g != 0 ||
                   prevColorEnv.b != 0 || prevColorEnv.a != 0)
        {
            prevColorEnv.r = prevColorEnv.g = prevColorEnv.b = prevColorEnv.a =
                0;
            GXSetTevColor(2, prevColorEnv);
        }
    }
    if (pp->kind & DispLighting) {
        getColorMatAmb(pp, &mat_color, &amb_color);
        if (pp->kind & PrimEnv) {
            if (prevColorMat.r != mat_color.r ||
                prevColorMat.g != mat_color.g ||
                prevColorMat.b != mat_color.b || prevColorMat.a != mat_color.a)
            {
                prevColorMat = mat_color;
                GXSetTevColor(3, prevColorMat);
            }
        } else {
            mat_color.a = (u8) ((mat_color.a * prim_color.a) >> 8);
            if (prevColorMat.r != mat_color.r ||
                prevColorMat.g != mat_color.g ||
                prevColorMat.b != mat_color.b || prevColorMat.a != mat_color.a)
            {
                prevColorMat = mat_color;
                GXSetTevColor(3, prevColorMat);
            }
        }
    }
}

void setupChanReg(HSD_Particle* pp)
{
    GXColor prim_color;
    GXColor amb_color;
    GXColor mat_color;
    HSD_LObj* lobj;

    if (pp->kind & DispLighting) {
        getColorMatAmb(pp, &mat_color, &amb_color);
        if (pp->kind & PrimEnv) {
            prim_color.r = prim_color.g = prim_color.b = 0xFF;
        } else {
            getColorPrimEnv(pp, &prim_color, &mat_color);
            amb_color.r = (u8) ((amb_color.r * prim_color.r) >> 8);
            amb_color.g = (u8) ((amb_color.g * prim_color.g) >> 8);
            amb_color.b = (u8) ((amb_color.b * prim_color.b) >> 8);
        }
        if (prim_color.r != prevChanMat.r ||
            prim_color.g != prevChanMat.g ||
            prim_color.b != prevChanMat.b)
        {
            prevChanMat = prim_color;
            GXSetChanMatColor(0, prevChanMat);
        }
        lobj = HSD_LObjGetActiveByID(0x100);
        if (lobj != NULL) {
            HSD_MulColor(&amb_color, &lobj->color, &amb_color);
        } else {
            amb_color.r = amb_color.g = amb_color.b = 0;
        }
        if (amb_color.r != prevChanAmb.r ||
            amb_color.g != prevChanAmb.g ||
            amb_color.b != prevChanAmb.b)
        {
            prevChanAmb = amb_color;
            GXSetChanAmbColor(0, prevChanAmb);
        }
    }
}
