/* the .data / .sdata strings and __OSExceptionLocations are written out; OSInit / OSExceptionInit load the pool base as
 * section symbol ...data.0 where the target names String_DolphinSDKBuildDate_804FA3F0 (same address, addend 0) and the
 * .sdata formats as @N. */
#include "types.h"
#include "dolphin/os.h"
#include "dolphin/dvd.h"
#include "dolphin/os/OSInterrupt.h"
#include "dolphin/os/OSError.h"
#include "msl/string.h"
#include "dolphin/base/PPCArch.h"
#include "dolphin/db.h"
#include "dolphin/dvd.h"
#include "dolphin/exi.h"
#include "dolphin/os.h"
#include "dolphin/si.h"
#include "dolphin/os/OSBootInfo.h"

static OSBootInfo* BootInfo;
static u32* BI2DebugFlag;
static u32 BI2DebugFlagHolder;
__declspec(weak) BOOL __OSIsGcam = FALSE;
static f64 ZeroF;
static f32 ZeroPS[2];
static BOOL AreWeInitialized;
static __OSExceptionHandler* OSExceptionTable;
static void* __OSSavedRegionEnd;
static void* __OSSavedRegionStart;

OSTime __OSStartTime;
BOOL __OSInIPL;

asm void __OSFPRInit(void) {
    nofralloc
    mfmsr r3
    ori r3, r3, 0x2000
    mtmsr r3
    mfspr r3, 920
    extrwi. r3, r3, 1, 2
    beq L_a0
    lis r3, ZeroPS@ha
    addi r3, r3, ZeroPS@l
    psq_l f0, 0x0(r3), 0, 0
    ps_mr f1, f0
    ps_mr f2, f0
    ps_mr f3, f0
    ps_mr f4, f0
    ps_mr f5, f0
    ps_mr f6, f0
    ps_mr f7, f0
    ps_mr f8, f0
    ps_mr f9, f0
    ps_mr f10, f0
    ps_mr f11, f0
    ps_mr f12, f0
    ps_mr f13, f0
    ps_mr f14, f0
    ps_mr f15, f0
    ps_mr f16, f0
    ps_mr f17, f0
    ps_mr f18, f0
    ps_mr f19, f0
    ps_mr f20, f0
    ps_mr f21, f0
    ps_mr f22, f0
    ps_mr f23, f0
    ps_mr f24, f0
    ps_mr f25, f0
    ps_mr f26, f0
    ps_mr f27, f0
    ps_mr f28, f0
    ps_mr f29, f0
    ps_mr f30, f0
    ps_mr f31, f0
L_a0:
    lfd f0, ZeroF
    fmr f1, f0
    fmr f2, f0
    fmr f3, f0
    fmr f4, f0
    fmr f5, f0
    fmr f6, f0
    fmr f7, f0
    fmr f8, f0
    fmr f9, f0
    fmr f10, f0
    fmr f11, f0
    fmr f12, f0
    fmr f13, f0
    fmr f14, f0
    fmr f15, f0
    fmr f16, f0
    fmr f17, f0
    fmr f18, f0
    fmr f19, f0
    fmr f20, f0
    fmr f21, f0
    fmr f22, f0
    fmr f23, f0
    fmr f24, f0
    fmr f25, f0
    fmr f26, f0
    fmr f27, f0
    fmr f28, f0
    fmr f29, f0
    fmr f30, f0
    fmr f31, f0
    mtfsf 255, f0
    blr
}


#include "dolphin/trk.h"
#include "dolphin/pad.h"

u32 OSGetConsoleType(void) {
    if (BootInfo == NULL || BootInfo->consoleType == 0) {
        return 0x10000002;
    }
    return BootInfo->consoleType;
}

void* BOOT_REGION_START : 0x812FDFF0;

void* BOOT_REGION_END : 0x812FDFEC;

