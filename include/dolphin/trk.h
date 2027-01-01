#ifndef _DOLPHIN_TRK_H_
#define _DOLPHIN_TRK_H_

/* MetroTRK (debugger nub: msgbuf, dispatch, target, serial). */

#include "types.h"
#include "dolphin/trk/msgbuf.h"

struct OSContext;

/* a nub event (0xC; TRKConstructEvent stores fType as a word, so KAR's event type is int-sized; MetroTRK NUBEVENT_Null
 * 0 .. Support 5). */
typedef struct NubEvent {
    /* 0x00 */ int fType;
    /* 0x04 */ u32 fID;
    /* 0x08 */ int fMessageBufferID;
} NubEvent;

#ifdef __cplusplus
extern "C" {
#endif

/* dolphin_trk.c: the nub's entry points */
void __TRK_reset(void);
void InitMetroTRK(void);
void InitMetroTRK_BBA(void);
/* event queue */
void TRKConstructEvent(NubEvent* event, int eventType);
void TRKDestructEvent(NubEvent* event);
int TRKPostEvent(NubEvent* ev);
BOOL TRKGetNextEvent(NubEvent* ev);
int TRKTargetInterrupt(NubEvent* event);
void MWTRACE(u8 level, char* fmt, ...);
void MWEnterCriticalSection(s32* cs);
void MWExitCriticalSection(s32* cs);
void MWInitializeCriticalSection(s32* cs);
int InitMetroTRKCommTable(int hwId);
BOOL usr_puts_serial(const char* msg);
BOOL GetTRKConnected(void);
int TRKAcquireMutex(void* p);
int TRKAppendBuffer(MessageBuffer* buf, const void* data, u32 length);
int TRKAppendBuffer1_ui64(MessageBuffer* buffer, const u64 data);
int TRKAppendBuffer_ui32(MessageBuffer* buffer, const u32* data, int count);
int TRKAppendBuffer_ui8(MessageBuffer* buffer, const u8* data, int count);
int TRKDispatchMessage(MessageBuffer* buffer);
int TRKDoConnect(MessageBuffer* b);
int TRKDoContinue(MessageBuffer* b);
int TRKDoDisconnect(MessageBuffer* b);
int TRKDoNotifyStopped(int cmdId);
int TRKDoOverride(MessageBuffer* b);
int TRKDoReadMemory(MessageBuffer* b);
int TRKDoReadRegisters(MessageBuffer* b);
int TRKDoSetOption(MessageBuffer* b);
int TRKDoStep(MessageBuffer* b);
int TRKDoStop(MessageBuffer* b);
int TRKDoSupportMask(void* b);
int TRKDoVersions(void* b);
int TRKDoWriteMemory(MessageBuffer* b);
int TRKDoWriteRegisters(MessageBuffer* b);
void TRKEXICallBack(s16 interrupt, struct OSContext* ctx);
void TRKExceptionHandler(u16 id);
MessageBuffer* TRKGetBuffer(int index);
int TRKGetFreeBuffer(int* bufferIndexPtr, MessageBuffer** destBufPtr);
void TRKGetInput(void);
int TRKInitializeDispatcher(void);
int TRKInitializeEventQueue(void);
int TRKInitializeIntDrivenUART(u32 r3, u32 r4, u32 r5, void* r6);
int TRKInitializeMessageBuffers(void);
int TRKInitializeNub(void);
int TRKInitializeSerialHandler(void);
int TRKInitializeTarget(void);
void TRKInterruptHandler(u16 val);
void TRKInterruptHandlerEnableInterrupts(void);
void TRKLoadContext(void* ctx, u32 val);
int TRKMessageSend(MessageBuffer* msg);
void TRKNubMainLoop(void);
void TRKNubWelcome(void);
int TRKPollUART(void);
void TRKPostInterruptEvent(void);
void TRKProcessInput(int bufID);
int TRKReadBuffer(MessageBuffer* buf, void* data, u32 length);
int TRKReadBuffer1_ui64(MessageBuffer* buffer, u64* data);
int TRKReadBuffer_ui32(MessageBuffer* buffer, u32* data, int count);
int TRKReadBuffer_ui8(MessageBuffer* buffer, u8* data, int count);
void TRKReleaseBuffer(int index);
int TRKReleaseMutex(void* p);
int TRKRequestSend(MessageBuffer* msgBuf, int* bufferId, u32 p1, u32 p2, int p3);
void OutputData(u8* data, int length); /* msghndlr.c (refs: MetroTRK trk.h) */
void TRKResetBuffer(MessageBuffer* buf, int keepData);
void TRKRestoreExtended1Block(void);
void TRKSaveExtended1Block(void);
int TRKSetBufferPosition(MessageBuffer* buf, u32 pos);
void TRKSwapAndGo(void);
int TRKTargetAccessDefault(u32 firstRegister, u32 lastRegister, MessageBuffer* b, u32* registersLengthPtr, BOOL read);
int TRKTargetAccessExtended1(u32 firstRegister, u32 lastRegister, MessageBuffer* b, u32* registerStorageSize, int read);
int TRKTargetAccessExtended2(u32 firstRegister, u32 lastRegister, MessageBuffer* b, u32* registersLengthPtr, BOOL read);
int TRKTargetAccessFP(u32 firstRegister, u32 lastRegister, MessageBuffer* b, u32* registerStorageSize, BOOL read);
int TRKTargetAccessMemory(void* data, u32 start, u32* length, int accessOptions, BOOL read);
int TRKTargetAddExceptionInfo(MessageBuffer* b);
int TRKTargetAddStopInfo(MessageBuffer* b);
int TRKTargetContinue(void);
u32 TRKTargetGetPC(void);
void TRKTargetSetInputPendingPtr(void* ptr);
void TRKTargetSetStopped(BOOL stopped);
int TRKTargetSingleStep(u32 count, BOOL stepOver);
int TRKTargetStepOutOfRange(u32 rangeStart, u32 rangeEnd, BOOL stepOver);
int TRKTargetStop(void);
BOOL TRKTargetStopped(void);
int TRKTargetSupportRequest(void);
u32 TRKTargetTranslate(u32 addr);
int TRKTerminateNub(void);
int TRKTerminateSerialHandler(void);
int TRKTestForPacket(void);
void TRKUARTInterruptHandler(void);
int TRKReadUARTN(void* bytes, u32 limit);
void TRK_board_display(char* str);
void TRK_flush_cache(u32 addr, u32 length);
void* TRK_memcpy(void* dst, const void* src, u32 n); /* mem_TRK.c (refs: MetroTRK Portable/mem_TRK.h) */
void* TRK_memset(void* dst, int val, u32 n);
int TRK_main(void);
void __TRK_copy_vectors(void);
u32 __TRK_get_MSR(void);
void __TRK_set_MSR(u32 val);
struct CircleBuffer;
u32 CBGetBytesAvailableForRead(struct CircleBuffer* cb);
void CircleBufferInitialize(struct CircleBuffer* cb, u8* buf, u32 size);
int CircleBufferReadBytes(struct CircleBuffer* cb, u8* buf, u32 size);
int CircleBufferWriteBytes(struct CircleBuffer* cb, u8* buf, u32 size);
void EnableEXI2Interrupts(void);
void EnableMetroTRKInterrupts(void);
void InitializeProgramEndTrap(void);
void ReserveEXI2Port(void);
void SetTRKConnected(BOOL connected);
void SetUseSerialIO(u8 v);
int TRKSuppAccessFile(u32 file_handle, u8* data, u32* count, int* io_result, BOOL need_reply, BOOL read);
int TRKWriteUARTN(const void* bytes, u32 length);
void UnreserveEXI2Port(void);
u8 GetUseSerialIO(void);
int TRKDoReset(MessageBuffer* b);
int TRKInitializeMutex(void* p);
void usr_put_initialize(void);

void TRKOpenFile(void);
void TRKCloseFile(void);
void TRKPositionFile(void);
#ifdef __cplusplus
}
#endif

