#include "types.h"

#include "dolphin/os.h"

#include "dolphin/gx/__gx.h"

#include "dolphin/os/OSContext.h"

#include "dolphin/gx/GXStruct.h"
#include "dolphin/gx/GXEnum.h"

#include "dolphin/gx/GXFifo.h"

#include "dolphin/gx.h"

#include "dolphin/base/PPCArch.h"

#include "dolphin/gx/GXVert.h"

#include "sysdolphin/baselib/video.h"

#include "dolphin/gxcolor.h"

#include "dolphin/mtxtypes.h"

#include "dolphin/vi.h"

u32* __piReg = NULL;
u16* __cpReg = NULL;
u16* __peReg = NULL;
u16* __memReg = NULL;

static GXTexRegion* __GXDefaultTexRegionCallback(struct _GXTexObj* t_obj, u32 unused)
{
    s32 fmt = GXGetTexObjFmt(t_obj);

    if (fmt != 8 && fmt != 9 && fmt != 10) {
        return &gx->TexRegions[gx->nextTexRgn++ & 7];
    } else {
        return &gx->TexRegionsCI[gx->nextTexRgnCI++ & 3];
    }
}

static GXTlutRegion* __GXDefaultTlutRegionCallback(u32 idx)
{
    if (idx >= 0x14U) {
        return NULL;
    }
    return &gx->TlutRegions[idx];
}

#define GX_GET_MEM_REG(offset) (*(volatile u16*)((volatile u16*)(__memReg) + (offset)))

static inline u32 __GXReadMEMCounterU32(u32 regAddrL, u32 regAddrH)
{
    u32 ctrH0, ctrH1, ctrL;

    ctrH0 = GX_GET_MEM_REG(regAddrH);
    do {
        ctrH1 = ctrH0;
        ctrH0 = GX_GET_MEM_REG(regAddrH);
        ctrL = GX_GET_MEM_REG(regAddrL);
    } while (ctrH0 != ctrH1);
    return (ctrH0 << 0x10) | ctrL;
}

static BOOL __GXShutdown(BOOL final)
{
    u32 reg;
    static u32 peCount;
    static OSTime time;
    static u32 calledOnce;
    u32 peCountNew;
    OSTime timeNew;

    if (!final) {
        if (!calledOnce) {
            peCount = __GXReadMEMCounterU32(0x28, 0x27);
            time = OSGetTime();
            calledOnce = 1;
            return FALSE;
        }
        timeNew = OSGetTime();
        peCountNew = __GXReadMEMCounterU32(0x28, 0x27);
        if (timeNew - time < 10) {
            return FALSE;
        }
        if (peCountNew != peCount) {
            peCount = peCountNew;
            time = timeNew;
            return FALSE;
        }
    } else {
        GXSetBreakPtCallback(NULL);
        GXSetDrawSyncCallback(NULL);
        GXSetDrawDoneCallback(NULL);
        GX_WRITE_U32(0);
        GX_WRITE_U32(0);
        GX_WRITE_U32(0);
        GX_WRITE_U32(0);
        GX_WRITE_U32(0);
        GX_WRITE_U32(0);
        GX_WRITE_U32(0);
        GX_WRITE_U32(0);
        PPCSync();
        __cpReg[1] = 0;
        __cpReg[2] = 3;
        gx->abtWaitPECopy = TRUE;
        __GXAbort();
    }
    return TRUE;
}

#define GXWGFifo (*(volatile PPCWGPipe*)0xCC008000)

#define GX_WRITE_U8(ub) GXWGFifo.u8 = (u8)(ub)

#define GX_WRITE_U32(ui) GXWGFifo.u32 = (u32)(ui)

#define GX_WRITE_RAS_REG(value) \
    do { \
        GX_WRITE_U8(0x61); \
        GX_WRITE_U32(value); \
    } while (0)

#define GX_WRITE_XF_REG(addr, value) \
    do { \
        GX_WRITE_U8(0x10); \
        GX_WRITE_U32(0x1000 + (addr)); \
        GX_WRITE_U32(value); \
    } while (0)

static GXData gxData;
static GXFifoObj FifoObj;
struct __GXData_struct* const gx = &gxData;

