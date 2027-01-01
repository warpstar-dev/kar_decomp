#include "types.h"
#include "dolphin/os.h"
#include "dolphin/os/OSInterrupt.h"
#include "dolphin/os/OSError.h"
#include "dolphin/os/OSThread.h"
#include "dolphin/os.h"
#include "dolphin/si.h"
#include "dolphin/vi.h"
#include "dolphin/hw_regs.h"
#include "dolphin/os/OSSram.h"
#include "dolphin/gx/GXStruct.h"

static BOOL IsInitialized;
static volatile u32 retraceCount;
static volatile u32 flushFlag;
static OSThreadQueue retraceQueue;
static VIRetraceCallback PreCB;
static VIRetraceCallback PostCB;
static u32 encoderType;
static s16 displayOffsetH;
static s16 displayOffsetV;
static volatile u32 shdwChangeMode;
static volatile u64 changed;
static volatile u32 changeMode;
static volatile u64 shdwChanged;
static VITimingInfo* CurrTiming;

static s32 CurrTvMode;
static u32 NextBufAddr;
static u32 CurrBufAddr;
static u32 FBSet;

const char* __VIVersion = "<< Dolphin SDK - VI\trelease build: Sep  5 2002 05:33:13 (0x2301) >>";

static VITimingInfo timing[10] = {
    { 0x6, 0xf0, 0x18, 0x19, 0x3, 0x2, 0xc, 0xd, 0xc, 0xd, 0x208, 0x207, 0x208, 0x207, 0x20d, 0x1ad, 0x40, 0x47, 0x69, 0xa2, 0x175, 0x7a, 0x19c },
    { 0x6, 0xf0, 0x18, 0x18, 0x4, 0x4, 0xc, 0xc, 0xc, 0xc, 0x208, 0x208, 0x208, 0x208, 0x20e, 0x1ad, 0x40, 0x47, 0x69, 0xa2, 0x175, 0x7a, 0x19c },
    { 0x5, 0x11f, 0x23, 0x24, 0x1, 0x0, 0xd, 0xc, 0xb, 0xa, 0x26b, 0x26a, 0x269, 0x26c, 0x271, 0x1b0, 0x40, 0x4b, 0x6a, 0xac, 0x17c, 0x85, 0x1a4 },
    { 0x5, 0x11f, 0x21, 0x21, 0x2, 0x2, 0xd, 0xb, 0xd, 0xb, 0x26b, 0x26d, 0x26b, 0x26d, 0x270, 0x1b0, 0x40, 0x4b, 0x6a, 0xac, 0x17c, 0x85, 0x1a4 },
    { 0x6, 0xf0, 0x18, 0x19, 0x3, 0x2, 0x10, 0xf, 0xe, 0xd, 0x206, 0x205, 0x204, 0x207, 0x20d, 0x1ad, 0x40, 0x4e, 0x70, 0xa2, 0x175, 0x7a, 0x19c },
    { 0x6, 0xf0, 0x18, 0x18, 0x4, 0x4, 0x10, 0xe, 0x10, 0xe, 0x206, 0x208, 0x206, 0x208, 0x20e, 0x1ad, 0x40, 0x4e, 0x70, 0xa2, 0x175, 0x7a, 0x19c },
    { 0xc, 0x1e0, 0x30, 0x30, 0x6, 0x6, 0x18, 0x18, 0x18, 0x18, 0x40e, 0x40e, 0x40e, 0x40e, 0x41a, 0x1ad, 0x40, 0x47, 0x69, 0xa2, 0x175, 0x7a, 0x19c },
    { 0xc, 0x1e0, 0x2c, 0x2c, 0xa, 0xa, 0x18, 0x18, 0x18, 0x18, 0x40e, 0x40e, 0x40e, 0x40e, 0x41a, 0x1ad, 0x40, 0x47, 0x69, 0xa8, 0x17b, 0x7a, 0x19c },
    { 0x6, 0xf1, 0x18, 0x19, 0x1, 0x0, 0xc, 0xd, 0xc, 0xd, 0x208, 0x207, 0x208, 0x207, 0x20d, 0x1ad, 0x40, 0x47, 0x69, 0x9f, 0x172, 0x7a, 0x19c },
    { 0xc, 0x1e0, 0x30, 0x30, 0x6, 0x6, 0x18, 0x18, 0x18, 0x18, 0x40e, 0x40e, 0x40e, 0x40e, 0x41a, 0x1ad, 0x40, 0x47, 0x69, 0xb4, 0x187, 0x7a, 0x19c },
};

static u16 taps[25] = { 0x1f0, 0x1dc, 0x1ae, 0x174, 0x129, 0xdb, 0x8e, 0x46, 0xc, 0xe2, 0xcb, 0xc0, 0xc4, 0xcf, 0xde, 0xec, 0xfc, 0x8, 0xf, 0x13, 0x13, 0xf, 0xc, 0x8, 0x1 };

static u16 regs[60];