/* MetroTRK target state (TRK target units). */
typedef struct TRKState {
    u32 GPR[32];
    u32 LR;
    u32 CTR;
    u32 XER;
    u32 MSR;
    u32 DAR;
    u32 DSISR;
    BOOL stopped;
    BOOL inputActivated;
    void* inputPendingPtr;
} TRKState;

/* MetroTRK serial circle buffer (circle-buffer + ddh/gdev cc units). */
typedef struct CircleBuffer {
    u8* get;
    u8* put;
    u8* start;
    u32 size;
    u32 used;
    u32 free;
    s32 section;
} CircleBuffer;

/* debugger comm-function table (0x28; tww TRK_MINNOW_DOLPHIN dolphin_trk_glue.h layout, which InitMetroTRKCommTable
 * fills: ReserveEXI2Port calls post_stop_func, UnreserveEXI2Port pre_continue_func, TRKInitializeIntDrivenUART open_func). */
struct OSContext;
typedef int (*DBCommFunc)(void);
typedef int (*DBCommInitFunc)(void* inputPendingPtrRef, void (*monitorCallback)(s16 interrupt, struct OSContext* context));
typedef int (*DBCommReadFunc)(u8* buf, int length);
typedef int (*DBCommWriteFunc)(const void* data, u32 length);

typedef struct DBCommTable {
    DBCommInitFunc initialize_func;
    DBCommFunc initinterrupts_func;
    DBCommFunc shutdown_func;
    DBCommFunc peek_func;
    DBCommReadFunc read_func;
    DBCommWriteFunc write_func;
    DBCommFunc open_func;
    DBCommFunc close_func;
    DBCommFunc pre_continue_func;
    DBCommFunc post_stop_func;
} DBCommTable;
extern DBCommTable gDBCommTable;

