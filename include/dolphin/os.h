#ifndef _DOLPHIN_OS_H_
#define _DOLPHIN_OS_H_

/* Dolphin SDK OS types used across the SDK library units (OSThread and OSMessageQueue are the full SDK layouts). */

#include "types.h"

typedef s64 OSTime;
typedef u32 OSTick;
#include "dolphin/os/OSContext.h" /* full SDK layout (0x2C8) */
typedef struct OSThread OSThread;

/* SDK OSInterrupt.h */
typedef s16 __OSInterrupt;
typedef void (*__OSInterruptHandler)(__OSInterrupt interrupt, OSContext* context);
/* SDK OSException.h / OSThread.h */
typedef u8 __OSException;
typedef void (*__OSExceptionHandler)(__OSException exception, OSContext* context);
typedef s32 OSPriority;

typedef struct OSThreadQueue {
    OSThread* head;
    OSThread* tail;
} OSThreadQueue;

/* thread / mutex links (SDK OSThread.h / OSMutex.h) */
typedef struct OSThreadLink {
    struct OSThread* next;
    struct OSThread* prev;
} OSThreadLink;

typedef struct OSMutexLink {
    struct OSMutex* next;
    struct OSMutex* prev;
} OSMutexLink;

typedef struct OSMutexQueue {
    struct OSMutex* head;
    struct OSMutex* tail;
} OSMutexQueue;

typedef struct OSMutex {
    /*0x00*/ OSThreadQueue queue;
    /*0x08*/ OSThread* thread;
    /*0x0C*/ s32 count;
    /*0x10*/ OSMutexLink link;
} OSMutex;

/* SDK OSThread.h (0x318) */
struct OSThread {
    /*0x000*/ OSContext context;
    /*0x2C8*/ u16 state;
    /*0x2CA*/ u16 attr;
    /*0x2CC*/ s32 suspend;
    /*0x2D0*/ OSPriority priority;
    /*0x2D4*/ OSPriority base;
    /*0x2D8*/ void* val;
    /*0x2DC*/ OSThreadQueue* queue;
    /*0x2E0*/ OSThreadLink link;
    /*0x2E8*/ OSThreadQueue queueJoin;
    /*0x2F0*/ OSMutex* mutex;
    /*0x2F4*/ OSMutexQueue queueMutex;
    /*0x2FC*/ OSThreadLink linkActive;
    /*0x304*/ u8* stackBase;
    /*0x308*/ u32* stackEnd;
    /*0x30C*/ s32 error;
    /*0x310*/ void* specific[2];
};

/* SDK OSMessage.h */
typedef struct OSMessageQueue {
    OSThreadQueue queueSend;
    OSThreadQueue queueReceive;
    void* msgArray;
    long msgCount;
    long firstIndex;
    long usedCount;
} OSMessageQueue;

typedef struct OSAlarm OSAlarm;
typedef void (*OSAlarmHandler)(OSAlarm* alarm, OSContext* context);
struct OSAlarm {
    OSAlarmHandler handler;
    u32 tag;
    OSTime fire;
    OSAlarm* prev;
    OSAlarm* next;
    OSTime period;
    OSTime start;
};

/* the ROM font header (OSFont.c pieces) */
typedef struct OSFontHeader {
    u16 fontType;
    u16 firstChar;
    u16 lastChar;
    u16 invalChar;
    u16 ascent;
    u16 descent;
    u16 width;
    u16 leading;
    u16 cellWidth;
    u16 cellHeight;
    u32 sheetSize;
    u16 sheetFormat;
    u16 sheetColumn;
    u16 sheetRow;
    u16 sheetWidth;
    u16 sheetHeight;
    u16 widthTable;
    u32 sheetImage;
    u32 sheetFullSize;
    u8 c0;
    u8 c1;
    u8 c2;
    u8 c3;
} OSFontHeader;

/* the pending-alarm list (OSAlarm.c pieces) */
struct OSAlarmQueue {
    OSAlarm* head;
    OSAlarm* tail;
};

