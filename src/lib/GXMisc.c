#include "types.h"
#include "dolphin/gx/__gx.h"
#include "dolphin/os.h"
#include "dolphin/os/OSContext.h"
#include "dolphin/gx.h"
#include "dolphin/os/OSInterrupt.h"
#include "dolphin/base/PPCArch.h"
#include "dolphin/os/OSThread.h"

void GXSetMisc(int token, u32 val)
{
    switch (token) {
    case 1:
        gx->vNum = val;
        gx->vNumNot = !gx->vNum;
        gx->bpSentNot = 1;
        if (gx->vNum != 0) {
            gx->dirtyState |= 8;
        }
        break;
    case 2:
        gx->dlSaveContext = (val > 0);
        break;
    case 3:
        gx->abtWaitPECopy = (val > 0);
        break;
    case 0:
        break;
    default:
        break;
    }
}

static GXDrawSyncCallback TokenCB;
static GXDrawDoneCallback DrawDoneCB;
static u8 DrawDone;
static OSThreadQueue FinishQueue;
volatile u32 __PIRegs[] : 0xCC003000;

static inline u32 __GXReadMEMCounterU32(u32 addrHi, u32 addrLo)
{
    u32 hiOld;
    u32 lo;
    u32 hi;
    hiOld = *(volatile u16*)((u8*)__memReg + addrHi * 2);
    do {
        hi = hiOld;
        hiOld = *(volatile u16*)((u8*)__memReg + addrHi * 2);
        lo = *(volatile u16*)((u8*)__memReg + addrLo * 2);
    } while (hiOld != hi);
    return (hiOld << 16) | lo;
}

static inline void __GXAbortWait(u32 clocks)
{
    OSTime time0;
    OSTime time1;

    time0 = OSGetTime();
    do {
        time1 = OSGetTime();
    } while (time1 - time0 <= (clocks / 4));
}

static inline void __GXAbortWaitPECopyDone(void)
{
    u32 peCnt0, peCnt1;

    peCnt0 = __GXReadMEMCounterU32(0x27, 0x28);
    do {
        peCnt1 = peCnt0;
        __GXAbortWait(32);
        peCnt0 = __GXReadMEMCounterU32(0x27, 0x28);
    } while (peCnt0 != peCnt1);
}

void __GXAbort(void)
{
    if (gx->abtWaitPECopy && (void*)GXGetGPFifo() != NULL) {
        __GXAbortWaitPECopyDone();
    }
    __PIRegs[6] = 1;
    __GXAbortWait(200);
    __PIRegs[6] = 0;
    __GXAbortWait(20);
}

void GXAbortFrame(void)
{
    if (gx->abtWaitPECopy && (void*)GXGetGPFifo() != NULL) {
        __GXAbortWaitPECopyDone();
    }
    __PIRegs[6] = 1;
    __GXAbortWait(200);
    __PIRegs[6] = 0;
    __GXAbortWait(20);
    __GXCleanGPFifo();
}

void GXSetDrawDone(void)
{
    u32 reg;
    BOOL enabled;
    u32 i;

    enabled = OSDisableInterrupts();
    reg = 0x45000002;
    GX_WRITE_RAS_REG(reg);
    if (gx->dirtyState) {
        __GXSetDirtyState();
    }
    for (i = 8; i > 0; i--) {
        GX_WRITE_U32(0);
    }
    PPCSync();
    DrawDone = 0;
    OSRestoreInterrupts(enabled);
}

void GXWaitDrawDone(void)
{
    BOOL enabled;

    enabled = OSDisableInterrupts();
    while (!DrawDone) {
        OSSleepThread(&FinishQueue);
    }
    OSRestoreInterrupts(enabled);
}

void GXPixModeSync(void)
{
    GX_WRITE_RAS_REG(gx->peCtrl);
    gx->bpSentNot = 0;
}

void GXPokeAlphaMode(int func, u8 threshold)
{
    u32 reg;

    reg = (func << 8) | threshold;
    __peReg[3] = reg;
}

void GXPokeAlphaRead(int mode)
{
    u32 reg;

    reg = 0;
    SET_REG_FIELD(0x26D, reg, 2, 0, mode);
    SET_REG_FIELD(0x26E, reg, 1, 2, 1);
    __peReg[4] = reg;
}

void GXPokeAlphaUpdate(GXBool update_enable)
{
    u32 reg;

    reg = __peReg[1];
    SET_REG_FIELD(0x27A, reg, 1, 4, update_enable);
    __peReg[1] = reg;
}

