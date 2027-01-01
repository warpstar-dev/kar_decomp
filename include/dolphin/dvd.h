#ifndef _DOLPHIN_DVD_H_
#define _DOLPHIN_DVD_H_

/* Dolphin SDK DVD types (dvd.h). */

#include "types.h"

/* SDK dvd.h command block (incomplete here: the units that look inside keep their view) and its callback */
typedef struct DVDCommandBlock DVDCommandBlock;
typedef void (*DVDCBCallback)(s32 result, DVDCommandBlock* block);

/* the SDK command block and file info (dvd.c / dvdfs.c / fstload.c full copies; the queue units, OS.c, OSReboot.c,
 * lbfile.c and lbaudio_LoadPlaylist had pad views of them: state 0x0C, size 0x30, length 0x34). */
struct DVDCommandBlock {
    /* 0x00 */ DVDCommandBlock* next;
    /* 0x04 */ DVDCommandBlock* prev;
    /* 0x08 */ u32 command;
    /* 0x0C */ s32 state;
    /* 0x10 */ u32 offset;
    /* 0x14 */ u32 length;
    /* 0x18 */ void* addr;
    /* 0x1C */ u32 currTransferSize;
    /* 0x20 */ u32 transferredSize;
    /* 0x24 */ struct DVDDiskID* id;
    /* 0x28 */ DVDCBCallback callback;
    /* 0x2C */ void* userData;
}; /* size 0x30 */

typedef struct DVDFileInfo DVDFileInfo;
typedef void (*DVDCallback)(s32 result, DVDFileInfo* fileInfo);
struct DVDFileInfo {
    /* 0x00 */ DVDCommandBlock cb;
    /* 0x30 */ u32 startAddr;
    /* 0x34 */ u32 length;
    /* 0x38 */ DVDCallback callback;
}; /* size 0x3C */

/* the low-level (dvdlow.c) completion callback: the DI interrupt reason */
typedef void (*DVDLowCallback)(u32 intType);
void defaultOptionalCommandChecker(DVDCommandBlock* block, DVDLowCallback cb);

typedef struct DVDDiskID {
    char gameName[4];
    char company[2];
    u8 diskNumber;
    u8 gameVersion;
    u8 streaming;
    u8 streamingBufSize;
    u8 padding[22];
} DVDDiskID;

typedef struct DVDDriveInfo {
    u16 revisionLevel;
    u16 deviceCode;
    u32 releaseDate;
    u8 padding[24];
} DVDDriveInfo;

typedef struct DVDBB2 {
    u32 bootFilePosition;
    u32 FSTPosition;
    u32 FSTLength;
    u32 FSTMaxLength;
    void* FSTAddress;
    u32 userPosition;
    u32 userLength;
    u32 padding0;
} DVDBB2;

/* SDK dvd.h prototypes */
#ifdef __cplusplus
extern "C" {
#endif
void DVDInit(void);
s32 DVDConvertPathToEntrynum(const char* pathPtr);
DVDDiskID* DVDGetCurrentDiskID(void);
s32 DVDGetDriveStatus(void);
#ifdef __cplusplus
}
#endif