const char* __GXVersion = "<< Dolphin SDK - GX\trelease build: Feb  7 2003 04:01:13 (0x2301) >>";

static GXVtxAttrFmtList GXDefaultVATList[] = {
    { GX_VA_POS, GX_POS_XYZ, GX_F32, 0 },
    { GX_VA_NRM, GX_NRM_XYZ, GX_F32, 0 },
    { GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0 },
    { GX_VA_CLR1, GX_CLR_RGBA, GX_RGBA8, 0 },
    { GX_VA_TEX0, GX_TEX_ST, GX_F32, 0 },
    { GX_VA_TEX1, GX_TEX_ST, GX_F32, 0 },
    { GX_VA_TEX2, GX_TEX_ST, GX_F32, 0 },
    { GX_VA_TEX3, GX_TEX_ST, GX_F32, 0 },
    { GX_VA_TEX4, GX_TEX_ST, GX_F32, 0 },
    { GX_VA_TEX5, GX_TEX_ST, GX_F32, 0 },
    { GX_VA_TEX6, GX_TEX_ST, GX_F32, 0 },
    { GX_VA_TEX7, GX_TEX_ST, GX_F32, 0 },
    { GX_VA_NULL, 0, 0, 0 },
};

static f32 GXDefaultProjData[] = { 1.0f, 0.0f, 1.0f, 0.0f, -1.0f, -2.0f, 0.0f };

static OSResetFunctionInfo GXResetFuncInfo = { __GXShutdown, 127, NULL, NULL };

#define OS_BUS_CLOCK (*(u32*)0x800000F8)

static inline void EnableWriteGatherPipe(void)
{
    u32 hid2 = PPCMfhid2();

    PPCMtwpar(0x0C008000);
    hid2 |= 0x40000000;
    PPCMthid2(hid2);
}