static u16 shdwRegs[60];

static VIPositionInfo HorVer;

static inline s32 cntlzd(u64 bit)
{
    u32 hi;
    u32 lo;
    s32 value;

    hi = bit >> 32;
    lo = bit & 0xFFFFFFFF;
    value = __cntlzw(hi);
    if (value < 32) {
        return value;
    }
    return __cntlzw(lo) + 32;
}

static u32 getCurrentFieldEvenOdd(void);
static inline int VISetRegs(void)
{
    s32 regIndex;

    if (!(changeMode == 1 && getCurrentFieldEvenOdd() == 0)) {
        while (shdwChanged) {
            regIndex = cntlzd(shdwChanged);
            __VIRegs[regIndex] = shdwRegs[regIndex];
            shdwChanged &= ~((u64)1 << (63 - regIndex));
        }
        changeMode = 0;
        CurrTiming = HorVer.timing;
        CurrTvMode = HorVer.tv;
        CurrBufAddr = NextBufAddr;
        return 1;
    }
    return 0;
}

static void __VIRetraceHandler(s16 interrupt, OSContext* context)
{
    OSContext exceptionContext;
    u16 reg;
    u32 inter;

    inter = 0;
    reg = __VIRegs[VI_DISP_INT_0];
    if (reg & 0x8000) {
        __VIRegs[VI_DISP_INT_0] = reg & ~0x8000;
        inter |= 1;
    }
    reg = __VIRegs[VI_DISP_INT_1];
    if (reg & 0x8000) {
        __VIRegs[VI_DISP_INT_1] = reg & ~0x8000;
        inter |= 2;
    }
    reg = __VIRegs[VI_DISP_INT_2];
    if (reg & 0x8000) {
        __VIRegs[VI_DISP_INT_2] = reg & ~0x8000;
        inter |= 4;
    }
    reg = __VIRegs[VI_DISP_INT_3];
    if (reg & 0x8000) {
        __VIRegs[VI_DISP_INT_3] = reg & ~0x8000;
        inter |= 8;
    }
    if ((inter & 4) || (inter & 8)) {
        OSSetCurrentContext(context);
        return;
    }
    retraceCount++;
    OSClearContext(&exceptionContext);
    OSSetCurrentContext(&exceptionContext);
    if (PreCB) {
        PreCB(retraceCount);
    }
    if (flushFlag) {
        if (VISetRegs()) {
            flushFlag = 0;
            SIRefreshSamplingRate();
        }
    }
    if (PostCB) {
        OSClearContext(&exceptionContext);
        PostCB(retraceCount);
    }
    OSWakeupThread(&retraceQueue);
    OSClearContext(&exceptionContext);
    OSSetCurrentContext(context);
}

VIRetraceCallback VISetPreRetraceCallback(VIRetraceCallback cb)
{
    BOOL enabled;
    VIRetraceCallback oldcb;

    oldcb = PreCB;
    enabled = OSDisableInterrupts();
    PreCB = cb;
    OSRestoreInterrupts(enabled);
    return oldcb;
}

VIRetraceCallback VISetPostRetraceCallback(VIRetraceCallback cb)
{
    BOOL enabled;
    VIRetraceCallback oldcb;

    oldcb = PostCB;
    enabled = OSDisableInterrupts();
    PostCB = cb;
    OSRestoreInterrupts(enabled);
    return oldcb;
}

static VITimingInfo* getTiming(u32 mode)
{
    switch (mode) {
    case 0:
        return &timing[0];
    case 1:
        return &timing[1];
    case 4:
        return &timing[2];
    case 5:
        return &timing[3];
    case 20:
        return &timing[0];
    case 21:
        return &timing[1];
    case 8:
        return &timing[4];
    case 9:
        return &timing[5];
    case 2:
        return &timing[6];
    case 3:
        return &timing[7];
    case 16:
        return &timing[2];
    case 17:
        return &timing[3];
    case 24:
        return &timing[8];
    case 26:
        return &timing[9];
    default:
        return NULL;
    }
}

static inline u32 getEncoderType(void)
{
    return 1;
}

