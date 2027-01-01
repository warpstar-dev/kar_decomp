#include "types.h"
#include "dolphin/os.h"
#include "dolphin/dvd.h"
#include "dolphin/os/OSInterrupt.h"
#include "dolphin/os/OSError.h"
#include "dolphin/os/OSThread.h"
#include "dolphin/dvd.h"
#include "dolphin/os/OSBootInfo.h"
#include "msl/string.h"



#define OS_BUS_CLOCK (*(u32*)0x800000F8)
#define OS_TIMER_CLOCK (OS_BUS_CLOCK / 4)
#define OSSecondsToTicks(sec) ((sec) * OS_TIMER_CLOCK)
#define OSMillisecondsToTicks(msec) ((msec) * (OS_TIMER_CLOCK / 1000))
#define OSMicrosecondsToTicks(usec) (((usec) * (OS_TIMER_CLOCK / 125000)) / 8)

volatile u32 __DIRegs[16] : 0xCC006000;
volatile u32 __PIRegs[16] : 0xCC003000;



#define OSPhysicalToCached(paddr) ((void*) ((u32)(paddr) + 0x80000000))



static DVDBB2 BB2 __attribute__((aligned(32)));
static DVDDiskID CurrDiskID __attribute__((aligned(32)));
static DVDCommandBlock DummyCommandBlock;
static OSAlarm ResetAlarm;

char* __DVDVersion = "<< Dolphin SDK - DVD\trelease build: Oct 29 2002 09:56:49 (0x2301) >>";
static BOOL autoInvalidation = TRUE;
static void (*checkOptionalCommand)(DVDCommandBlock* block, DVDLowCallback cb) = defaultOptionalCommandChecker;

static DVDCommandBlock* executing;
static DVDDiskID* IDShouldBe;
static OSBootInfo* bootInfo;
static volatile BOOL PauseFlag;
static volatile BOOL PausingFlag;
static BOOL AutoFinishing;
static volatile BOOL FatalErrorFlag;
static volatile u32 CurrCommand;
static volatile u32 Canceling;
static DVDCBCallback CancelCallback;
static volatile u32 ResumeFromHere;
static volatile u32 CancelLastError;
static u32 LastError;
static volatile s32 NumInternalRetry;
static BOOL ResetRequired;
static BOOL FirstTimeInBootrom;
static BOOL DVDInitialized;
static void (*LastState)(DVDCommandBlock*);

static void cbForStateError(u32 intType);
static void cbForStateMotorStopped(u32 intType);
static void stateReady(void);
static void stateBusy(DVDCommandBlock* block);

/*ENDDATA*/

void DVDInit(void)
{
    if (DVDInitialized) {
        return;
    }
    OSRegisterVersion(__DVDVersion);
    DVDInitialized = TRUE;
    __DVDFSInit();
    __DVDClearWaitingQueue();
    __DVDInitWA();
    bootInfo = (OSBootInfo*) OSPhysicalToCached(0);
    IDShouldBe = &bootInfo->DVDDiskID;
    __OSSetInterruptHandler(0x15, __DVDInterruptHandler);
    __OSUnmaskInterrupts(0x400);
    OSInitThreadQueue(&__DVDThreadQueue);
    __DIRegs[0] = 0x2A;
    __DIRegs[1] = 0;
    if (bootInfo->magic == 0xE5207C22) {
        OSReport("load fst\n");
        __fstLoad();
    } else if (bootInfo->magic != 0x0D15EA5E) {
        FirstTimeInBootrom = TRUE;
    }
}

static inline void stateReadingFST_inline(void)
{
    LastState = (void (*)(DVDCommandBlock*)) stateReadingFST;
    if (bootInfo->FSTMaxLength < BB2.FSTLength) {
        OSPanic("dvd.c", 0x287, "DVDChangeDisk(): FST in the new disc is too big.   ");
    }
    DVDLowRead(bootInfo->FSTLocation, (BB2.FSTLength + 0x1F) & 0xFFFFFFE0,
               BB2.FSTPosition, cbForStateReadingFST);
}

void stateReadingFST(void)
{
    stateReadingFST_inline();
}