static void ClearArena(void) {

    if (OSGetResetCode() != 0x80000000) {
        __OSSavedRegionStart = NULL;
        __OSSavedRegionEnd = NULL;
        memset(OSGetArenaLo(), 0, (u32)OSGetArenaHi() - (u32)OSGetArenaLo());
        return;
    }
    {
        __OSSavedRegionStart = BOOT_REGION_START;
        __OSSavedRegionEnd = BOOT_REGION_END;
        if (__OSSavedRegionStart == NULL) {
            memset(OSGetArenaLo(), 0, (u32)OSGetArenaHi() - (u32)OSGetArenaLo());
            return;
        }
    }
    if (0) {
        memset(OSGetArenaLo(), 0, (u32)OSGetArenaHi() - (u32)OSGetArenaLo());
        return;
    }
    if ((u32)OSGetArenaLo() < (u32)__OSSavedRegionStart) {
        if ((u32)OSGetArenaHi() <= (u32)__OSSavedRegionStart) {
            memset(OSGetArenaLo(), 0, (u32)OSGetArenaHi() - (u32)OSGetArenaLo());
            return;
        }
        memset(OSGetArenaLo(), 0, (u32)__OSSavedRegionStart - (u32)OSGetArenaLo());
        if ((u32)OSGetArenaHi() > (u32)__OSSavedRegionEnd) {
            memset(__OSSavedRegionEnd, 0, (u32)OSGetArenaHi() - (u32)__OSSavedRegionEnd);
        }
    }
}

static DVDDriveInfo DriveInfo __attribute__((aligned(32)));
static DVDCommandBlock DriveBlock;

u16 __OSDeviceCode : 0x800030E6;

static void InquiryCallback(s32 result, DVDCommandBlock* block) {
    switch (block->state) {
    case 0:
        __OSDeviceCode = (u16)(0x8000 | DriveInfo.deviceCode);
        break;
    default:
        __OSDeviceCode = 1;
        break;
    }
}

extern u8 __ArenaLo[];

extern u8 __ArenaHi[];

extern char _stack_addr[];

const char* __OSVersion = "<< Dolphin SDK - OS\trelease build: Mar 17 2003 04:20:41 (0x2301) >>";

void OSInit(void) {
    u32 consoleType;
    u32 bi2StartAddr;

    if (AreWeInitialized == 0) {
        AreWeInitialized = 1;
        __OSStartTime = __OSGetSystemTime();
        (s32)OSDisableInterrupts();
        PPCMtmmcr0(0);
        PPCMtmmcr1(0);
        PPCMtpmc1(0);
        PPCMtpmc2(0);
        PPCMtpmc3(0);
        PPCMtpmc4(0);
        PPCDisableSpeculation();
        PPCSetFpNonIEEEMode();

        BI2DebugFlag = NULL;
        BootInfo = (OSBootInfo*)0x80000000;
        __DVDLongFileNameFlag = 0;

        bi2StartAddr = *(u32*)0x800000F4;
        if (bi2StartAddr) {
            BI2DebugFlag = (u32*)((char*)bi2StartAddr + 0xC);
            __PADSpec = ((u32*)bi2StartAddr)[9];
            *(u8*)0x800030E8 = *BI2DebugFlag;
            *(u8*)0x800030E9 = __PADSpec;
        } else if (((OSBootInfo*)0x80000000)->arenaHi) {
            BI2DebugFlagHolder = *(u8*)0x800030E8;
            BI2DebugFlag = &BI2DebugFlagHolder;
            __PADSpec = *(u8*)0x800030E9;
        }

        __DVDLongFileNameFlag = 1;

        OSSetArenaLo((BootInfo->arenaLo == NULL) ? __ArenaLo : BootInfo->arenaLo);
        if (BootInfo->arenaLo == NULL && BI2DebugFlag != NULL && *BI2DebugFlag < 2) {
            OSSetArenaLo((void*)(((u32)_stack_addr + 0x1F) & ~0x1F));
        }
        OSSetArenaHi((BootInfo->arenaHi == NULL) ? __ArenaHi : BootInfo->arenaHi);

        OSExceptionInit();
        __OSInitSystemCall();
        OSInitAlarm();
        __OSModuleInit();
        __OSInterruptInit();
        __OSSetInterruptHandler(0x16, __OSResetSWInterruptHandler);
        __OSContextInit();
        __OSCacheInit();
        EXIInit();
        SIInit();
        __OSInitSram();
        __OSThreadInit();
        __OSInitAudioSystem();
        PPCMthid2(PPCMfhid2() & ~0x40000000);
        if (!__OSInIPL) {
            __OSInitMemoryProtection();
        }

        OSReport("\nDolphin OS\n");
        OSReport("Kernel built : %s %s\n", "Mar 17 2003", "04:20:41");
        OSReport("Console Type : ");

        consoleType = OSGetConsoleType();

        switch (consoleType & 0xF0000000) {
        case 0:
            OSReport("Retail %d\n", consoleType);
            break;
        case 0x10000000:
        case 0x20000000:
            switch (consoleType & 0x0FFFFFFF) {
            case 0x10000000:
                OSReport("Mac Emulator\n");
                break;
            case 0x10000001:
                OSReport("PC Emulator\n");
                break;
            case 0x10000002:
                OSReport("EPPC Arthur\n");
                break;
            case 0x10000003:
                OSReport("EPPC Minnow\n");
                break;
            default:
                OSReport("Development HW%d (%08x)\n", (consoleType & 0x0FFFFFFF) - 3, consoleType);
                break;
            }
            break;
        default:
            OSReport("%08x\n", consoleType);
            break;
        }

        OSReport("Memory %d MB\n", BootInfo->memorySize >> 20);
        OSReport("Arena : 0x%x - 0x%x\n", OSGetArenaLo(), OSGetArenaHi());
        OSRegisterVersion(__OSVersion);

        if (BI2DebugFlag != NULL && *BI2DebugFlag >= 2) {
            EnableMetroTRKInterrupts();
        }

        ClearArena();
        (s32)OSEnableInterrupts();

        if (!__OSInIPL) {
            DVDInit();
            if (__OSIsGcam) {
                __OSDeviceCode = 0x9000;
                return;
            }
            DCInvalidateRange(&DriveInfo, sizeof(DVDDriveInfo));
            DVDInquiryAsync(&DriveBlock, &DriveInfo, InquiryCallback);
        }
    }
}