void __VIInit(s32 mode)
{
    VITimingInfo* tm;
    u32 nonInter;
    u32 tv;
    volatile u32 a;
    u16 hct;
    u16 vct;
    u32 encoderType;

    encoderType = getEncoderType();
    nonInter = mode & 2;
    tv = (u32)mode >> 2;
    *(u32*)0x800000CC = tv;
    if (encoderType == 0) {
        tv = 3;
    }
    tm = getTiming(mode);
    __VIRegs[VI_DISP_CONFIG] = 2;

    for (a = 0; a < 1000; a++) {
    }

    __VIRegs[VI_DISP_CONFIG] = 0;
    __VIRegs[VI_HORIZ_TIMING_0U] = (u32)tm->hlw;
    __VIRegs[VI_HORIZ_TIMING_0L] = tm->hce | (tm->hcs << 8);
    __VIRegs[VI_HORIZ_TIMING_1U] = tm->hsy | ((tm->hbe640 & 0x1FF) << 7);
    __VIRegs[VI_HORIZ_TIMING_1L] = (tm->hbe640 >> 9) | ((tm->hbs640 & 0xFFFF) << 1);
    if (encoderType == 0) {
        __VIRegs[0x39] = tm->hbeCCIR656 | 0x8000;
        __VIRegs[0x3A] = (u32)tm->hbsCCIR656;
    }
    __VIRegs[VI_VERT_TIMING] = (u32)tm->equ;
    __VIRegs[VI_VERT_TIMING_ODD_U] = (u32)(tm->prbOdd + (tm->acv * 2) - 2);
    __VIRegs[VI_VERT_TIMING_ODD] = (u32)(tm->psbOdd + 2);
    __VIRegs[VI_VERT_TIMING_EVEN_U] = (u32)(tm->prbEven + (tm->acv * 2) - 2);
    __VIRegs[VI_VERT_TIMING_EVEN] = (u32)(tm->psbEven + 2);
    __VIRegs[VI_BBI_ODD_U] = tm->bs1 | (tm->be1 << 5);
    __VIRegs[VI_BBI_ODD] = tm->bs3 | (tm->be3 << 5);
    __VIRegs[VI_BBI_EVEN_U] = tm->bs2 | (tm->be2 << 5);
    __VIRegs[VI_BBI_EVEN] = tm->bs4 | (tm->be4 << 5);
    __VIRegs[VI_HSW] = 0x2828;
    __VIRegs[VI_DISP_INT_1U] = 1;
    __VIRegs[VI_DISP_INT_1] = 0x1001;
    hct = tm->hlw + 1;
    vct = (tm->nhlines / 2) + 1;
    __VIRegs[VI_DISP_INT_0U] = (u16)(u32)hct;
    __VIRegs[VI_DISP_INT_0] = vct | 0x1000;
    if (mode != 2 && mode != 3 && mode != 26) {
        __VIRegs[VI_DISP_CONFIG] = (nonInter << 2) | 1 | (tv << 8);
        __VIRegs[VI_CLOCK_SEL] = 0;
        return;
    }
    __VIRegs[VI_DISP_CONFIG] = (tv << 8) | 5;
    __VIRegs[VI_CLOCK_SEL] = 1;
}

#define MAX(a, b) ((a) > (b) ? (a) : (b))

#define MIN(a, b) ((a) < (b) ? (a) : (b))

#define CLAMP(val, min, max) ((val) > (max) ? (max) : (val) < (min) ? (min) : (val))

static inline void AdjustPosition(u16 acv)
{
    s32 coeff;
    s32 frac;

    HorVer.AdjustedDispPosX = CLAMP((s16)HorVer.DispPosX + displayOffsetH, 0, 0x2D0 - HorVer.DispSizeX);
    coeff = (HorVer.FBMode == 0) ? 2 : 1;
    frac = HorVer.DispPosY & 1;
    HorVer.AdjustedDispPosY = MAX((s16)HorVer.DispPosY + displayOffsetV, frac);
    HorVer.AdjustedDispSizeY = HorVer.DispSizeY + MIN((s16)HorVer.DispPosY + displayOffsetV - frac, 0) -
                               MAX((s16)HorVer.DispPosY + (s16)HorVer.DispSizeY + displayOffsetV - (((s16)acv * 2) - frac), 0);
    HorVer.AdjustedPanPosY = HorVer.PanPosY - (MIN((s16)HorVer.DispPosY + displayOffsetV - frac, 0) / coeff);
    HorVer.AdjustedPanSizeY = HorVer.PanSizeY + (MIN((s16)HorVer.DispPosY + displayOffsetV - frac, 0) / coeff) -
                              (MAX((s16)HorVer.DispPosY + (s16)HorVer.DispSizeY + displayOffsetV - (((s16)acv * 2) - frac), 0) / coeff);
}

static inline void ImportAdjustingValues(void)
{
    OSSram* sram = __OSLockSram();

    displayOffsetH = sram->displayOffsetH;
    displayOffsetV = 0;
    __OSUnlockSram(FALSE);
}