void cbForStateReadingFST(u32 intType)
{
    DVDCommandBlock* finished;

    if (intType == 16) {
        executing->state = -1;
        stateTimeout();
        return;
    }

    if (intType & 1) {
        NumInternalRetry = 0;
        __DVDFSInit();
        finished = executing;
        executing = &DummyCommandBlock;
        finished->state = 0;
        if (finished->callback) {
            finished->callback(0, finished);
        }
        stateReady();
        return;
    }
    stateGettingError();
}

static inline void stateError(u32 code)
{
    __DVDStoreErrorCode(code);
    DVDLowStopMotor(cbForStateError);
}

static void cbForStateError(u32 intType)
{
    DVDCommandBlock* finished;

    if (intType == 16) {
        executing->state = -1;
        stateTimeout();
        return;
    }

    __DVDPrintFatalMessage();
    finished = executing;
    FatalErrorFlag = TRUE;
    executing = &DummyCommandBlock;

    if (finished->callback != NULL) {
        finished->callback(-1, finished);
    }

    if (Canceling) {
        Canceling = FALSE;
        if (CancelCallback != NULL) {
            CancelCallback(0, finished);
        }
    }

    stateReady();
}

void stateTimeout(void)
{
    __DVDStoreErrorCode(0x1234568);
    DVDReset();
    cbForStateError(0);
}

void stateGettingError(void)
{
    DVDLowRequestError(cbForStateGettingError);
}

static u32 CategorizeError(u32 error)
{
    if (error == 0x20400) {
        LastError = error;
        return 1;
    }
    error &= 0x00FFFFFF;
    if ((error == 0x62800) || (error == 0x23A00) || (error == 0xB5A01)) {
        return 0;
    }
    NumInternalRetry += 1;
    if (NumInternalRetry == 2) {
        if (error == LastError) {
            LastError = error;
            return 1;
        }
        LastError = error;
        return 2;
    }

    LastError = error;

    if (error == 0x31100 || executing->command == 5) {
        return 2;
    }
    return 3;
}

static inline BOOL cancel_inline(int resume)
{
    if (Canceling) {
        DVDCommandBlock* finished = executing;
        ResumeFromHere = resume;
        Canceling = 0;
        executing = &DummyCommandBlock;
        finished->state = 10;
        if (finished->callback) {
            finished->callback(-3, finished);
        }
        if (CancelCallback) {
            CancelCallback(0, finished);
        }
        stateReady();
        return TRUE;
    }
    return FALSE;
}

static void stateCoverClosed(void);
static void stateMotorStopped(void);
void cbForStateGettingError(u32 intType)
{
    u32 error;
    u32 error_hi;
    int resume_from;
    u32 errorCategory;

    if (intType == 0x10) {
        executing->state = -1;
        stateTimeout();
        return;
    }

    if (intType & 2) {
        executing->state = -1;
        stateError(0x1234567);
        return;
    }

    error = __DIRegs[8];
    error_hi = error & 0xFF000000;

    errorCategory = CategorizeError(error);

    if (errorCategory == 1) {
        executing->state = -1;
        stateError(error);
        return;
    }

    if (errorCategory - 2 <= 1) {
        resume_from = 0;
    } else if (error_hi == 0x1000000) {
        resume_from = 4;
    } else if (error_hi == 0x2000000) {
        resume_from = 6;
    } else if (error_hi == 0x3000000) {
        resume_from = 3;
    } else {
        resume_from = 5;
    }

    if (cancel_inline(resume_from)) {
        return;
    }

    if (errorCategory == 2) {
        __DVDStoreErrorCode(error);
        stateGoToRetry();
        return;
    } else if (errorCategory == 3) {
        if ((error & 0xFFFFFF) == 0x31100) {
            DVDLowSeek(executing->offset, cbForUnrecoveredError);
        } else {
            LastState(executing);
        }
        return;
    } else {
        if (error_hi == 0x1000000) {
            executing->state = 5;
            stateMotorStopped();
            return;
        } else if (error_hi == 0x2000000) {
            executing->state = 3;
            stateCoverClosed();
            return;
        } else if (error_hi == 0x3000000) {
            executing->state = 4;
            stateMotorStopped();
            return;
        }
        executing->state = -1;
        stateError(0x1234567);
        return;
    }
}