void __OSEVStart_OSExceptionVector(void);

void __OSEVEnd(void);

void __OSEVSetNumber(void);

void __DBVECTOR(void);

void __OSDBINTSTART___OSDBIntegrator(void);

void __OSDBINTEND(void);

void __OSDBJUMPEND___OSSetExceptionHandler(void);

#define __OSDBINTSTART __OSDBINTSTART___OSDBIntegrator

#define __OSDBJUMPSTART __OSDBINTEND

#define __OSDBJUMPEND __OSDBJUMPEND___OSSetExceptionHandler

static u32 __OSExceptionLocations[] = {
    0x00000100, 0x00000200, 0x00000300, 0x00000400, 0x00000500, 0x00000600, 0x00000700, 0x00000800,
    0x00000900, 0x00000C00, 0x00000D00, 0x00000F00, 0x00001300, 0x00001400, 0x00001700,
};

#define NOP 0x60000000

void OSExceptionInit(void) {
    u8 exception;
    void* destAddr;
    u32* opCodeAddr;
    u32 oldOpCode;
    u8* handlerStart;
    u32 handlerSize;

    opCodeAddr = (u32*)__OSEVSetNumber;
    oldOpCode = *opCodeAddr;
    handlerStart = (u8*)__OSEVStart_OSExceptionVector;
    handlerSize = (u32)((u8*)__OSEVEnd - (u8*)__OSEVStart_OSExceptionVector);

    destAddr = (void*)0x80000060;
    if (*(u32*)destAddr == 0) {
        DBPrintf("Installing OSDBIntegrator\n");
        memcpy(destAddr, (void*)__OSDBINTSTART, (u32)__OSDBINTEND - (u32)__OSDBINTSTART);
        DCFlushRangeNoSync(destAddr, (u32)__OSDBINTEND - (u32)__OSDBINTSTART);
        __sync();
        ICInvalidateRange(destAddr, (u32)__OSDBINTEND - (u32)__OSDBINTSTART);
    }

    for (exception = 0; exception < 15; exception++) {
        if (BI2DebugFlag && (*BI2DebugFlag >= 2) && __DBIsExceptionMarked(exception)) {
            DBPrintf(">>> OSINIT: exception %d commandeered by TRK\n", exception);
            continue;
        }

        *opCodeAddr = oldOpCode | exception;

        if (__DBIsExceptionMarked(exception)) {
            DBPrintf(">>> OSINIT: exception %d vectored to debugger\n", exception);
            memcpy((void*)__DBVECTOR, (void*)__OSDBJUMPSTART, (u32)__OSDBJUMPEND - (u32)__OSDBJUMPSTART);
        } else {
            u32* ops = (u32*)__DBVECTOR;
            int cb;

            for (cb = 0; cb < (u32)__OSDBJUMPEND - (u32)__OSDBJUMPSTART; cb += sizeof(u32)) {
                *ops++ = NOP;
            }
        }

        destAddr = (void*)(__OSExceptionLocations[exception] + 0x80000000);
        memcpy(destAddr, handlerStart, handlerSize);
        DCFlushRangeNoSync(destAddr, handlerSize);
        __sync();
        ICInvalidateRange(destAddr, handlerSize);
    }

    OSExceptionTable = (void*)0x80003000;

    for (exception = 0; exception < 15; exception++) {
        __OSSetExceptionHandler(exception, (__OSExceptionHandler)OSDefaultExceptionHandler);
    }

    *opCodeAddr = oldOpCode;

    DBPrintf("Exceptions initialized...\n");
}