void VIInit(void)
{
    u16 dspCfg;
    u32 value;
    u32 tv;
    u32 tvInBootrom;

    if (IsInitialized) {
        return;
    }
    OSRegisterVersion(__VIVersion);
    IsInitialized = TRUE;

    encoderType = 1;
    if (!(__VIRegs[VI_DISP_CONFIG] & 1)) {
        __VIInit(0);
    }
    retraceCount = 0;
    changed = 0;
    shdwChanged = 0;
    shdwChangeMode = 0;
    changeMode = 0;
    flushFlag = 0;
    __VIRegs[VI_FCT_0U] = taps[0] | ((taps[1] & 0x3F) << 10);
    __VIRegs[VI_FCT_0] = (taps[1] >> 6) | (taps[2] << 4);
    __VIRegs[VI_FCT_1U] = taps[3] | ((taps[4] & 0x3F) << 10);
    __VIRegs[VI_FCT_1] = (taps[4] >> 6) | (taps[5] << 4);
    __VIRegs[VI_FCT_2U] = taps[6] | ((taps[7] & 0x3F) << 10);
    __VIRegs[VI_FCT_2] = (taps[7] >> 6) | (taps[8] << 4);
    __VIRegs[VI_FCT_3U] = taps[9] | (taps[10] << 8);
    __VIRegs[VI_FCT_3] = taps[11] | (taps[12] << 8);
    __VIRegs[VI_FCT_4U] = taps[13] | (taps[14] << 8);
    __VIRegs[VI_FCT_4] = taps[15] | (taps[16] << 8);
    __VIRegs[VI_FCT_5U] = taps[17] | (taps[18] << 8);
    __VIRegs[VI_FCT_5] = taps[19] | (taps[20] << 8);
    __VIRegs[VI_FCT_6U] = taps[21] | (taps[22] << 8);
    __VIRegs[VI_FCT_6] = taps[23] | (taps[24] << 8);
    __VIRegs[VI_WIDTH] = 640;

    ImportAdjustingValues();

    dspCfg = __VIRegs[VI_DISP_CONFIG];
    tvInBootrom = *(u32*)0x800000CC;
    HorVer.nonInter = (dspCfg & 4) >> 2;
    HorVer.tv = (dspCfg & 0x300) >> 8;
    if (tvInBootrom == 1 && HorVer.tv == 0) {
        HorVer.tv = 5;
    }

    tv = (HorVer.tv == 3) ? 0 : HorVer.tv;
    HorVer.timing = getTiming((tv << 2) + HorVer.nonInter);

    regs[VI_DISP_CONFIG] = dspCfg;

    CurrTiming = HorVer.timing;
    CurrTvMode = HorVer.tv;

    HorVer.DispSizeX = 640;
    HorVer.DispSizeY = CurrTiming->acv * 2;
    HorVer.DispPosX = (720 - HorVer.DispSizeX) / 2;
    HorVer.DispPosY = 0;

    AdjustPosition(CurrTiming->acv);

    HorVer.FBSizeX = 640;
    HorVer.FBSizeY = CurrTiming->acv * 2;
    HorVer.PanPosX = 0;
    HorVer.PanPosY = 0;
    HorVer.PanSizeX = 640;
    HorVer.PanSizeY = CurrTiming->acv * 2;
    HorVer.FBMode = 0;
    HorVer.wordPerLine = 40;
    HorVer.std = 40;
    HorVer.wpl = 40;
    HorVer.xof = 0;
    HorVer.black = TRUE;
    HorVer.threeD = FALSE;

    OSInitThreadQueue(&retraceQueue);

    value = __VIRegs[VI_DISP_INT_0];
    value &= ~0x8000;
    value = (u16)value;
    __VIRegs[VI_DISP_INT_0] = value;

    value = __VIRegs[VI_DISP_INT_1];
    value &= ~0x8000;
    value = (u16)value;
    __VIRegs[VI_DISP_INT_1] = value;

    PreCB = NULL;
    PostCB = NULL;
    __OSSetInterruptHandler(24, __VIRetraceHandler);
    __OSUnmaskInterrupts(0x80);
}

void VIWaitForRetrace(void)
{
    BOOL enabled;
    u32 count;

    enabled = OSDisableInterrupts();
    count = retraceCount;
    do {
        OSSleepThread(&retraceQueue);
    } while (count == retraceCount);
    OSRestoreInterrupts(enabled);
}

#define MARK_CHANGED(index) (changed |= 1LL << (63 - (index)))

static inline void calcFbbs(u32 bufAddr, u16 panPosX, u16 panPosY, u8 wordPerLine,
                     s32 xfbMode, u16 dispPosY, u32* tfbb, u32* bfbb)
{
    u32 bytesPerLine;
    u32 xoffInWords;
    u32 tmp;

    xoffInWords = (panPosX & ~0xF) >> 4;
    bytesPerLine = (wordPerLine & 0xFF) << 5;
    *tfbb = bufAddr + (xoffInWords << 5) + (bytesPerLine * panPosY);
    *bfbb = (xfbMode == 0) ? *tfbb : *tfbb + bytesPerLine;
    if (dispPosY % 2 == 1) {
        tmp = *tfbb;
        *tfbb = *bfbb;
        *bfbb = tmp;
    }
    *tfbb &= 0x3FFFFFFF;
    *bfbb &= 0x3FFFFFFF;
}