void cbForUnrecoveredError(u32 intType)
{
    if (intType == 0x10) {
        executing->state = -1;
        stateTimeout();
        return;
    }
    if (intType & 1) {
        stateGoToRetry();
        return;
    }
    DVDLowRequestError(cbForUnrecoveredErrorRetry);
}

void cbForUnrecoveredErrorRetry(u32 intType)
{
    if (intType == 0x10) {
        executing->state = -1;
        stateTimeout();
        return;
    }
    executing->state = -1;
    if (intType & 2) {
        stateError(0x1234567);
        return;
    }
    stateError(__DIRegs[8]);
}

void stateGoToRetry(void)
{
    DVDLowStopMotor(cbForStateGoToRetry);
}

void cbForStateGoToRetry(u32 intType)
{
    if (intType == 0x10) {
        executing->state = -1;
        stateTimeout();
        return;
    } else if (intType & 2) {
        executing->state = -1;
        stateError(0x1234567);
        return;
    }
    NumInternalRetry = 0;
    if ((CurrCommand == 4) || (CurrCommand == 5) || (CurrCommand == 13) ||
        (CurrCommand == 15))
    {
        ResetRequired = TRUE;
    }

    if (!cancel_inline(2)) {
        executing->state = 11;
        stateMotorStopped();
    }
}

static void stateCheckID(void)
{
    switch (CurrCommand) {
    case 3:
        if (DVDCompareDiskID(&CurrDiskID, executing->id)) {
            memcpy(IDShouldBe, &CurrDiskID, sizeof(DVDDiskID));
            executing->state = 1;
            DCInvalidateRange(&BB2, sizeof(DVDBB2));
            LastState = stateCheckID2a;
            stateCheckID2a(executing);
            return;
        } else {
            DVDLowStopMotor(cbForStateCheckID1);
            return;
        }
        break;
    default:
        if (memcmp(&CurrDiskID, IDShouldBe, sizeof(DVDDiskID))) {
            DVDLowStopMotor(cbForStateCheckID1);
            return;
        } else {
            LastState = stateCheckID3;
            stateCheckID3(executing);
            return;
        }
    }
}

void stateCheckID3(DVDCommandBlock* block)
{
    DVDLowAudioBufferConfig(IDShouldBe->streaming, 10, cbForStateCheckID3);
}

void stateCheckID2a(DVDCommandBlock* block)
{
    DVDLowAudioBufferConfig(IDShouldBe->streaming, 10, cbForStateCheckID2a);
}

void cbForStateCheckID2a(u32 intType)
{
    if (intType == 0x10) {
        executing->state = -1;
        stateTimeout();
        return;
    }
    if (intType & 1) {
        NumInternalRetry = 0;
        stateCheckID2(executing);
        return;
    }
    DVDLowRequestError(cbForStateGettingError);
}

void stateCheckID2(DVDCommandBlock* block)
{
    DVDLowRead(&BB2, 0x20, 0x420, cbForStateCheckID2);
}

void cbForStateCheckID1(u32 intType)
{
    if (intType == 0x10) {
        executing->state = -1;
        stateTimeout();
        return;
    }
    if (intType & 2) {
        executing->state = -1;
        stateError(0x1234567);
        return;
    }

    NumInternalRetry = 0;

    if (!cancel_inline(1)) {
        executing->state = 6;
        stateMotorStopped();
    }
}

void cbForStateCheckID2(u32 intType)
{
    if (intType == 0x10) {
        executing->state = -1;
        stateTimeout();
        return;
    }

    if (intType & 1) {
        NumInternalRetry = 0;
        stateReadingFST_inline();
        return;
    }
    DVDLowRequestError(cbForStateGettingError);
}

void cbForStateCheckID3(u32 intType)
{
    if (intType == 0x10) {
        executing->state = -1;
        stateTimeout();
        return;
    }

    if (intType & 1) {
        NumInternalRetry = 0;
        if (!cancel_inline(0)) {
            executing->state = 1;
            stateBusy(executing);
        }
        return;
    }
    DVDLowRequestError(cbForStateGettingError);
}

