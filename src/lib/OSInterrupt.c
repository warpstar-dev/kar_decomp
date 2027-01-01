#include "types.h"
#include "msl/string.h"
#include "dolphin/os.h"
#include "dolphin/os/OSInterrupt.h"
#include "dolphin/os/OSContext.h"
#include "dolphin/os/OSThread.h"

asm BOOL OSDisableInterrupts(void) {
    nofralloc
    mfmsr r3
    rlwinm r4, r3, 0, 17, 15
    mtmsr r4
    rlwinm r3, r3, 17, 31, 31
    blr
}

asm BOOL OSEnableInterrupts(void) {
    nofralloc
    mfmsr r3
    ori r4, r3, 0x8000
    mtmsr r4
    rlwinm r3, r3, 17, 31, 31
    blr
}

asm BOOL OSRestoreInterrupts(register BOOL level) {
    nofralloc
    cmpwi level, 0
    mfmsr r4
    beq _disable
    ori r5, r4, 0x8000
    b _restore
_disable:
    rlwinm r5, r4, 0, 17, 15
_restore:
    mtmsr r5
    rlwinm r3, r4, 17, 31, 31
    blr
}

static __OSInterruptHandler* InterruptHandlerTable;
volatile OSTime __OSLastInterruptTime;
volatile __OSInterrupt __OSLastInterrupt;
volatile u32 __OSLastInterruptSrr0;

__OSInterruptHandler __OSSetInterruptHandler(s16 interrupt, __OSInterruptHandler handler) {
    __OSInterruptHandler oldHandler;

    oldHandler = InterruptHandlerTable[interrupt];
    InterruptHandlerTable[interrupt] = handler;
    return oldHandler;
}

__OSInterruptHandler __OSGetInterruptHandler(s16 interrupt) {
    return InterruptHandlerTable[interrupt];
}


volatile u32 __PIRegs[12] : 0xCC003000;
static void ExternalInterruptHandler(__OSException exception, OSContext* context);

void __OSInterruptInit(void) {
    InterruptHandlerTable = (void*)0x80003040;
    memset(InterruptHandlerTable, 0, 0x80);
    *(u32*)0x800000C4 = 0;
    *(u32*)0x800000C8 = 0;
    __PIRegs[1] = 0xF0;
    __OSMaskInterrupts(0xFFFFFFE0);
    __OSSetExceptionHandler(4, ExternalInterruptHandler);
}


volatile u16 __MEMRegs[64] : 0xCC004000;
volatile u16 __DSPRegs[32] : 0xCC005000;
volatile u32 __AIRegs[8] : 0xCC006C00;
volatile u32 __EXIRegs[16] : 0xCC006800;

#define OS_INTERRUPTMASK_MEM_0 0x80000000
#define OS_INTERRUPTMASK_MEM_1 0x40000000
#define OS_INTERRUPTMASK_MEM_2 0x20000000
#define OS_INTERRUPTMASK_MEM_3 0x10000000
#define OS_INTERRUPTMASK_MEM_ADDRESS 0x08000000
#define OS_INTERRUPTMASK_MEM 0xF8000000
#define OS_INTERRUPTMASK_DSP_AI 0x04000000
#define OS_INTERRUPTMASK_DSP_ARAM 0x02000000
#define OS_INTERRUPTMASK_DSP_DSP 0x01000000
#define OS_INTERRUPTMASK_DSP 0x07000000
#define OS_INTERRUPTMASK_AI_AI 0x00800000
#define OS_INTERRUPTMASK_AI 0x00800000
#define OS_INTERRUPTMASK_EXI_0_EXI 0x00400000
#define OS_INTERRUPTMASK_EXI_0_TC 0x00200000
#define OS_INTERRUPTMASK_EXI_0_EXT 0x00100000
#define OS_INTERRUPTMASK_EXI_0 0x00700000
#define OS_INTERRUPTMASK_EXI_1_EXI 0x00080000
#define OS_INTERRUPTMASK_EXI_1_TC 0x00040000
#define OS_INTERRUPTMASK_EXI_1_EXT 0x00020000
#define OS_INTERRUPTMASK_EXI_1 0x000E0000
#define OS_INTERRUPTMASK_EXI_2_EXI 0x00010000
#define OS_INTERRUPTMASK_EXI_2_TC 0x00008000
#define OS_INTERRUPTMASK_EXI_2 0x00018000
#define OS_INTERRUPTMASK_PI_CP 0x00004000
#define OS_INTERRUPTMASK_PI_PE_TOKEN 0x00002000
#define OS_INTERRUPTMASK_PI_PE_FINISH 0x00001000
#define OS_INTERRUPTMASK_PI_SI 0x00000800
#define OS_INTERRUPTMASK_PI_DI 0x00000400
#define OS_INTERRUPTMASK_PI_RSW 0x00000200
#define OS_INTERRUPTMASK_PI_ERROR 0x00000100
#define OS_INTERRUPTMASK_PI_VI 0x00000080
#define OS_INTERRUPTMASK_PI_DEBUG 0x00000040
#define OS_INTERRUPTMASK_PI_HSP 0x00000020
#define OS_INTERRUPTMASK_PI 0x00007FE0