static void setFbbRegs(VIPositionInfo* hv, u32* tfbb, u32* bfbb, u32* rtfbb,
                       u32* rbfbb)
{
    u32 shifted;

    calcFbbs(hv->bufAddr, hv->PanPosX, hv->AdjustedPanPosY,
             hv->wordPerLine, hv->FBMode, hv->AdjustedDispPosY,
             tfbb, bfbb);
    if (hv->threeD) {
        calcFbbs(hv->rbufAddr, hv->PanPosX, hv->AdjustedPanPosY,
                 hv->wordPerLine, hv->FBMode, hv->AdjustedDispPosY,
                 rtfbb, rbfbb);
    }
    if (*tfbb < 0x01000000U && *bfbb < 0x01000000U && *rtfbb < 0x01000000U &&
        *rbfbb < 0x01000000U)
    {
        shifted = 0;
    } else {
        shifted = 1;
    }
    if (shifted) {
        *tfbb >>= 5;
        *bfbb >>= 5;
        *rtfbb >>= 5;
        *rbfbb >>= 5;
    }

    regs[VI_TOP_FIELD_BASE_LEFT_U] = (u16) *tfbb & 0xFFFF;
    MARK_CHANGED(VI_TOP_FIELD_BASE_LEFT_U);
    regs[VI_TOP_FIELD_BASE_LEFT] = (shifted << 12) | ((*tfbb >> 16) | (hv->xof << 8));
    MARK_CHANGED(VI_TOP_FIELD_BASE_LEFT);
    regs[VI_BTTM_FIELD_BASE_LEFT_U] = (u16) *bfbb & 0xFFFF;
    MARK_CHANGED(VI_BTTM_FIELD_BASE_LEFT_U);
    regs[VI_BTTM_FIELD_BASE_LEFT] = (*bfbb >> 16);
    MARK_CHANGED(VI_BTTM_FIELD_BASE_LEFT);
    if (hv->threeD) {
        regs[VI_TOP_FIELD_BASE_RIGHT_U] = (u16) *rtfbb & 0xFFFF;
        MARK_CHANGED(VI_TOP_FIELD_BASE_RIGHT_U);
        regs[VI_TOP_FIELD_BASE_RIGHT] = *rtfbb >> 16;
        MARK_CHANGED(VI_TOP_FIELD_BASE_RIGHT);
        regs[VI_BTTM_FIELD_BASE_RIGHT_U] = (u16) *rbfbb & 0xFFFF;
        MARK_CHANGED(VI_BTTM_FIELD_BASE_RIGHT_U);
        regs[VI_BTTM_FIELD_BASE_RIGHT] = *rbfbb >> 16;
        MARK_CHANGED(VI_BTTM_FIELD_BASE_RIGHT);
    }
}

static void setVerticalRegs(u16 dispPosY, u16 dispSizeY, u8 equ, u16 acv, u16 prbOdd, u16 prbEven,
                        u16 psbOdd, u16 psbEven, BOOL black)
{
    u16 actualPrbOdd;
    u16 actualPrbEven;
    u16 actualPsbOdd;
    u16 actualPsbEven;
    u16 actualAcv;
    u16 c;
    u16 d;

    if (regs[VI_CLOCK_SEL] & 1) {
        c = 1;
        d = 2;
    } else {
        c = 2;
        d = 1;
    }
    if ((dispPosY % 2) == 0) {
        actualPrbOdd = prbOdd + (d * dispPosY);
        actualPsbOdd = psbOdd + (d * (((c * acv) - dispSizeY) - dispPosY));
        actualPrbEven = prbEven + (d * dispPosY);
        actualPsbEven = psbEven + (d * (((c * acv) - dispSizeY) - dispPosY));
    } else {
        actualPrbOdd = prbEven + (d * dispPosY);
        actualPsbOdd = psbEven + (d * (((c * acv) - dispSizeY) - dispPosY));
        actualPrbEven = prbOdd + (d * dispPosY);
        actualPsbEven = psbOdd + (d * (((c * acv) - dispSizeY) - dispPosY));
    }
    actualAcv = dispSizeY / c;
    if (black) {
        actualPrbOdd += actualAcv * 2 - 2;
        actualPsbOdd += 2;
        actualPrbEven += actualAcv * 2 - 2;
        actualPsbEven += 2;
        actualAcv = 0;
    }
    regs[VI_VERT_TIMING] = equ | (actualAcv << 4);
    MARK_CHANGED(VI_VERT_TIMING);
    regs[VI_VERT_TIMING_ODD_U] = (u16)(u32)actualPrbOdd;
    MARK_CHANGED(VI_VERT_TIMING_ODD_U);
    regs[VI_VERT_TIMING_ODD] = (u16)(u32)actualPsbOdd;
    MARK_CHANGED(VI_VERT_TIMING_ODD);
    regs[VI_VERT_TIMING_EVEN_U] = (u16)(u32)actualPrbEven;
    MARK_CHANGED(VI_VERT_TIMING_EVEN_U);
    regs[VI_VERT_TIMING_EVEN] = (u16)(u32)actualPsbEven;
    MARK_CHANGED(VI_VERT_TIMING_EVEN);
}