static void stateCoverClosed_CMD(DVDCommandBlock* block);
static void AlarmHandler(OSAlarm* alarm, OSContext* context)
{
    DVDReset();
    DCInvalidateRange(&CurrDiskID, sizeof(DVDDiskID));
    LastState = stateCoverClosed_CMD;
    stateCoverClosed_CMD(executing);
}

static void stateCoverClosed(void)
{
    DVDCommandBlock* finished;

    switch (CurrCommand) {
    case 5:
    case 4:
    case 13:
    case 15:
        __DVDClearWaitingQueue();
        finished = executing;
        executing = &DummyCommandBlock;
        if (finished->callback) {
            finished->callback(-4, finished);
        }
        stateReady();
        break;
    default:
        DVDReset();
        OSCreateAlarm(&ResetAlarm);
        OSSetAlarm(&ResetAlarm, OSMillisecondsToTicks(1150), AlarmHandler);
        break;
    }
}

static void cbForStateCoverClosed(u32 intType);
static void stateCoverClosed_CMD(DVDCommandBlock* block)
{
    DVDLowReadDiskID(&CurrDiskID, cbForStateCoverClosed);
}

static void cbForStateCoverClosed(u32 intType)
{
    if (intType == 0x10) {
        executing->state = -1;
        stateTimeout();
        return;
    }
    if (intType & 1) {
        NumInternalRetry = 0;
        stateCheckID();
        return;
    }
    stateGettingError();
}

static void stateMotorStopped(void)
{
    DVDLowWaitCoverClose(cbForStateMotorStopped);
}

static void cbForStateMotorStopped(u32 intType)
{
    __DIRegs[1] = 0;
    executing->state = 3;
    stateCoverClosed();
}

static void stateReady(void)
{

    DVDCommandBlock* finished;

    if (!__DVDCheckWaitingQueue()) {
        executing = NULL;
        return;
    }
    if (PauseFlag) {
        PausingFlag = 1;
        executing = NULL;
        return;
    }
    executing = __DVDPopWaitingQueue();
    if (FatalErrorFlag) {
        executing->state = -1;
        finished = executing;
        executing = &DummyCommandBlock;
        if (finished->callback) {
            finished->callback(-1, finished);
        }
        stateReady();
        return;
    }
    CurrCommand = executing->command;
    if (ResumeFromHere) {
        switch (ResumeFromHere) {
        case 2:
            executing->state = 11;
            stateMotorStopped();
            break;
        case 3:
            executing->state = 4;
            stateMotorStopped();
            break;
        case 4:
            executing->state = 5;
            stateMotorStopped();
            break;
        case 1:
        case 6:
        case 7:
            executing->state = 3;
            stateCoverClosed();
            break;
        case 5:
            executing->state = -1;
            stateError(CancelLastError);
            break;
        }
        ResumeFromHere = 0;
        return;
    }
    executing->state = 1;
    stateBusy(executing);
}