/* the reset-function chain (OSReset.c pieces) */
typedef BOOL (*OSResetFunction)(BOOL final);
typedef struct OSResetFunctionInfo {
    OSResetFunction func;
    u32 priority;
    struct OSResetFunctionInfo* next;
    struct OSResetFunctionInfo* prev;
} OSResetFunctionInfo;
typedef struct OSResetFunctionQueue {
    OSResetFunctionInfo* head;
    OSResetFunctionInfo* tail;
} OSResetFunctionQueue;

/* SDK OSRtc.h / os.h; gbs is the later-SDK name of the first two bytes some copies kept as _padding1[4] */
typedef struct OSSramEx {
    u8 flashID[2][12];
    u32 wirelessKeyboardID;
    u16 wirelessPadID[4];
    u8 dvdErrorCode;
    u8 _padding0;
    u8 flashIDCheckSum[2];
    u16 gbs;
    u8 _padding1[2];
} OSSramEx;

typedef struct OSCalendarTime {
    int sec, min, hour, mday, mon, year, wday, yday, msec, usec;
} OSCalendarTime;

/* SDK __os.h: the last-interrupt record OSInterrupt.c keeps (OSError.c reports it) and the FPSCR enable mask */
extern volatile __OSInterrupt __OSLastInterrupt;
extern volatile u32 __OSLastInterruptSrr0;
extern volatile OSTime __OSLastInterruptTime;
extern u32 __OSFpscrEnableBits;

/* SDK OS.c / OSAlloc.c: boot-mode flags and the current heap handle (OSAlloc.c's OSHeapHandle) */
extern BOOL __OSInIPL;
extern BOOL __OSIsGcam;
extern volatile int __OSCurrHeap;
extern OSTime __OSStartTime;

/* SDK prototypes (OSAlarm.c, OSTime.c, OSFont.c) */
#ifdef __cplusplus
extern "C" {
#endif
struct OSContext;
void OSCancelAlarm(OSAlarm* alarm);
void OSTicksToCalendarTime(OSTime ticks, OSCalendarTime* td);
u16 OSGetFontEncode(void);
#ifdef __cplusplus
}
#endif

/* SDK OS prototypes (OSTime.c, OSInterrupt.c, OSCache.c, OSContext.c, OSAlloc.c, OSArena.c, OSAlarm.c, OSMutex.c,
 * OSThread.c, OSReset.c, OSError.c, OSRtc.c) */
#ifdef __cplusplus
extern "C" {
#endif
OSTime OSGetTime(void);
OSTick OSGetTick(void);
OSTime __OSGetSystemTime(void);
u32 __OSMaskInterrupts(u32 global);
u32 __OSUnmaskInterrupts(u32 global);
__OSInterruptHandler __OSSetInterruptHandler(__OSInterrupt interrupt, __OSInterruptHandler handler);
__OSExceptionHandler __OSSetExceptionHandler(__OSException exception, __OSExceptionHandler handler);
void __OSFPRInit(void);
void DCEnable(void);
void DCFlushRange(void* addr, u32 nBytes);
void DCFlushRangeNoSync(void* addr, u32 nBytes);
void DCInvalidateRange(void* addr, u32 nBytes);
void DCStoreRange(void* addr, u32 nBytes);
void ICInvalidateRange(void* addr, u32 nBytes);
void ICEnable(void);
void OSClearContext(OSContext* context);
void OSDumpContext(OSContext* context);
int OSCreateHeap(void* start, void* end);
s32 OSSetCurrentHeap(s32 heap);
void* OSAllocFromHeap(int heap, u32 size);
void OSFreeToHeap(int heap, void* ptr);
void* OSGetArenaHi(void);
void* OSGetArenaLo(void);
void OSSetArenaHi(void* newHi);
void OSSetArenaLo(void* newLo);
void* OSAllocFromArenaLo(u32 size, u32 align);
void* OSInitAlloc(void* arenaStart, void* arenaEnd, int maxHeaps);
void OSRegisterVersion(const char* id);
void OSInitAlarm(void);
void OSCreateAlarm(OSAlarm* alarm);
void OSSetAlarm(OSAlarm* alarm, OSTime tick, OSAlarmHandler handler);
void OSSetPeriodicAlarm(OSAlarm* alarm, OSTime start, OSTime period, OSAlarmHandler handler);
void OSLockMutex(OSMutex* mutex);
void OSUnlockMutex(OSMutex* mutex);
void __OSReschedule(void);
void OSResetSystem(int reset, u32 resetCode, BOOL forceMenu);
u32 OSGetResetCode(void);
u32 OSGetConsoleType(void);
void OSInit(void);
u32 OSGetPhysicalMemSize(void);
OSSramEx* __OSLockSramEx(void);
BOOL __OSUnlockSramEx(BOOL commit);
BOOL __OSUnlockSram(BOOL commit);
#ifdef __cplusplus
}
#endif