static inline u32 getCurrentHalfLine(void)
{
    u32 hcount;
    u32 vcount0;
    u32 vcount;

    vcount = __VIRegs[VI_VERT_COUNT] & 0x7FF;
    do {
        vcount0 = vcount;
        hcount = __VIRegs[VI_HORIZ_COUNT] & 0x7FF;
        vcount = __VIRegs[VI_VERT_COUNT] & 0x7FF;
    } while (vcount0 != vcount);
    return ((vcount - 1) * 2) + ((hcount - 1) / CurrTiming->hlw);
}

static inline u32 getCurrentFieldEvenOdd_i(void)
{
    if (getCurrentHalfLine() < CurrTiming->nhlines) {
        return 1U;
    }
    return 0U;
}

static inline void setScalingRegs(u16 panSizeX, u16 dispSizeX, BOOL threeD)
{
    u32 scale;

    panSizeX = threeD ? (panSizeX << 1) : panSizeX;
    if (panSizeX < dispSizeX) {
        scale = (u32) (dispSizeX + (panSizeX << 8) - 1) / dispSizeX;
        regs[VI_HSR] = scale | 0x1000;
        changed |= 0x04000000;
        regs[VI_WIDTH] = (u32) panSizeX;
        changed |= 0x80;
    } else {
        regs[VI_HSR] = 0x100;
        changed |= 0x04000000;
    }
}

static inline void setPicConfig(u16 fbSizeX, s32 xfbMode, u16 panPosX,
                         u16 panSizeX, u8* wordPerLine, u8* std, u8* wpl,
                         u8* xof)
{
    *wordPerLine = (fbSizeX + 15) / 16;
    *std = (xfbMode == 0) ? *wordPerLine : (u8) (*wordPerLine * 2);
    *xof = panPosX % 16;
    *wpl = (*xof + panSizeX + 15) / 16;
    regs[VI_HSW] = *std | (*wpl << 8);
    changed |= 0x8000000;
}

static u32 message;

volatile u32 __OSTVMode : 0x800000CC;

static inline void setInterruptRegs(VITimingInfo* tm)
{
    u16 hct, vct;
    u16 borrow;

    vct = tm->nhlines / 2;
    borrow = tm->nhlines % 2;
    if (borrow != 0) {
        hct = tm->hlw;
    } else {
        hct = 0;
    }
    vct++;
    hct++;
    regs[VI_DISP_INT_0U] = (u16) (u32) hct;
    MARK_CHANGED(VI_DISP_INT_0U);
    regs[VI_DISP_INT_0] = vct | 0x1000;
    MARK_CHANGED(VI_DISP_INT_0);
}

static inline void setBBIntervalRegs(VITimingInfo* tm)
{
    u16 val;

    val = tm->bs1 | (tm->be1 << 5);
    regs[VI_BBI_ODD_U] = val;
    changed |= 0x10000000000000;

    val = tm->bs3 | (tm->be3 << 5);
    regs[VI_BBI_ODD] = val;
    changed |= 0x20000000000000;

    val = tm->bs2 | (tm->be2 << 5);
    regs[VI_BBI_EVEN_U] = val;
    changed |= 0x4000000000000;

    val = tm->bs4 | (tm->be4 << 5);
    regs[VI_BBI_EVEN] = val;
    changed |= (1LL << (63 - 12));
}

static inline void setHorizontalRegs(VITimingInfo* tm, u16 dispPosX, u16 dispSizeX)
{
    u32 hbe;
    u32 hbs;
    u32 hbeLo;
    u32 hbeHi;

    regs[VI_HORIZ_TIMING_0U] = (u16) (u32) tm->hlw;
    MARK_CHANGED(VI_HORIZ_TIMING_0U);
    regs[VI_HORIZ_TIMING_0L] = tm->hce | (tm->hcs << 8);
    MARK_CHANGED(VI_HORIZ_TIMING_0L);
    hbe = tm->hbe640 - 40 + dispPosX;
    hbs = tm->hbs640 + 40 + dispPosX - (720 - dispSizeX);
    hbeLo = hbe & 0x1FF;
    hbeHi = hbe >> 9;
    regs[VI_HORIZ_TIMING_1U] = tm->hsy | (hbeLo << 7);
    MARK_CHANGED(VI_HORIZ_TIMING_1U);
    regs[VI_HORIZ_TIMING_1L] = hbeHi | (hbs * 2);
    MARK_CHANGED(VI_HORIZ_TIMING_1L);
}

#define STR_STARS "***************************************\n"

#define STR_1 " ! ! ! C A U T I O N ! ! !             \n"

#define STR_2 "This TV format \"DEBUG_PAL\" is only for \n"

#define STR_3 "temporary solution until PAL DAC board \n"

#define STR_4 "is available. Please do NOT use this   \n"

#define STR_5 "mode in real games!!!                  \n"

#define STR_PANIC "VIConfigure(): Tried to change mode from (%d) to (%d), which is forbidden\n"

#define STR_FILE "vi.c"