#include "types.h"

static asm void __OSDBIntegrator(void) {
    nofralloc
entry __OSDBINTSTART___OSDBIntegrator
    li r5, 0x40
    mflr r3
    stw r3, 0xC(r5)
    lwz r3, 0x8(r5)
    oris r3, r3, 0x8000
    mtlr r3
    li r3, 0x30
    mtmsr r3
    blr
entry __OSDBINTEND
}

#include "types.h"

static asm void __OSDBJump(void) {
    nofralloc
    bla 0x60
entry __OSDBJUMPEND___OSSetExceptionHandler
}

#include "types.h"

__OSExceptionHandler __OSSetExceptionHandler(u8 exception, __OSExceptionHandler handler) {
    __OSExceptionHandler oldHandler;
    oldHandler = OSExceptionTable[exception];
    OSExceptionTable[exception] = handler;
    return oldHandler;
}

__OSExceptionHandler __OSGetExceptionHandler(u8 exception) {
    return OSExceptionTable[exception];
}

static asm void OSExceptionVector(void) {
    nofralloc
entry __OSEVStart_OSExceptionVector
    mtsprg 0, r4
    lwz r4, 0xc0(r0)
    stw r3, 0xc(r4)
    mfsprg r3, 0
    stw r3, 0x10(r4)
    stw r5, 0x14(r4)
    lhz r3, 0x1a2(r4)
    ori r3, r3, 0x2
    sth r3, 0x1a2(r4)
    mfcr r3
    stw r3, 0x80(r4)
    mflr r3
    stw r3, 0x84(r4)
    mfctr r3
    stw r3, 0x88(r4)
    mfxer r3
    stw r3, 0x8c(r4)
    mfsrr0 r3
    stw r3, 0x198(r4)
    mfsrr1 r3
    stw r3, 0x19c(r4)
    mr r5, r3
entry __DBVECTOR
    nop
    mfmsr r3
    ori r3, r3, 0x30
    mtsrr1 r3
entry __OSEVSetNumber
    li r3, 0x0
    lwz r4, 0xd4(r0)
    rlwinm. r5, r5, 0, 30, 30
    bne L_88
    lis r5, OSDefaultExceptionHandler@ha
    addi r5, r5, OSDefaultExceptionHandler@l
    mtsrr0 r5
    rfi
L_88:
    clrlslwi r5, r3, 24, 2
    lwz r5, 0x3000(r5)
    mtsrr0 r5
    rfi
entry __OSEVEnd
    nop
}

asm void OSDefaultExceptionHandler(register u8 exception, register OSContext* context) {
    nofralloc
    stw r0, 0x0(r4)
    stw r1, 0x4(r4)
    stw r2, 0x8(r4)
    stmw r6, 0x18(r4)
    mfspr r0, 913
    stw r0, 0x1a8(r4)
    mfspr r0, 914
    stw r0, 0x1ac(r4)
    mfspr r0, 915
    stw r0, 0x1b0(r4)
    mfspr r0, 916
    stw r0, 0x1b4(r4)
    mfspr r0, 917
    stw r0, 0x1b8(r4)
    mfspr r0, 918
    stw r0, 0x1bc(r4)
    mfspr r0, 919
    stw r0, 0x1c0(r4)
    mfdsisr r5
    mfdar r6
    stwu r1, -0x8(r1)
    b __OSUnhandledException
}

void __OSPSInit(void) {
    PPCMthid2(PPCMfhid2() | 0x80000000 | 0x20000000);
    ICFlashInvalidate();
    __sync();
    asm {
        li r3, 0
        mtspr 912, r3
        mtspr 913, r3
        mtspr 914, r3
        mtspr 915, r3
        mtspr 916, r3
        mtspr 917, r3
        mtspr 918, r3
        mtspr 919, r3
    }
}

volatile u32 __DIRegs[16] : 0xCC006000;

u32 __OSGetDIConfig(void) {
    return __DIRegs[9] & 0xFF;
}

void OSRegisterVersion(const char* id) {
    OSReport("%s\n", id);
}