static void cbForStateBusy(u32 intType);
static void stateBusy(DVDCommandBlock* block)
{
    DVDCommandBlock* finished;

    LastState = stateBusy;
    switch (block->command) {
    case 5:
        __DIRegs[1] = __DIRegs[1];
        block->currTransferSize = 0x20;
        DVDLowReadDiskID(block->addr, cbForStateBusy);
        break;
    case 1:
    case 4:
        if (block->length == 0) {
            finished = executing;
            executing = &DummyCommandBlock;
            finished->state = 0;
            if (finished->callback) {
                finished->callback(0, finished);
            }
            stateReady();
        } else {
            __DIRegs[1] = __DIRegs[1];
            block->currTransferSize =
                (block->length - block->transferredSize > 0x80000)
                    ? 0x80000
                    : (block->length - block->transferredSize);
            DVDLowRead((char*)block->addr + block->transferredSize,
                          block->currTransferSize,
                          block->offset + block->transferredSize, cbForStateBusy);
        }
        break;
    case 2:
        __DIRegs[1] = __DIRegs[1];
        DVDLowSeek(block->offset, cbForStateBusy);
        break;
    case 3:
        DVDLowStopMotor(cbForStateBusy);
        break;
    case 15:
        DVDLowStopMotor(cbForStateBusy);
        break;
    case 6:
        __DIRegs[1] = __DIRegs[1];
        if (AutoFinishing) {
            executing->currTransferSize = 0;
            DVDLowRequestAudioStatus(0, cbForStateBusy);
        } else {
            executing->currTransferSize = 1;
            DVDLowAudioStream(0, block->length, block->offset, cbForStateBusy);
        }
        break;
    case 7:
        __DIRegs[1] = __DIRegs[1];
        DVDLowAudioStream(0x10000, 0, 0, cbForStateBusy);
        break;
    case 8:
        __DIRegs[1] = __DIRegs[1];
        AutoFinishing = 1;
        DVDLowAudioStream(0, 0, 0, cbForStateBusy);
        break;
    case 9:
        __DIRegs[1] = __DIRegs[1];
        DVDLowRequestAudioStatus(0, cbForStateBusy);
        break;
    case 10:
        __DIRegs[1] = __DIRegs[1];
        DVDLowRequestAudioStatus(0x10000, cbForStateBusy);
        break;
    case 11:
        __DIRegs[1] = __DIRegs[1];
        DVDLowRequestAudioStatus(0x20000, cbForStateBusy);
        break;
    case 12:
        __DIRegs[1] = __DIRegs[1];
        DVDLowRequestAudioStatus(0x30000, cbForStateBusy);
        break;
    case 13:
        __DIRegs[1] = __DIRegs[1];
        DVDLowAudioBufferConfig(block->offset, block->length, cbForStateBusy);
        break;
    case 14:
        __DIRegs[1] = __DIRegs[1];
        block->currTransferSize = 0x20;
        DVDLowInquiry(block->addr, cbForStateBusy);
        break;
    default:
        checkOptionalCommand(block, cbForStateBusy);
        break;
    }
}

static u32 ImmCommand[] = {0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF};
static u32 DmaCommand[] = {0xFFFFFFFF};

static inline BOOL IsImmCommandWithResult(u32 command)
{
    u32 i;

    if (command == 9 || command == 10 || command == 11 || command == 12) {
        return TRUE;
    }
    for (i = 0; i < sizeof(ImmCommand) / sizeof(ImmCommand[0]); i++) {
        if (command == ImmCommand[i]) {
            return TRUE;
        }
    }
    return FALSE;
}

static inline BOOL IsDmaCommand(u32 command)
{
    u32 i;

    if (command == 1 || command == 4 || command == 5 || command == 14) {
        return TRUE;
    }
    for (i = 0; i < sizeof(DmaCommand) / sizeof(DmaCommand[0]); i++) {
        if (command == DmaCommand[i]) {
            return TRUE;
        }
    }
    return FALSE;
}

static inline BOOL CheckCancel(u32 resume)
{
    DVDCommandBlock* finished;

    if (Canceling) {
        ResumeFromHere = resume;
        Canceling = 0;
        finished = executing;
        executing = &DummyCommandBlock;
        finished->state = 10;
        if (finished->callback) {
            finished->callback(-3, finished);
        }
        if (CancelCallback) {
            CancelCallback(0, finished);
        }
        stateReady();
        return TRUE;
    }
    return FALSE;
}