GXFifoObj* GXInit(void* base, u32 size)
{
    u32 i;
    u8 _[8];
    u32 reg;
    u32 freqBase;
    static u32 resetFuncRegistered;

    OSRegisterVersion(__GXVersion);
    gx->inDispList = FALSE;
    gx->dlSaveContext = TRUE;
    gx->abtWaitPECopy = TRUE;
    gx->tcsManEnab = 0;
    gx->tevTcEnab = 0;
    GXSetMisc(1, 0);
    __piReg = (u32*)0xCC003000;
    __cpReg = (u16*)0xCC000000;
    __peReg = (u16*)0xCC001000;
    __memReg = (u16*)0xCC004000;
    __GXFifoInit();
    GXInitFifoBase(&FifoObj, base, size);
    GXSetCPUFifo(&FifoObj);
    GXSetGPFifo(&FifoObj);
    if (!resetFuncRegistered) {
        OSRegisterResetFunction(&GXResetFuncInfo);
        resetFuncRegistered = TRUE;
    }
    __GXPEInit();
    EnableWriteGatherPipe();

    gx->genMode = 0;
    SET_REG_FIELD(0, gx->genMode, 8, 24, 0);
    gx->bpMask = 255;
    SET_REG_FIELD(0, gx->bpMask, 8, 24, 0xF);
    gx->lpSize = 0;
    SET_REG_FIELD(0, gx->lpSize, 8, 24, 0x22);
    for (i = 0; i < 16; ++i) {
        gx->tevc[i] = 0;
        gx->teva[i] = 0;
        gx->tref[i / 2] = 0;
        gx->texmapId[i] = 0xFF;
        SET_REG_FIELD(0, gx->tevc[i], 8, 24, 0xC0 + i * 2);
        SET_REG_FIELD(0, gx->teva[i], 8, 24, 0xC1 + i * 2);
        SET_REG_FIELD(0, gx->tevKsel[i / 2], 8, 24, 0xF6 + i / 2);
        SET_REG_FIELD(0, gx->tref[i / 2], 8, 24, 0x28 + i / 2);
    }
    gx->iref = 0;
    SET_REG_FIELD(0, gx->iref, 8, 24, 0x27);
    for (i = 0; i < 8; ++i) {
        gx->suTs0[i] = 0;
        gx->suTs1[i] = 0;
        SET_REG_FIELD(0, gx->suTs0[i], 8, 24, 0x30 + i * 2);
        SET_REG_FIELD(0, gx->suTs1[i], 8, 24, 0x31 + i * 2);
    }
    SET_REG_FIELD(0, gx->suScis0, 8, 24, 0x20);
    SET_REG_FIELD(0, gx->suScis1, 8, 24, 0x21);
    SET_REG_FIELD(0, gx->cmode0, 8, 24, 0x41);
    SET_REG_FIELD(0, gx->cmode1, 8, 24, 0x42);
    SET_REG_FIELD(0, gx->zmode, 8, 24, 0x40);
    SET_REG_FIELD(0, gx->peCtrl, 8, 24, 0x43);
    SET_REG_FIELD(0, gx->cpTex, 2, 7, 0);
    gx->dirtyState = 0;
    gx->dirtyVAT = FALSE;
    freqBase = OS_BUS_CLOCK / 500;
    __GXFlushTextureState();
    reg = (freqBase >> 11) | 0x400 | 0x69000000;
    GX_WRITE_RAS_REG(reg);
    __GXFlushTextureState();
    reg = (freqBase / 4224) | 0x200 | 0x46000000;
    GX_WRITE_RAS_REG(reg);
    for (i = 0; i < 8; i++) {
        SET_REG_FIELD(0, gx->vatA[i], 1, 30, 1);
        SET_REG_FIELD(0, gx->vatB[i], 1, 31, 1);
        {
            s32 regAddr;
            GX_WRITE_U8(8);
            GX_WRITE_U8(i | 0x80);
            GX_WRITE_U32(gx->vatB[i]);
            regAddr = i - 12;
        }
    }
    {
        u32 reg1 = 0;
        u32 reg2 = 0;
        SET_REG_FIELD(0, reg1, 1, 0, 1);
        SET_REG_FIELD(0, reg1, 1, 1, 1);
        SET_REG_FIELD(0, reg1, 1, 2, 1);
        SET_REG_FIELD(0, reg1, 1, 3, 1);
        SET_REG_FIELD(0, reg1, 1, 4, 1);
        SET_REG_FIELD(0, reg1, 1, 5, 1);
        GX_WRITE_XF_REG(0, reg1);
        SET_REG_FIELD(0, reg2, 1, 0, 1);
        GX_WRITE_XF_REG(0x12, reg2);
    }
    {
        u32 reg = 0;
        SET_REG_FIELD(0, reg, 1, 0, 1);
        SET_REG_FIELD(0, reg, 1, 1, 1);
        SET_REG_FIELD(0, reg, 1, 2, 1);
        SET_REG_FIELD(0, reg, 1, 3, 1);
        SET_REG_FIELD(0, reg, 8, 24, 0x58);
        GX_WRITE_RAS_REG(reg);
    }

    for (i = 0; i < 8; i++) {
        GXInitTexCacheRegion(&gx->TexRegions[i], 0, i * 0x8000, 0, 0x80000 + i * 0x8000, 0);
    }
    for (i = 0; i < 4; i++) {
        GXInitTexCacheRegion(&gx->TexRegionsCI[i], 0, (i * 2 + 8) * 0x8000, 0, (i * 2 + 9) * 0x8000, 0);
    }
    for (i = 0; i < 16; i++) {
        GXInitTlutRegion(&gx->TlutRegions[i], 0xC0000 + i * 0x2000, 16);
    }
    for (i = 0; i < 4; i++) {
        GXInitTlutRegion(&gx->TlutRegions[i + 16], 0xE0000 + i * 0x8000, 64);
    }
    __cpReg[3] = 0;
    SET_REG_FIELD(0, gx->perfSel, 4, 4, 0);
    GX_WRITE_U8(0x8);
    GX_WRITE_U8(0x20);
    GX_WRITE_U32(gx->perfSel);
    GX_WRITE_XF_REG(6, 0);
    GX_WRITE_RAS_REG(0x23000000);
    GX_WRITE_RAS_REG(0x24000000);
    GX_WRITE_RAS_REG(0x67000000);
    __GXSetTmemConfig(0);
    __GXInitGX();
    return &FifoObj;
}