void VIConfigure(GXRenderModeObj* rm)
{
    VITimingInfo* tm;
    u32 reg1;
    u16 reg54;
    int enabled;
    u32 nonInter;
    s32 tvInBootrom;
    u32 tvInGame;

    enabled = OSDisableInterrupts();

    nonInter = rm->viTVmode & 0x3;
    if (HorVer.nonInter != nonInter) {
        shdwChangeMode = 1;
        HorVer.nonInter = nonInter;
    }

    tvInBootrom = __OSTVMode;
    tvInGame = (u32) rm->viTVmode >> 2;

    if (tvInGame == 4 && message == FALSE) {
        message = TRUE;
        OSReport(STR_STARS);
        OSReport(STR_1);
        OSReport(STR_2);
        OSReport(STR_3);
        OSReport(STR_4);
        OSReport(STR_5);
        OSReport(STR_STARS);
    }

    switch (tvInBootrom) {
    case 0:
    case 2:
    case 6:
        if (tvInGame == 0 || tvInGame == 2 || tvInGame == 6) {
            break;
        }
        goto panic;
    case 1:
    case 5:
        if (tvInGame == 1 || tvInGame == 5) {
            break;
        }
    default:
    panic:
        OSPanic(STR_FILE, 0x75c, STR_PANIC, tvInBootrom, tvInGame);
    }

    if (tvInGame == 0 || tvInGame == 2) {
        HorVer.tv = tvInBootrom;
    } else {
        HorVer.tv = tvInGame;
    }

    HorVer.DispPosX = rm->viXOrigin;
    HorVer.DispPosY =
        HorVer.nonInter == 1 ? (u16) (rm->viYOrigin * 2) : rm->viYOrigin;
    HorVer.DispSizeX = rm->viWidth;
    HorVer.FBSizeX = rm->fbWidth;
    HorVer.FBSizeY = rm->xfbHeight;
    HorVer.FBMode = rm->xFBmode;
    HorVer.PanSizeX = HorVer.FBSizeX;
    HorVer.PanSizeY = HorVer.FBSizeY;
    HorVer.PanPosX = 0;
    HorVer.PanPosY = 0;
    HorVer.DispSizeY = HorVer.nonInter == 2   ? HorVer.PanSizeY
                       : HorVer.nonInter == 3 ? HorVer.PanSizeY
                       : HorVer.FBMode == 0
                           ? (u16) (HorVer.PanSizeY * 2)
                           : HorVer.PanSizeY;
    HorVer.threeD = HorVer.nonInter == 3 ? 1 : 0;

    tm = getTiming((HorVer.tv << 2) + HorVer.nonInter);
    HorVer.timing = tm;
    AdjustPosition(tm->acv);

    if (encoderType == 0) {
        HorVer.tv = 3;
    }
    setInterruptRegs(tm);

    reg1 = regs[VI_DISP_CONFIG];
    if (HorVer.nonInter == 2 || HorVer.nonInter == 3) {
        reg1 = (reg1 & ~4) | 4;
    } else {
        reg1 = (reg1 & ~4) | ((HorVer.nonInter & 1) << 2);
    }
    reg1 = (reg1 & ~8) | (HorVer.threeD << 3);
    if (HorVer.tv == 4 || HorVer.tv == 5 || HorVer.tv == 6) {
        reg1 = (u32)(reg1 & ~0x300) | (u32)(0 << 8);
    } else {
        reg1 = (u32)(reg1 & ~0x300) | (u32)(HorVer.tv << 8);
    }
    regs[VI_DISP_CONFIG] = reg1;
    MARK_CHANGED(VI_DISP_CONFIG);

    reg54 = regs[VI_CLOCK_SEL];
    if (rm->viTVmode == 2 || rm->viTVmode == 3 || rm->viTVmode == 0x1a) {
        reg54 = (reg54 & ~1) | 1;
    } else {
        reg54 = (reg54 & ~1);
    }
    regs[VI_CLOCK_SEL] = reg54;
    MARK_CHANGED(VI_CLOCK_SEL);

    setScalingRegs(HorVer.PanSizeX, HorVer.DispSizeX, HorVer.threeD);
    setHorizontalRegs(tm, HorVer.AdjustedDispPosX, HorVer.DispSizeX);
    setBBIntervalRegs(tm);
    setPicConfig(HorVer.FBSizeX, HorVer.FBMode, HorVer.PanPosX,
                 HorVer.PanSizeX, &HorVer.wordPerLine, &HorVer.std,
                 &HorVer.wpl, &HorVer.xof);
    if (FBSet != 0) {
        setFbbRegs(&HorVer, &HorVer.tfbb, &HorVer.bfbb, &HorVer.rtfbb,
                   &HorVer.rbfbb);
    }
    setVerticalRegs(HorVer.AdjustedDispPosY, HorVer.AdjustedDispSizeY, tm->equ,
                    tm->acv, tm->prbOdd, tm->prbEven, tm->psbOdd, tm->psbEven,
                    HorVer.black);
    OSRestoreInterrupts(enabled);
}