static u32 SetInterruptMask(u32 mask, u32 current)
{
    u32 reg;

    switch (__cntlzw(mask)) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
        reg = 0;
        if (!(current & OS_INTERRUPTMASK_MEM_0)) {
            reg |= 0x1;
        }
        if (!(current & OS_INTERRUPTMASK_MEM_1)) {
            reg |= 0x2;
        }
        if (!(current & OS_INTERRUPTMASK_MEM_2)) {
            reg |= 0x4;
        }
        if (!(current & OS_INTERRUPTMASK_MEM_3)) {
            reg |= 0x8;
        }
        if (!(current & OS_INTERRUPTMASK_MEM_ADDRESS)) {
            reg |= 0x10;
        }
        __MEMRegs[0x0000000e] = (u16) reg;
        mask &= ~OS_INTERRUPTMASK_MEM;
        break;
    case 5:
    case 6:
    case 7:
        reg = __DSPRegs[0x00000005];
        reg &= ~0x1F8;
        if (!(current & OS_INTERRUPTMASK_DSP_AI)) {
            reg |= 0x10;
        }
        if (!(current & OS_INTERRUPTMASK_DSP_ARAM)) {
            reg |= 0x40;
        }
        if (!(current & OS_INTERRUPTMASK_DSP_DSP)) {
            reg |= 0x100;
        }
        __DSPRegs[0x00000005] = (u16) reg;
        mask &= ~OS_INTERRUPTMASK_DSP;
        break;
    case 8:
        reg = __AIRegs[0];
        reg &= ~0x2C;
        if (!(current & OS_INTERRUPTMASK_AI_AI)) {
            reg |= 0x4;
        }
        __AIRegs[0] = reg;
        mask &= ~OS_INTERRUPTMASK_AI;
        break;
    case 9:
    case 10:
    case 11:
        reg = __EXIRegs[0];
        reg &= ~0x2C0F;
        if (!(current & OS_INTERRUPTMASK_EXI_0_EXI)) {
            reg |= 0x1;
        }
        if (!(current & OS_INTERRUPTMASK_EXI_0_TC)) {
            reg |= 0x4;
        }
        if (!(current & OS_INTERRUPTMASK_EXI_0_EXT)) {
            reg |= 0x400;
        }
        __EXIRegs[0] = reg;
        mask &= ~OS_INTERRUPTMASK_EXI_0;
        break;
    case 12:
    case 13:
    case 14:
        reg = __EXIRegs[5];
        reg &= ~0xC0F;

        if (!(current & OS_INTERRUPTMASK_EXI_1_EXI)) {
            reg |= 0x1;
        }
        if (!(current & OS_INTERRUPTMASK_EXI_1_TC)) {
            reg |= 0x4;
        }
        if (!(current & OS_INTERRUPTMASK_EXI_1_EXT)) {
            reg |= 0x400;
        }
        __EXIRegs[5] = reg;
        mask &= ~OS_INTERRUPTMASK_EXI_1;
        break;
    case 15:
    case 16:
        reg = __EXIRegs[10];
        reg &= ~0xF;
        if (!(current & OS_INTERRUPTMASK_EXI_2_EXI)) {
            reg |= 0x1;
        }
        if (!(current & OS_INTERRUPTMASK_EXI_2_TC)) {
            reg |= 0x4;
        }

        __EXIRegs[10] = reg;
        mask &= ~OS_INTERRUPTMASK_EXI_2;
        break;
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
    case 23:
    case 24:
    case 25:
    case 26:
        reg = 0xF0;

        if (!(current & OS_INTERRUPTMASK_PI_CP)) {
            reg |= 0x800;
        }
        if (!(current & OS_INTERRUPTMASK_PI_SI)) {
            reg |= 0x8;
        }
        if (!(current & OS_INTERRUPTMASK_PI_DI)) {
            reg |= 0x4;
        }
        if (!(current & OS_INTERRUPTMASK_PI_RSW)) {
            reg |= 0x2;
        }
        if (!(current & OS_INTERRUPTMASK_PI_ERROR)) {
            reg |= 0x1;
        }
        if (!(current & OS_INTERRUPTMASK_PI_VI)) {
            reg |= 0x100;
        }
        if (!(current & OS_INTERRUPTMASK_PI_DEBUG)) {
            reg |= 0x1000;
        }
        if (!(current & OS_INTERRUPTMASK_PI_PE_TOKEN)) {
            reg |= 0x200;
        }
        if (!(current & OS_INTERRUPTMASK_PI_PE_FINISH)) {
            reg |= 0x400;
        }
        if (!(current & OS_INTERRUPTMASK_PI_HSP)) {
            reg |= 0x2000;
        }
        __PIRegs[1] = reg;
        mask &= ~OS_INTERRUPTMASK_PI;
        break;
    default:
        break;
    }
    return mask;
}