static void cbForStateBusy(u32 intType)
{

    DVDCommandBlock* finished;
    s32 result;

    if (intType == 16) {
        executing->state = -1;
        stateTimeout();
        return;
    }
    if (CurrCommand == 3 || CurrCommand == 15) {
        if (intType & 2) {
            executing->state = -1;
            stateError(0x1234567);
            return;
        }
        NumInternalRetry = 0;
        if (CurrCommand == 15) {
            ResetRequired = TRUE;
        }
        if (CheckCancel(7)) {
            return;
        }
        executing->state = 7;
        stateMotorStopped();
        return;
    }
    if (IsDmaCommand(CurrCommand)) {
        executing->transferredSize += executing->currTransferSize - __DIRegs[6];
    }
    if (intType & 8) {
        Canceling = 0;
        finished = executing;
        executing = &DummyCommandBlock;
        finished->state = 10;
        if (finished->callback) {
            finished->callback(-3, finished);
        }
        if (CancelCallback) {
            CancelCallback(0, finished);
        }
        stateReady();
        return;
    }
    if (intType & 1) {
        NumInternalRetry = 0;
        if (CheckCancel(0)) {
            return;
        }
        if (IsDmaCommand(CurrCommand)) {
            if (executing->transferredSize != executing->length) {
                stateBusy(executing);
                return;
            }
            finished = executing;
            executing = &DummyCommandBlock;
            finished->state = 0;
            if (finished->callback) {
                finished->callback((s32)finished->transferredSize, finished);
            }
            stateReady();
        } else if (IsImmCommandWithResult(CurrCommand)) {
            if (CurrCommand == 11 || CurrCommand == 10) {
                result = (s32)(__DIRegs[8] << 2);
            } else {
                result = (s32)__DIRegs[8];
            }
            finished = executing;
            executing = &DummyCommandBlock;
            finished->state = 0;
            if (finished->callback) {
                finished->callback(result, finished);
            }
            stateReady();
        } else if (CurrCommand == 6) {
            if (executing->currTransferSize == 0) {
                if (__DIRegs[8] & 1) {
                    finished = executing;
                    executing = &DummyCommandBlock;
                    finished->state = 9;
                    if (finished->callback) {
                        finished->callback(-2, finished);
                    }
                    stateReady();
                } else {
                    AutoFinishing = 0;
                    executing->currTransferSize = 1;
                    DVDLowAudioStream(0, executing->length, executing->offset, cbForStateBusy);
                }
            } else {
                finished = executing;
                executing = &DummyCommandBlock;
                finished->state = 0;
                if (finished->callback) {
                    finished->callback(0, finished);
                }
                stateReady();
            }
        } else {
            finished = executing;
            executing = &DummyCommandBlock;
            finished->state = 0;
            if (finished->callback) {
                finished->callback(0, finished);
            }
            stateReady();
        }
    } else {
        if (CurrCommand == 14) {
            executing->state = -1;
            stateError(0x1234567);
            return;
        }
        if ((CurrCommand == 1 || CurrCommand == 4 || CurrCommand == 5 || CurrCommand == 14) &&
            executing->transferredSize == executing->length) {
            if (CheckCancel(0)) {
                return;
            }
            finished = executing;
            executing = &DummyCommandBlock;
            finished->state = 0;
            if (finished->callback) {
                finished->callback((s32)finished->transferredSize, finished);
            }
            stateReady();
            return;
        }
        stateGettingError();
    }
}

static inline int issueCommand(s32 prio, DVDCommandBlock* block)
{
    BOOL level;
    int result;

    if (autoInvalidation &&
        (block->command == 1 || block->command == 4 || block->command == 5 ||
         block->command == 14)) {
        DCInvalidateRange(block->addr, block->length);
    }
    level = OSDisableInterrupts();
    block->state = 2;
    result = __DVDPushWaitingQueue(prio, block);
    if (executing == NULL && PauseFlag == 0) {
        stateReady();
    }
    OSRestoreInterrupts(level);
    return result;
}

int DVDReadAbsAsyncPrio(DVDCommandBlock* block, void* addr, s32 length, s32 offset,
                           DVDCBCallback callback, s32 prio)
{
    int idle;

    block->command = 1;
    block->addr = addr;
    block->length = length;
    block->offset = offset;
    block->transferredSize = 0;
    block->callback = callback;
    idle = issueCommand(prio, block);
    return idle;
}

int DVDReadAbsAsyncForBS(DVDCommandBlock* block, void* addr, s32 length, s32 offset,
                            DVDCBCallback callback)
{
    int idle;

    block->command = 4;
    block->addr = addr;
    block->length = length;
    block->offset = offset;
    block->transferredSize = 0;
    block->callback = callback;
    idle = issueCommand(2, block);
    return idle;
}

int DVDReadDiskID(DVDCommandBlock* block, DVDDiskID* diskID, DVDCBCallback callback)
{
    int idle;

    block->command = 5;
    block->addr = diskID;
    block->length = 0x20;
    block->offset = 0;
    block->transferredSize = 0;
    block->callback = callback;
    idle = issueCommand(2, block);
    return idle;
}

int DVDCancelStreamAsync(DVDCommandBlock* block, DVDCBCallback callback)
{
    int idle;

    block->command = 7;
    block->callback = callback;
    idle = issueCommand(1, block);
    return idle;
}