void GXPokeBlendMode(int type, int src_factor, int dst_factor, int op)
{
    u32 reg;

    reg = __peReg[1];
    SET_REG_FIELD(0x28C, reg, 1, 0, (type == 1) || (type == 3));
    SET_REG_FIELD(0x28D, reg, 1, 11, (type == 3));
    SET_REG_FIELD(0x28F, reg, 1, 1, (type == 2));
    SET_REG_FIELD(0x290, reg, 4, 12, op);
    SET_REG_FIELD(0x291, reg, 3, 8, src_factor);
    SET_REG_FIELD(0x292, reg, 3, 5, dst_factor);
    SET_REG_FIELD(0x293, reg, 8, 24, 0x41);
    __peReg[1] = reg;
}

void GXPokeColorUpdate(GXBool update_enable)
{
    u32 reg;

    reg = __peReg[1];
    SET_REG_FIELD(0x2A0, reg, 1, 3, update_enable);
    __peReg[1] = reg;
}

void GXPokeDstAlpha(GXBool enable, u8 alpha)
{
    u32 reg = 0;

    SET_REG_FIELD(0x2AB, reg, 8, 0, alpha);
    SET_REG_FIELD(0x2AC, reg, 1, 8, enable);
    __peReg[2] = reg;
}

void GXPokeDither(GXBool dither)
{
    u32 reg;

    reg = __peReg[1];
    SET_REG_FIELD(0x2B8, reg, 1, 2, dither);
    __peReg[1] = reg;
}

void GXPokeZMode(GXBool compare_enable, int func, GXBool update_enable)
{
    u32 reg = 0;

    SET_REG_FIELD(0x2C3, reg, 1, 0, compare_enable);
    SET_REG_FIELD(0x2C4, reg, 3, 1, func);
    SET_REG_FIELD(0x2C5, reg, 1, 4, update_enable);
    __peReg[0] = reg;
}

GXDrawSyncCallback GXSetDrawSyncCallback(GXDrawSyncCallback cb)
{
    GXDrawSyncCallback oldcb;
    BOOL enabled;

    oldcb = TokenCB;
    enabled = OSDisableInterrupts();
    TokenCB = cb;
    OSRestoreInterrupts(enabled);
    return oldcb;
}

static void GXTokenInterruptHandler(__OSInterrupt interrupt, OSContext* context)
{
    u16 token;
    OSContext exceptionContext;
    u32 reg;

    token = __peReg[7];
    if (TokenCB != NULL) {
        OSClearContext(&exceptionContext);
        OSSetCurrentContext(&exceptionContext);
        TokenCB(token);
        OSClearContext(&exceptionContext);
        OSSetCurrentContext(context);
    }
    reg = __peReg[5];
    SET_REG_FIELD(0, reg, 1, 2, 1);
    __peReg[5] = reg;
}

GXDrawDoneCallback GXSetDrawDoneCallback(GXDrawDoneCallback cb)
{
    GXDrawDoneCallback oldcb;
    BOOL enabled;

    oldcb = DrawDoneCB;
    enabled = OSDisableInterrupts();
    DrawDoneCB = cb;
    OSRestoreInterrupts(enabled);
    return oldcb;
}

static void GXFinishInterruptHandler(__OSInterrupt interrupt, OSContext* context)
{
    OSContext exceptionContext;
    u32 reg;

    reg = __peReg[5];
    SET_REG_FIELD(0, reg, 1, 3, 1);
    __peReg[5] = reg;
    DrawDone = 1;
    if (DrawDoneCB != NULL) {
        OSClearContext(&exceptionContext);
        OSSetCurrentContext(&exceptionContext);
        DrawDoneCB();
        OSClearContext(&exceptionContext);
        OSSetCurrentContext(context);
    }
    OSWakeupThread(&FinishQueue);
}

void __GXPEInit(void)
{
    u32 reg;

    __OSSetInterruptHandler(0x12, GXTokenInterruptHandler);
    __OSSetInterruptHandler(0x13, GXFinishInterruptHandler);
    OSInitThreadQueue(&FinishQueue);
    __OSUnmaskInterrupts(0x2000);
    __OSUnmaskInterrupts(0x1000);
    reg = __peReg[5];
    SET_REG_FIELD(0, reg, 1, 2, 1);
    SET_REG_FIELD(0, reg, 1, 3, 1);
    SET_REG_FIELD(0, reg, 1, 0, 1);
    SET_REG_FIELD(0, reg, 1, 1, 1);
    __peReg[5] = reg;
}
