/* HSD debug/report helpers (sysdolphin baselib debug.c), ported from the Melee decomp.
   KAR's revision adds a local OSSaveContext copy and a stack walker. */
#include "types.h"
#include "dolphin/os/OSError.h"
#include "dolphin/os.h"
#include "msl/ansi_files.h"
#include "sysdolphin/baselib/debug.h"
#include "dolphin/os/OSContext.h"



u8 hsd_saved_context[0x2C8]; /* OSContext */

/* .sbss is emitted in reverse declaration order */
static ReportCallback reportCallback;
static PanicCallback panicCallback;
static int logInitialized;
static __io_proc logFunc;

static asm void HSD_SaveContext(void)
{
    nofralloc
    mtspr SPRG0, r3
    lis r3, hsd_saved_context@ha
    addi r3, r3, hsd_saved_context@l
    stmw r0, 0x0(r3)
    mfspr r4, SPRG0
    stw r4, 0xc(r3)
    mfspr r4, GQR0
    stw r4, 0x1a4(r3)
    mfspr r4, GQR1
    stw r4, 0x1a8(r3)
    mfspr r4, GQR2
    stw r4, 0x1ac(r3)
    mfspr r4, GQR3
    stw r4, 0x1b0(r3)
    mfspr r4, GQR4
    stw r4, 0x1b4(r3)
    mfspr r4, GQR5
    stw r4, 0x1b8(r3)
    mfspr r4, GQR6
    stw r4, 0x1bc(r3)
    mfspr r4, GQR7
    stw r4, 0x1c0(r3)
    mfcr r4
    stw r4, 0x80(r3)
    mflr r4
    stw r4, 0x84(r3)
    mfctr r4
    stw r4, 0x88(r3)
    mfxer r4
    stw r4, 0x8c(r3)
    mfsrr0 r4
    stw r4, 0x198(r3)
    mfsrr1 r4
    stw r4, 0x19c(r3)
    lhz r4, 0x1a2(r3)
    ori r4, r4, 0x1
    sth r4, 0x1a2(r3)
    b OSFillFPUContext
}

static int report_func(__file_handle file, unsigned char* buff, size_t* count, __idle_proc idle_proc)
{
    if (reportCallback != NULL) {
        reportCallback(buff, *count);
    }
    logFunc(file, buff, count, idle_proc);
    return 0;
}

void __assert(const char* file, int line, const char* cond)
{
    OSReport("assertion \"%s\" failed", cond);
    HSD_Panic(file, line, "");
}

void HSD_Panic(const char* file, int line, const char* msg)
{
    if (panicCallback != NULL) {
        HSD_SaveContext();
        OSReport("%s in %s on line %d.\n", msg, file, line);
        panicCallback(hsd_saved_context);
    }
    OSPanic(file, line, msg);
}

ReportCallback HSD_SetReportCallback(ReportCallback cb)
{
    ReportCallback old = reportCallback;
    if (logInitialized == 0) {
        if (logFunc == NULL) {
            logFunc = __files[1].write_proc;
        }
        __files[1].write_proc = (__io_proc) report_func;
        __files[1].state.error = 0;
        logInitialized = 1;
    }
    reportCallback = cb;
    return old;
}

PanicCallback HSD_SetPanicCallback(PanicCallback cb)
{
    PanicCallback old = panicCallback;
    panicCallback = cb;
    return old;
}

u32 HSD_GetStackFrameReturnAddress(int level)
{
    int i = 0;
    u32* sp = *(u32**) OSGetStackPointer();

    while ((u32) sp != 0xFFFFFFFF) {
        if (i++ == level + 1) {
            return sp[1];
        }
        sp = (u32*) *sp;
    }
    return 0;
}