/* nothing in the game calls it: the link drops the function and keeps its message (0x804F9704). The body is the SDK's as the
 * Wind Waker and Super Mario Strikers decompilations have it, and has the size a Strikers map gives for it (0x110). The panic's
 * line is theirs, this build's is not known. */
int DVDChangeDiskAsync(DVDCommandBlock* block, DVDDiskID* id, DVDCBCallback callback)
{
    int idle;

    if (id->company[0] == '\0') {
        OSReport("DVDChangeDiskAsync(): You can't specify NULL to company name.  \n");
        OSPanic("dvd.c", 2902, "");
    }
    block->command = 3;
    block->id = id;
    block->callback = callback;
    DCInvalidateRange(bootInfo->FSTLocation, bootInfo->FSTMaxLength);
    idle = issueCommand(2, block);
    return idle;
}

int DVDInquiryAsync(DVDCommandBlock* block, DVDDriveInfo* info, DVDCBCallback callback)
{
    int idle;

    block->command = 14;
    block->addr = info;
    block->length = 0x20;
    block->transferredSize = 0;
    block->callback = callback;
    idle = issueCommand(2, block);
    return idle;
}

void DVDReset(void)
{
    DVDLowReset();
    __DIRegs[0] = 0x2A;
    __DIRegs[1] = __DIRegs[1];
    ResetRequired = 0;
    ResumeFromHere = 0;
}

s32 DVDGetCommandBlockStatus(DVDCommandBlock* block)
{
    BOOL enabled;
    s32 retVal;

    enabled = OSDisableInterrupts();
    if (block->state == 3) {
        retVal = 1;
    } else {
        retVal = block->state;
    }
    OSRestoreInterrupts(enabled);
    return retVal;
}

static inline s32 fn_DVDGetCommandBlockStatus_inl(DVDCommandBlock* block)
{
    BOOL enabled;
    s32 retVal;

    enabled = OSDisableInterrupts();
    if ((retVal = block->state) == 3) {
        retVal = 1;
    }
    OSRestoreInterrupts(enabled);
    return retVal;
}

s32 DVDGetDriveStatus(void)
{
    BOOL enabled;
    s32 retVal;

    enabled = OSDisableInterrupts();
    if (FatalErrorFlag) {
        retVal = -1;
    } else if (PausingFlag) {
        retVal = 8;
    } else if (executing == NULL) {
        retVal = 0;
    } else if (executing == &DummyCommandBlock) {
        retVal = 0;
    } else {
        retVal = fn_DVDGetCommandBlockStatus_inl(executing);
    }
    OSRestoreInterrupts(enabled);
    return retVal;
}

int DVDSetAutoInvalidation(int autoInval)
{
    int prev = autoInvalidation;
    autoInvalidation = autoInval;
    return prev;
}

void DVDResume(void)
{
    BOOL level = OSDisableInterrupts();
    PauseFlag = 0;
    if (PausingFlag) {
        PausingFlag = 0;
        stateReady();
    }
    OSRestoreInterrupts(level);
}

static int DVDCancelAsync(DVDCommandBlock* block, DVDCBCallback callback)
{
    BOOL enabled;
    DVDLowCallback old;
    u32 unused;

    enabled = OSDisableInterrupts();

    switch (block->state) {
    case -1:
    case 0:
    case 10:
        if (callback) {
            callback(0, block);
        }
        break;
    case 1:
        if (Canceling) {
            OSRestoreInterrupts(enabled);
            return 0;
        }
        CancelCallback = callback;
        Canceling = 1;
        if (block->command == 4 || block->command == 1) {
            DVDLowBreak();
        }
        break;
    case 2:
        __DVDDequeueWaitingQueue(block);
        block->state = 10;
        if (block->callback) {
            block->callback(-3, block);
        }
        if (callback) {
            callback(0, block);
        }
        break;
    case 3:
        switch (block->command) {
        case 5:
        case 4:
        case 13:
        case 15:
            if (callback) {
                callback(0, block);
            }
            break;
        default:
            if (Canceling) {
                OSRestoreInterrupts(enabled);
                return 0;
            }
            CancelCallback = callback;
            Canceling = 1;
            break;
        }
        break;
    case 4:
    case 5:
    case 6:
    case 7:
    case 11:
        old = DVDLowClearCallback();
        if (old != cbForStateMotorStopped) {
            OSRestoreInterrupts(enabled);
            return 0;
        }
        if (block->state == 4) {
            ResumeFromHere = 3;
        }
        if (block->state == 5) {
            ResumeFromHere = 4;
        }
        if (block->state == 6) {
            ResumeFromHere = 1;
        }
        if (block->state == 11) {
            ResumeFromHere = 2;
        }
        if (block->state == 7) {
            ResumeFromHere = 7;
        }
        executing = &DummyCommandBlock;
        block->state = 10;
        if (block->callback) {
            block->callback(-3, block);
        }
        if (callback) {
            callback(0, block);
        }
        stateReady();
        break;
    }
    OSRestoreInterrupts(enabled);
    return 1;
}