u32 __OSMaskInterrupts(u32 global) {
    BOOL enabled;
    u32 prev;
    u32 local;
    u32 mask;

    enabled = OSDisableInterrupts();
    prev = *(u32*)0x800000C4;
    local = *(u32*)0x800000C8;
    mask = ~(prev | local) & global;
    global |= prev;
    *(u32*)0x800000C4 = global;
    while (mask) {
        mask = SetInterruptMask(mask, global | local);
    }
    OSRestoreInterrupts(enabled);
    return prev;
}


u32 __OSUnmaskInterrupts(u32 global) {
    BOOL enabled;
    u32 prev;
    u32 local;
    u32 mask;

    enabled = OSDisableInterrupts();
    prev = *(u32*)0x800000C4;
    local = *(u32*)0x800000C8;
    mask = (prev | local) & global;
    global = prev & ~global;
    *(u32*)0x800000C4 = global;
    while (mask) {
        mask = SetInterruptMask(mask, global | local);
    }
    OSRestoreInterrupts(enabled);
    return prev;
}


static OSInterruptMask InterruptPrioTable[] = {
    0x00000100, 0x00000040, 0xF8000000, 0x00000200,
    0x00000080, 0x00003000, 0x00000020, 0x03FF8C00,
    0x04000000, 0x00004000, 0xFFFFFFFF, 0x00000000,
};

#define __OS_INTERRUPT_MEM_ADDRESS 4
#define OSPhysicalToCached(paddr) ((void*)((u32)(paddr) + 0x80000000))