void VIConfigurePan(u16 xOrg, u16 yOrg, u16 width, u16 height)
{
    BOOL enabled;
    VITimingInfo* tm;

    enabled = OSDisableInterrupts();
    HorVer.PanPosX = xOrg;
    HorVer.PanPosY = yOrg;
    HorVer.PanSizeX = width;
    HorVer.PanSizeY = height;
    HorVer.DispSizeY = (HorVer.nonInter == 2) ? HorVer.PanSizeY
                       : (HorVer.nonInter == 3) ? HorVer.PanSizeY
                       : (HorVer.FBMode == 0)
                           ? (u16) (HorVer.PanSizeY * 2)
                           : HorVer.PanSizeY;
    tm = HorVer.timing;
    AdjustPosition(tm->acv);
    setScalingRegs(HorVer.PanSizeX, HorVer.DispSizeX, HorVer.threeD);
    setPicConfig(HorVer.FBSizeX, HorVer.FBMode, HorVer.PanPosX,
                 HorVer.PanSizeX, &HorVer.wordPerLine, &HorVer.std,
                 &HorVer.wpl, &HorVer.xof);
    if (FBSet != 0) {
        setFbbRegs(&HorVer, &HorVer.tfbb, &HorVer.bfbb, &HorVer.rtfbb,
                   &HorVer.rbfbb);
    }
    setVerticalRegs(HorVer.AdjustedDispPosY, HorVer.DispSizeY, tm->equ,
                    tm->acv, tm->prbOdd, tm->prbEven, tm->psbOdd, tm->psbEven,
                    HorVer.black);
    OSRestoreInterrupts(enabled);
}

void VIFlush(void)
{
    BOOL enabled;
    s32 regIndex;

    enabled = OSDisableInterrupts();
    changeMode |= shdwChangeMode;
    shdwChangeMode = 0;
    shdwChanged |= changed;
    while (changed != 0) {
        regIndex = cntlzd(changed);
        shdwRegs[regIndex] = regs[regIndex];
        changed &= ~((u64) 1 << (63 - regIndex));
    }
    flushFlag = 1;
    NextBufAddr = HorVer.bufAddr;
    OSRestoreInterrupts(enabled);
}

void VISetNextFrameBuffer(void* fb)
{
    BOOL enabled;

    enabled = OSDisableInterrupts();
    HorVer.bufAddr = (u32) fb;
    FBSet = 1;
    setFbbRegs(&HorVer, &HorVer.tfbb, &HorVer.bfbb, &HorVer.rtfbb,
               &HorVer.rbfbb);
    OSRestoreInterrupts(enabled);
}

void VISetBlack(BOOL black)
{
    BOOL enabled;
    VITimingInfo* tm;

    enabled = OSDisableInterrupts();
    HorVer.black = black;
    tm = HorVer.timing;
    setVerticalRegs(HorVer.AdjustedDispPosY, HorVer.DispSizeY, tm->equ,
                    tm->acv, tm->prbOdd, tm->prbEven, tm->psbOdd, tm->psbEven,
                    HorVer.black);
    OSRestoreInterrupts(enabled);
}

u32 VIGetRetraceCount(void)
{
    return retraceCount;
}

static u32 getCurrentFieldEvenOdd(void)
{
    if (getCurrentHalfLine() < CurrTiming->nhlines) {
        return 1U;
    }
    return 0U;
}

u32 VIGetNextField(void)
{
    s32 nextField;
    BOOL enabled;
    u8 unused[4];

    enabled = OSDisableInterrupts();
    nextField = getCurrentFieldEvenOdd_i() ^ 1;
    OSRestoreInterrupts(enabled);
    return nextField ^ (HorVer.AdjustedDispPosY & 1);
}

u32 VIGetCurrentLine(void)
{
    u32 halfLine;
    VITimingInfo* tm;
    BOOL enabled;

    tm = CurrTiming;
    enabled = OSDisableInterrupts();
    halfLine = getCurrentHalfLine();
    OSRestoreInterrupts(enabled);
    if (halfLine >= tm->nhlines) {
        halfLine -= tm->nhlines;
    }
    return halfLine >> 1U;
}

u32 VIGetTvFormat(void)
{
    s32 enabled;
    s32 format;

    enabled = OSDisableInterrupts();
    switch (CurrTvMode) {
    case 3:
    case 0:
    case 6:
        format = 0;
        break;
    case 4:
    case 1:
        format = 1;
        break;
    case 5:
    case 2:
        format = CurrTvMode;
        break;
    }
    OSRestoreInterrupts(enabled);
    return format;
}

u32 VIGetDTVStatus(void)
{
    int enabled = OSDisableInterrupts();
    s32 status;
    status = __VIRegs[VI_DTV_STAT] & 3;
    OSRestoreInterrupts(enabled);
    return status & 1;
}