static void cbForCancelSync(s32 result, DVDCommandBlock* block);
s32 DVDCancel(volatile DVDCommandBlock* block)
{
    BOOL result;
    s32 state;
    u32 command;
    BOOL enabled;

    result = DVDCancelAsync((DVDCommandBlock*)block, cbForCancelSync);
    if (result == FALSE) {
        return -1;
    }
    enabled = OSDisableInterrupts();
    for (;;) {
        state = block->state;
        if (state == 0 || state == -1 || state == 10) {
            break;
        }
        if (state == 3) {
            command = block->command;
            if (command == 4 || command == 5 || command == 13 || command == 15) {
                break;
            }
        }
        OSSleepThread(&__DVDThreadQueue);
    }
    OSRestoreInterrupts(enabled);
    return 0;
}

static void cbForCancelSync(s32 result, DVDCommandBlock* block)
{
    OSWakeupThread(&__DVDThreadQueue);
}

DVDDiskID* DVDGetCurrentDiskID(void)
{
    return (DVDDiskID*)0x80000000;
}

BOOL DVDCheckDisk(void)
{
    BOOL enabled;
    s32 retVal;
    s32 state;
    u32 coverReg;

    enabled = OSDisableInterrupts();
    if (FatalErrorFlag) {
        state = -1;
    } else if (PausingFlag) {
        state = 8;
    } else {
        if (executing == NULL) {
            state = 0;
        } else if (executing == &DummyCommandBlock) {
            state = 0;
        } else {
            state = executing->state;
        }
    }
    switch (state) {
    case 1:
    case 9:
    case 10:
    case 2:
        retVal = TRUE;
        break;
    case -1:
    case 11:
    case 7:
    case 3:
    case 4:
    case 5:
    case 6:
        retVal = FALSE;
        break;
    case 0:
    case 8:
        coverReg = __DIRegs[1];
        if (((coverReg >> 2) & 1) || (coverReg & 1)) {
            retVal = FALSE;
        } else if (ResumeFromHere) {
            retVal = FALSE;
        } else {
            retVal = TRUE;
        }
        break;
    }
    OSRestoreInterrupts(enabled);
    return retVal;
}

static inline void DVDPause(void)
{
    BOOL level;
    level = OSDisableInterrupts();
    PauseFlag = TRUE;
    if (executing == NULL) {
        PausingFlag = TRUE;
    }
    OSRestoreInterrupts(level);
}

static inline BOOL DVDCancelAllAsync(DVDCBCallback callback)
{
    BOOL enabled;
    DVDCommandBlock* p;
    BOOL retVal;

    enabled = OSDisableInterrupts();
    DVDPause();
    while ((p = __DVDPopWaitingQueue()) != 0) {
        DVDCancelAsync(p, NULL);
    }
    if (executing) {
        retVal = DVDCancelAsync(executing, callback);
    } else {
        retVal = TRUE;
        if (callback) {
            (*callback)(0, NULL);
        }
    }
    DVDResume();
    OSRestoreInterrupts(enabled);
    return retVal;
}

void __DVDPrepareResetAsync(DVDCBCallback callback)
{
    BOOL enabled;

    enabled = OSDisableInterrupts();
    __DVDClearWaitingQueue();
    if (Canceling) {
        CancelCallback = callback;
    } else {
        if (executing) {
            executing->callback = NULL;
        }
        DVDCancelAllAsync(callback);
    }
    OSRestoreInterrupts(enabled);
}