void __OSDispatchInterrupt(u8 exception, OSContext* context)
{
    u32 intsr;
    u32 reg;
    OSInterruptMask cause;
    OSInterruptMask unmasked;
    OSInterruptMask* prio;
    __OSInterrupt interrupt;
    __OSInterruptHandler handler;

    intsr = __PIRegs[0];
    intsr &= ~0x00010000;

    if (intsr == 0 || (intsr & __PIRegs[1]) == 0) {
#if DEBUG
        __OSSpuriousInterrupts++;
#endif
        OSLoadContext(context);
    }

    cause = 0;

    if (intsr & 0x00000080) {
        reg = __MEMRegs[15];
        if (reg & 0x1) {
            cause |= OS_INTERRUPTMASK_MEM_0;
        }
        if (reg & 0x2) {
            cause |= OS_INTERRUPTMASK_MEM_1;
        }
        if (reg & 0x4) {
            cause |= OS_INTERRUPTMASK_MEM_2;
        }
        if (reg & 0x8) {
            cause |= OS_INTERRUPTMASK_MEM_3;
        }
        if (reg & 0x10) {
            cause |= OS_INTERRUPTMASK_MEM_ADDRESS;
        }
    }

    if (intsr & 0x00000040) {
        reg = __DSPRegs[5];
        if (reg & 0x8) {
            cause |= OS_INTERRUPTMASK_DSP_AI;
        }
        if (reg & 0x20) {
            cause |= OS_INTERRUPTMASK_DSP_ARAM;
        }
        if (reg & 0x80) {
            cause |= OS_INTERRUPTMASK_DSP_DSP;
        }
    }

    if (intsr & 0x00000020) {
        reg = __AIRegs[0];
        if (reg & 0x8) {
            cause |= OS_INTERRUPTMASK_AI_AI;
        }
    }

    if (intsr & 0x00000010) {
        reg = __EXIRegs[0];
        if (reg & 0x2) {
            cause |= OS_INTERRUPTMASK_EXI_0_EXI;
        }
        if (reg & 0x8) {
            cause |= OS_INTERRUPTMASK_EXI_0_TC;
        }
        if (reg & 0x800) {
            cause |= OS_INTERRUPTMASK_EXI_0_EXT;
        }
        reg = __EXIRegs[5];
        if (reg & 0x2) {
            cause |= OS_INTERRUPTMASK_EXI_1_EXI;
        }
        if (reg & 0x8) {
            cause |= OS_INTERRUPTMASK_EXI_1_TC;
        }
        if (reg & 0x800) {
            cause |= OS_INTERRUPTMASK_EXI_1_EXT;
        }
        reg = __EXIRegs[10];
        if (reg & 0x2) {
            cause |= OS_INTERRUPTMASK_EXI_2_EXI;
        }
        if (reg & 0x8) {
            cause |= OS_INTERRUPTMASK_EXI_2_TC;
        }
    }

    if (intsr & 0x00002000) {
        cause |= OS_INTERRUPTMASK_PI_HSP;
    }
    if (intsr & 0x00001000) {
        cause |= OS_INTERRUPTMASK_PI_DEBUG;
    }
    if (intsr & 0x00000400) {
        cause |= OS_INTERRUPTMASK_PI_PE_FINISH;
    }
    if (intsr & 0x00000200) {
        cause |= OS_INTERRUPTMASK_PI_PE_TOKEN;
    }
    if (intsr & 0x00000100) {
        cause |= OS_INTERRUPTMASK_PI_VI;
    }
    if (intsr & 0x00000008) {
        cause |= OS_INTERRUPTMASK_PI_SI;
    }
    if (intsr & 0x00000004) {
        cause |= OS_INTERRUPTMASK_PI_DI;
    }
    if (intsr & 0x00000002) {
        cause |= OS_INTERRUPTMASK_PI_RSW;
    }
    if (intsr & 0x00000800) {
        cause |= OS_INTERRUPTMASK_PI_CP;
    }
    if (intsr & 0x00000001) {
        cause |= OS_INTERRUPTMASK_PI_ERROR;
    }

#if DEBUG
    if (cause & OS_INTERRUPTMASK_PI_ERROR) {
        OSReport("PI ERROR\n");
        OSDumpContext(context);
        OSReport("\nPIESR = 0x%08x                  PIEAR  = 0x%08x\n",
                 __PIRegs[7], __PIRegs[8]);
        __PIRegs[0] = 1;
        OSReport("PI Error = %s\n", __OSPIErrors[__PIRegs[7]]);
        OSReport("Offending address = 0x%x (from PIEAR)\n", __PIRegs[8]);
    }
#endif

    unmasked = cause & ~(*(OSInterruptMask*) OSPhysicalToCached(0x00C4) |
                         *(OSInterruptMask*) OSPhysicalToCached(0x00C8));
    if (unmasked) {
        for (prio = InterruptPrioTable;; ++prio) {
            if (unmasked & *prio) {
                interrupt = (__OSInterrupt) __cntlzw(unmasked & *prio);
                break;
            }
        }

        handler = __OSGetInterruptHandler(interrupt);
        if (handler) {
            if (__OS_INTERRUPT_MEM_ADDRESS < interrupt) {
                __OSLastInterrupt = interrupt;
                __OSLastInterruptTime = OSGetTime();
                __OSLastInterruptSrr0 = context->srr0;
            }

            OSDisableScheduler();
            handler(interrupt, context);
            OSEnableScheduler();
            __OSReschedule();
            OSLoadContext(context);
        }
    }

#if DEBUG
    OSReport("Unhandled Interrupt(s): cause %08x  intsr %08x\n", cause, intsr);
    while (cause) {
        interrupt = __cntlzw(cause);
        cause &= ~(1 << (0x1F - __cntlzw(cause)));
        OSReport("    %s\n", __OSInterruptNames[interrupt]);
    }
#endif

    OSLoadContext(context);
}


static asm void ExternalInterruptHandler(register __OSException exception, register OSContext* context) {
    nofralloc
    stw r0, 0x0(context)
    stw r1, 0x4(context)
    stw r2, 0x8(context)
    stmw r6, 0x18(context)
    mfspr r0, 913
    stw r0, 0x1a8(context)
    mfspr r0, 914
    stw r0, 0x1ac(context)
    mfspr r0, 915
    stw r0, 0x1b0(context)
    mfspr r0, 916
    stw r0, 0x1b4(context)
    mfspr r0, 917
    stw r0, 0x1b8(context)
    mfspr r0, 918
    stw r0, 0x1bc(context)
    mfspr r0, 919
    stw r0, 0x1c0(context)
    stwu r1, -0x8(r1)
    b __OSDispatchInterrupt
}