void __GXInitGX(void)
{
    Mtx identity_mtx;
    GXRenderModeObj* rmodeObj;
    GXColor clearColor = {64, 64, 64, 255};
    GXColor ambColor = {0, 0, 0, 0};
    GXColor matColor = {255, 255, 255, 255};
    u32 i;

    switch (VIGetTvFormat()) {
    case 0:
        rmodeObj = &GXNtsc480IntDf;
        break;
    case 1:
        rmodeObj = &GXPal528IntDf;
        break;
    case 5:
        rmodeObj = &GXEurgb60Hz480IntDf;
        break;
    case 2:
        rmodeObj = &GXMpal480IntDf;
        break;
    default:
        rmodeObj = &GXNtsc480IntDf;
        break;
    }

    GXSetCopyClear(clearColor, 0xFFFFFF);
    GXSetTexCoordGen2(0, 1, 4, 0x3C, 0, 0x7D);
    GXSetTexCoordGen2(1, 1, 5, 0x3C, 0, 0x7D);
    GXSetTexCoordGen2(2, 1, 6, 0x3C, 0, 0x7D);
    GXSetTexCoordGen2(3, 1, 7, 0x3C, 0, 0x7D);
    GXSetTexCoordGen2(4, 1, 8, 0x3C, 0, 0x7D);
    GXSetTexCoordGen2(5, 1, 9, 0x3C, 0, 0x7D);
    GXSetTexCoordGen2(6, 1, 10, 0x3C, 0, 0x7D);
    GXSetTexCoordGen2(7, 1, 11, 0x3C, 0, 0x7D);
    GXSetNumTexGens(1);
    GXClearVtxDesc();
    GXInvalidateVtxCache();
    for (i = 9; i <= 0x18; i++) {
        GXSetArray(i, gx, 0);
    }
    for (i = 0; i < 8; i++) {
        GXSetVtxAttrFmtv(i, GXDefaultVATList);
    }
    GXSetLineWidth(6, 0);
    GXSetPointSize(6, 0);
    GXEnableTexOffsets(0, 0, 0);
    GXEnableTexOffsets(1, 0, 0);
    GXEnableTexOffsets(2, 0, 0);
    GXEnableTexOffsets(3, 0, 0);
    GXEnableTexOffsets(4, 0, 0);
    GXEnableTexOffsets(5, 0, 0);
    GXEnableTexOffsets(6, 0, 0);
    GXEnableTexOffsets(7, 0, 0);
    identity_mtx[0][0] = 1.0f;
    identity_mtx[0][1] = 0.0f;
    identity_mtx[0][2] = 0.0f;
    identity_mtx[0][3] = 0.0f;
    identity_mtx[1][0] = 0.0f;
    identity_mtx[1][1] = 1.0f;
    identity_mtx[1][2] = 0.0f;
    identity_mtx[1][3] = 0.0f;
    identity_mtx[2][0] = 0.0f;
    identity_mtx[2][1] = 0.0f;
    identity_mtx[2][2] = 1.0f;
    identity_mtx[2][3] = 0.0f;
    GXLoadPosMtxImm(identity_mtx, 0);
    GXLoadNrmMtxImm(identity_mtx, 0);
    GXSetCurrentMtx(0);
    GXLoadTexMtxImm(identity_mtx, 0x3C, 0);
    GXLoadTexMtxImm(identity_mtx, 0x7D, 0);
    GXSetViewport(0.0f, 0.0f, rmodeObj->fbWidth,
                     rmodeObj->xfbHeight, 0.0f, 1.0f);
    GXSetProjectionv(GXDefaultProjData);
    GXSetCoPlanar(0);
    GXSetCullMode(2);
    GXSetClipMode(0);
    GXSetScissor(0, 0, rmodeObj->fbWidth, rmodeObj->efbHeight);
    GXSetScissorBoxOffset(0, 0);
    GXSetNumChans(0);
    GXSetChanCtrl(4, 0, 0, 1, 0, 0, 2);
    GXSetChanAmbColor(4, ambColor);
    GXSetChanMatColor(4, matColor);
    GXSetChanCtrl(5, 0, 0, 1, 0, 0, 2);
    GXSetChanAmbColor(5, ambColor);
    GXSetChanMatColor(5, matColor);
    GXInvalidateTexAll();
    gx->nextTexRgn = 0;
    gx->nextTexRgnCI = 0;
    GXSetTexRegionCallback(__GXDefaultTexRegionCallback);
    GXSetTlutRegionCallback(__GXDefaultTlutRegionCallback);
    GXSetTevOrder(0, 0, 0, 4);
    GXSetTevOrder(1, 1, 1, 4);
    GXSetTevOrder(2, 2, 2, 4);
    GXSetTevOrder(3, 3, 3, 4);
    GXSetTevOrder(4, 4, 4, 4);
    GXSetTevOrder(5, 5, 5, 4);
    GXSetTevOrder(6, 6, 6, 4);
    GXSetTevOrder(7, 7, 7, 4);
    GXSetTevOrder(8, 0xFF, 0xFF, 0xFF);
    GXSetTevOrder(9, 0xFF, 0xFF, 0xFF);
    GXSetTevOrder(10, 0xFF, 0xFF, 0xFF);
    GXSetTevOrder(11, 0xFF, 0xFF, 0xFF);
    GXSetTevOrder(12, 0xFF, 0xFF, 0xFF);
    GXSetTevOrder(13, 0xFF, 0xFF, 0xFF);
    GXSetTevOrder(14, 0xFF, 0xFF, 0xFF);
    GXSetTevOrder(15, 0xFF, 0xFF, 0xFF);
    GXSetNumTevStages(1);
    GXSetTevOp(0, 3);
    GXSetAlphaCompare(7, 0, 0, 7, 0);
    GXSetZTexture(0, 0x11, 0);
    for (i = 0; i < 16; i++) {
        GXSetTevKColorSel(i, 6);
        GXSetTevKAlphaSel(i, 0);
        GXSetTevSwapMode(i, 0, 0);
    }
    GXSetTevSwapModeTable(0, 0, 1, 2, 3);
    GXSetTevSwapModeTable(1, 0, 0, 0, 3);
    GXSetTevSwapModeTable(2, 1, 1, 1, 3);
    GXSetTevSwapModeTable(3, 2, 2, 2, 3);
    for (i = 0; i < 16; i++) {
        GXSetTevDirect(i);
    }
    GXSetNumIndStages(0);
    GXSetIndTexCoordScale(0, 0, 0);
    GXSetIndTexCoordScale(1, 0, 0);
    GXSetIndTexCoordScale(2, 0, 0);
    GXSetIndTexCoordScale(3, 0, 0);
    GXSetFog(0, 0.0f, 1.0f, 0.1f,
                1.0f, ambColor);
    GXSetFogRangeAdj(0, 0, 0);
    GXSetBlendMode(0, 4, 5, 0);
    GXSetColorUpdate(1);
    GXSetAlphaUpdate(1);
    GXSetZMode(1, 3, 1);
    GXSetZCompLoc(1);
    GXSetDither(1);
    GXSetDstAlpha(0, 0);
    GXSetPixelFmt(0, 0);
    GXSetFieldMask(1, 1);
    GXSetFieldMode(rmodeObj->field_rendering,
                      ((rmodeObj->viHeight == 2 * rmodeObj->xfbHeight) ? GX_ENABLE : GX_DISABLE));
    GXSetDispCopySrc(0, 0, rmodeObj->fbWidth, rmodeObj->efbHeight);
    GXSetDispCopyDst(rmodeObj->fbWidth, rmodeObj->efbHeight);
    GXSetDispCopyYScale((f32)(rmodeObj->xfbHeight) / (f32)(rmodeObj->efbHeight));
    GXSetCopyClamp(3);
    GXSetCopyFilter(rmodeObj->aa, rmodeObj->sample_pattern, 1, rmodeObj->vfilter);
    GXSetDispCopyGamma(0);
    GXSetDispCopyFrame2Field(0);
    GXClearBoundingBox();
    GXPokeColorUpdate(1);
    GXPokeAlphaUpdate(1);
    GXPokeDither(0);
    GXPokeBlendMode(0, 0, 1, 0xF);
    GXPokeAlphaMode(7, 0);
    GXPokeAlphaRead(1);
    GXPokeDstAlpha(0, 0);
    GXPokeZMode(1, 7, 1);
    GXSetGPMetric(0x23, 0x16);
    GXClearGPMetric();
}
