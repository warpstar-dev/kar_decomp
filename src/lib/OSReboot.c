#include "types.h"
#include "dolphin/os.h"
#include "dolphin/dvd.h"
#include "dolphin/os/OSContext.h"
#include "dolphin/os/OSInterrupt.h"
#include "dolphin/ai.h"
#include "dolphin/dvd.h"

typedef struct ApploaderHeader {
    char date[16];
    u32 entry;
    u32 size;
    u32 rebootSize;
    u32 reserved2;
} ApploaderHeader;

static void* SaveStart;
static void* SaveEnd;
static volatile BOOL Prepared;
static ApploaderHeader Header __attribute__((aligned(32)));

u32 OS_RESET_CODE : 0x800030F0;
u8 OS_REBOOT_BOOL : 0x800030E2;
u32 UNK_817FFFF8 : 0x817FFFF8;
u32 UNK_817FFFFC : 0x817FFFFC;
void* BOOT_REGION_START : 0x812FDFF0;
void* BOOT_REGION_END : 0x812FDFEC;
u32 __OSBusClock : 0x800000F8;

#define OS_BOOTROM_ADDR ((void*)0x81300000)
#define OS_TIMER_CLOCK (__OSBusClock / 4)
#define OSSecondsToTicks(sec) ((sec) * OS_TIMER_CLOCK)

#define IsStreamEnabled() (DVDGetCurrentDiskID()->streaming ? TRUE : FALSE)

#define CheckTimeout(start)                                                    \
    if (!DVDCheckDisk() || OSGetTime() - start > OSSecondsToTicks(1)) {     \
        __OSDoHotReset(UNK_817FFFFC);                                       \
    }

#define WaitPrepared()                                                         \
    {                                                                          \
        OSTime start = OSGetTime();                                            \
        while (Prepared != TRUE) {                                             \
            CheckTimeout(start);                                               \
        }                                                                      \
    }

#define WaitBlock(block)                                                       \
    {                                                                          \
        OSTime start = OSGetTime();                                            \
        while (DVDGetCommandBlockStatus(block)) {                           \
            CheckTimeout(start);                                               \
        }                                                                      \
    }

#define ReadApploader(dvdCmd, addr, offset, numBytes)                          \
    DVDReadAbsAsyncPrio(dvdCmd, addr, numBytes, offset + 0x2440, NULL, 0); \
    WaitBlock(dvdCmd);

static asm void Run(register void* addr) {
    nofralloc
    sync
    isync
    mtlr addr
    blr
}

static void Callback(s32 result, DVDCommandBlock* block) {
    Prepared = TRUE;
}

void __OSReboot(u32 resetCode, u32 bootDol) {
    OSContext exceptionContext;
    DVDCommandBlock dvdCmd;
    DVDCommandBlock dvdCmd2;
    DVDCommandBlock dvdCmd3;
    u32 numBytes;
    u32 offset;

    OSDisableInterrupts();
    UNK_817FFFFC = 0;
    UNK_817FFFF8 = 0;
    OS_REBOOT_BOOL = TRUE;
    BOOT_REGION_START = SaveStart;
    BOOT_REGION_END = SaveEnd;
    OSClearContext(&exceptionContext);
    OSSetCurrentContext(&exceptionContext);
    DVDInit();
    DVDSetAutoInvalidation(TRUE);
    DVDResume();
    Prepared = FALSE;
    __DVDPrepareResetAsync(Callback);
    __OSMaskInterrupts(0xFFFFFFE0);
    __OSUnmaskInterrupts(0x400);
    OSEnableInterrupts();

    WaitPrepared();

    if (!__OSIsGcam && IsStreamEnabled()) {
        AISetStreamVolLeft(0);
        AISetStreamVolRight(0);
        DVDCancelStreamAsync(&dvdCmd, NULL);
        WaitBlock(&dvdCmd);
        AISetStreamPlayState(0);
    }

    offset = 0;
    numBytes = 32;
    ReadApploader(&dvdCmd2, &Header, offset, numBytes);

    offset = Header.size + 0x20;
    numBytes = (Header.rebootSize + 0x1F) & ~0x1F;
    ReadApploader(&dvdCmd3, OS_BOOTROM_ADDR, offset, numBytes);

    ICInvalidateRange(OS_BOOTROM_ADDR, numBytes);
    OSDisableInterrupts();
    ICFlashInvalidate();
    Run(OS_BOOTROM_ADDR);
}