/* more functions of this library */
#ifdef __cplusplus
extern "C" {
#endif

struct OSMessageQueue;
struct OSResetFunctionInfo;
struct OSSram;

void* OSAllocFromArenaHi(u32 size, u32 align);
void OSDefaultExceptionHandler(u8 exception, OSContext* context);
void __OSPSInit(void);
u32 __OSGetDIConfig(void);
void OSExceptionInit(void);
u32 OSGetConsoleSimulatedMemSize(void);
char* OSGetFontTexture(char* string, void** image, s32* x, s32* y, s32* width);
u32 OSGetProgressiveMode(void);
void OSSetProgressiveMode(u32 mode);
BOOL OSGetResetSwitchState(void);
u32 OSGetSoundMode();
u32 OSGetStackPointer(void);
u16 OSGetWirelessID(s32 chan);
void OSInitMessageQueue(struct OSMessageQueue* mq, void* msgArray, long msgCount);
void OSInitMutex(OSMutex* mutex);
int OSReceiveMessage(struct OSMessageQueue* mq, void* msg, long flags);
void OSRegisterResetFunction(struct OSResetFunctionInfo* info);
int OSSendMessage(struct OSMessageQueue* mq, void* msg, long flags);
void OSSetSoundMode(u32 mode);
void OSSetWirelessID(long chan, u16 id);
void __OSCacheInit(void);
int __OSCheckDeadLock(OSThread* thread);
int __OSCheckMutexes(OSThread* thread);
void __OSContextInit(void);
void __OSDispatchInterrupt(u8 exception, OSContext* context);
void __OSEnableBarnacle(s32 chan, u32 dev);
long __OSGetEffectivePriority(OSThread* thread);
__OSExceptionHandler __OSGetExceptionHandler(u8 exception);
void __OSInitAudioSystem(void);
void __OSInitMemoryProtection(void);
void __OSInitSram();
void __OSInitSystemCall(void);
void __OSInterruptInit(void);
struct OSSram* __OSLockSram();
void __OSModuleInit(void);
void __OSPromoteThread(OSThread* thread, long priority);
int __OSReadROM(void* buffer, long length, long offset);
void __OSReboot(u32 resetCode, u32 bootDol);
void __OSResetSWInterruptHandler(__OSInterrupt interrupt, OSContext* context);
void __OSStopAudioSystem(void);
int __OSSyncSram();
void __OSThreadInit();
s64 __OSTimeToSystemTime(s64 time);
void __OSUnlockAllMutex(OSThread* thread);

void OSDestroyHeap(s32 heap);
void ICFlashInvalidate(void);
u32 InitializeUART(u32 baudRate);
/* MSL uart.h: UARTError (an int) */
int WriteUARTN(const void* buf, u32 len);
void LCDisable(void);
void L2GlobalInvalidate(void);
void DMAErrorHandler(u16 error, struct OSContext* context, ...);
long OSCheckHeap(int heap);
char* OSGetFontTexel(char* string, void* image, long pos, long stride, long* width);
u32 OSLoadFont(OSFontHeader* fontData, void* temp);
BOOL OSInitFont(OSFontHeader* fontData);
void OSSaveFPUContext(register void* fpuContext);
int __OSCallResetFunctions(int final);
void __OSDoHotReset(int arg0);
__OSInterruptHandler __OSGetInterruptHandler(s16 interrupt);
int __OSCheckMutex(struct OSMutex* mutex);

#ifdef __cplusplus
}
#endif

#endif