/* the comm drivers InitMetroTRKCommTable installs (tww DDH_Stubs.h / GDEV_Stubs.h / UDP_Stubs.h), in this binary's
 * definitions' forms: src/lib/ddh/main.c, gdev/main.c,
 * UDP_Stubs.c (weak stubs), Hu_IsStub.c (OdemuExi2 DebuggerDriver.h) */
int ddh_cc_initialize(volatile u8** inputPendingPtrRef, void (*monitorCallback)(s32 chan, struct OSContext* context));
int ddh_cc_shutdown(void);
int ddh_cc_open(void);
int ddh_cc_close(void);
int ddh_cc_read(u8* buf, int length);
int ddh_cc_write(const void* data, u32 length);
int ddh_cc_pre_continue(void);
int ddh_cc_post_stop(void);
int ddh_cc_peek(void);
int ddh_cc_initinterrupts(void);
int gdev_cc_initialize(void* inputPendingPtrRef, void* cb);
int gdev_cc_shutdown(void);
int gdev_cc_open(void);
int gdev_cc_close(void);
int gdev_cc_read(u8* buf, int length);
int gdev_cc_write(const void* data, u32 length);
int gdev_cc_pre_continue(void);
int gdev_cc_post_stop(void);
int gdev_cc_peek(void);
int gdev_cc_initinterrupts(void);
int udp_cc_initialize(void* inputPendingPtrRef, void (*monitorCallback)(s16 interrupt, struct OSContext* context));
int udp_cc_shutdown(void);
int udp_cc_open(void);
int udp_cc_close(void);
int udp_cc_read(u8* buf, int length);
int udp_cc_write(const void* data, u32 length);
int udp_cc_peek(void);
int udp_cc_pre_continue(void);
int udp_cc_post_stop(void);
int Hu_IsStub(void);
u8 TRKAccessFile(u8 command, u32 file_handle, u32* length, u8* buffer); /* hand-written trap stub */
int HandleOpenFileSupportRequest(const char* name, u8 mode, u32* handle, int* io_result);
int HandleCloseFileSupportRequest(u32 handle, int* io_result);
int HandlePositionFileSupportRequest(u32 handle, u32* position, u8 mode, int* io_result);

/* MetroTRK exception status (target-access units). */
typedef struct TRKExceptionStatus {
    u32 PC;
    u32 instruction;
    u16 exceptionID;
    u8 pad[2];
    u8 inTRK;
    u8 exceptionDetected;
    u8 padE[2];
} TRKExceptionStatus;

/* the saved processor state (gTRKCPUState, 0x430 bytes), the union of the target units' views: GPR..XER, the Extended1
 * block at 0x1A8 (SR/TBL/TBU .. DEC; MSR at 0x1F8 and DBAT3U at 0x238 are inside it), exceptionID at 0x2F8. */
typedef struct Extended1_PPC {
    u32 SR[16];
    u32 TBL;
    u32 TBU;
    u32 pad48[0x22];
    u32 DEC;
} Extended1_PPC;

typedef struct ProcessorState {
    u32 GPR[32];
    u32 PC;
    u32 LR;
    u32 CR;
    u32 CTR;
    u32 XER;
    u8 pad94[0x1A8 - 0x94];
    union {
        Extended1_PPC Extended1;
        struct {
            u8 pad1A8[0x1F8 - 0x1A8];
            u32 MSR;
            u8 pad1FC[0x238 - 0x1FC];
            u32 DBAT3U;
        };
    };
    u8 pad27C[0x2F8 - 0x27C];
    u32 exceptionID;
    u8 pad2FC[0x430 - 0x2FC];
} ProcessorState;

/* MetroTRK ppc_targimpl.h: which special registers the restore path writes back (set by targimpl.c's register
 * access, read by mpc_7xx_603e.c's TRKRestoreExtended1Block) */
typedef struct ProcessorRestoreFlags_PPC {
    /* 0x00 */ u8 TBR;
    /* 0x01 */ u8 DEC;
    /* 0x02 */ u8 linker_padding[9 - 2];
} ProcessorRestoreFlags_PPC;

/* targimpl.c: the target state, the saved processor state and its restore flags (MetroTRK ppc_targimpl.h) */
extern TRKState gTRKState;
extern u8* gTRKInputPendingPtr; /* serpoll.c */
extern ProcessorState gTRKCPUState;
extern ProcessorRestoreFlags_PPC gTRKRestoreFlags;

/* the MetroTRK event queue (TRK event units). */
typedef struct EventQueue {
    u8 pad[4];
    int fCount;
    int fFirst;
    NubEvent fEventList[2];
    int fEventID;
} EventQueue;

/* the single-step / step-out-of-range state (TRK target units). */
typedef struct TRKStepStatus {
    BOOL active;
    int type;
    u32 count;
    u32 rangeStart;
    u32 rangeEnd;
} TRKStepStatus;

/* an address range the monitor may touch (memmap.h). */
typedef struct memRange {
    u8* start;
    u8* end;
    BOOL readable;
    BOOL writeable;
} memRange;

#endif