/* more functions of this library */
#ifdef __cplusplus
extern "C" {
#endif

struct OSContext;

s32 DVDCancel(volatile DVDCommandBlock* block);
BOOL DVDCheckDisk(void);
s32 DVDGetCommandBlockStatus(DVDCommandBlock* block);
BOOL DVDGetCurrentDir(char* path, u32 maxlen);
int DVDInquiryAsync(DVDCommandBlock* block, DVDDriveInfo* info, DVDCBCallback callback);
void __DVDPrepareResetAsync(DVDCBCallback callback);
/* dvdfs.c */
extern struct OSThreadQueue __DVDThreadQueue;
extern u32 __DVDLongFileNameFlag;
BOOL DVDLowBreak(void);
void DVDLowReset(void);
int DVDReadAbsAsyncForBS(DVDCommandBlock* block, void* addr, s32 length, s32 offset, DVDCBCallback callback);
int DVDReadDiskID(DVDCommandBlock* block, DVDDiskID* diskID, DVDCBCallback callback);
void DVDReset(void);
void DVDResume(void);
int DVDSetAutoInvalidation(int autoInval);
int __DVDCheckWaitingQueue(void);
void __DVDClearWaitingQueue(void);
int __DVDDequeueWaitingQueue(DVDCommandBlock* block);
void __DVDFSInit(void);
void __DVDInitWA(void);
void __DVDInterruptHandler(s16 unused, struct OSContext* context);
void __DVDLowSetWAType(u32 type, u32 location);
DVDCommandBlock* __DVDPopWaitingQueue(void);
void __DVDPrintFatalMessage(void);
int __DVDPushWaitingQueue(s32 prio, DVDCommandBlock* block);
void __DVDStoreErrorCode(u32 error);
void __fstLoad(void);

/* dvdlow.c (definer forms; DVDLowReset / DVDLowBreak above) */
BOOL DVDLowRead(void* addr, u32 length, u32 offset, DVDLowCallback callback);
BOOL DVDLowSeek(u32 offset, DVDLowCallback callback);
BOOL DVDLowWaitCoverClose(DVDLowCallback callback);
BOOL DVDLowReadDiskID(DVDDiskID* diskID, DVDLowCallback callback);
BOOL DVDLowStopMotor(DVDLowCallback callback);
BOOL DVDLowRequestError(DVDLowCallback callback);
BOOL DVDLowInquiry(DVDDriveInfo* info, DVDLowCallback callback);
BOOL DVDLowAudioStream(u32 subcmd, u32 length, u32 offset, DVDLowCallback callback);
BOOL DVDLowRequestAudioStatus(u32 subcmd, DVDLowCallback callback);
BOOL DVDLowAudioBufferConfig(BOOL enable, u32 size, DVDLowCallback callback);
DVDLowCallback DVDLowClearCallback(void);
/* dvdfs.c file API. */
BOOL DVDFastOpen(s32 entrynum, DVDFileInfo* fileInfo);
BOOL DVDOpen(char* fileName, DVDFileInfo* fileInfo);
BOOL DVDClose(DVDFileInfo* fileInfo);
BOOL DVDReadAsyncPrio(DVDFileInfo* fileInfo, void* addr, s32 length, s32 offset, DVDCallback callback, s32 prio);
s32 DVDReadPrio(DVDFileInfo* fileInfo, void* addr, s32 length, s32 offset, s32 prio);

#ifdef __cplusplus
}
#endif

/* the per-priority waiting queues of dvdqueue.c. */
typedef struct {
    DVDCommandBlock* next;
    DVDCommandBlock* prev;
} DVDQueue;


BOOL DVDCompareDiskID(const DVDDiskID* id1, const DVDDiskID* id2);
int DVDCancelStreamAsync(DVDCommandBlock* block, DVDCBCallback callback);
int DVDReadAbsAsyncPrio(DVDCommandBlock* block, void* addr, s32 length, s32 offset, DVDCBCallback callback, s32 prio);
void cbForStateGettingError(u32 intType);



void cbForStateCheckID1(u32 intType);
void cbForStateCheckID2(u32 intType);
void cbForStateCheckID2a(u32 intType);
void cbForStateCheckID3(u32 intType);


void cbForStateGoToRetry(u32 intType);
void cbForStateReadingFST(u32 intType);
void cbForUnrecoveredError(u32 intType);
void cbForUnrecoveredErrorRetry(u32 intType);
void stateCheckID3(DVDCommandBlock* block);

void stateCheckID2(DVDCommandBlock* block);
void stateCheckID2a(DVDCommandBlock* block);
void stateGettingError(void);
void stateGoToRetry(void);
void stateReadingFST(void);
void stateTimeout(void);

#endif
