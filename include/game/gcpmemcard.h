#ifndef GAME_GCPMEMCARD_H
#define GAME_GCPMEMCARD_H

/*
 * Prototypes of the gcpmemcard functions.  The fn_gcpmemcard_* names rest on weaker evidence than the plain ones (most come
 * from refs/kar_wj).
 */

#include "types.h"
#include "dolphin/card.h"
#include "game/lbmemcard.h"

void gcpmemcard_AppendLogf(const char*, ...); /* 0x8045B9BC */
s32 gcpmemcard_CalcIconDataSize(McIcon* icon); /* 0x8045C7D4 */

s32 gcpmemcard_GetSlotResult(s32 i);
s32 gcpmemcard_EnqueueCheckSaveSpace(s32 chan, McDesc* desc);
s32 gcpmemcard_EnqueueCreateSaveFile(s32 chan, McDesc* desc);
s32 gcpmemcard_EnqueueDeleteSaveFile(s32 chan, const char* fileName);
s32 gcpmemcard_EnqueueSave(s32 chan, McDesc* desc);
s32 gcpmemcard_EnqueueLoad(s32 chan, McDesc* desc);
s32 gcpmemcard_EnqueueWriteIconTable(s32 chan, McDesc* desc);

/* gcpmemcard.c's state (gcpMemCardWork, .bss 0x17600).  Layout from the users: the request ring (gcpmemcard_Enqueue* / GetActiveWorkerRequest /
 * StepWorkerRequest), the per-slot probe words (PollCardProbeStatus' CARDProbeEx outputs, the getters), InitWorker's
 * mutex loop / stack / slot defaults, the preload tables (gcpmemcard_RefreshRemappedRegionState's "sector2block[%2d] ... serial" logs) and
 * CARDMount's work area. */

/* the worker thread block (gcpMemCardWorkerThread, 0x360, zeroed by gcpmemcard_InitWorkerThreadDefaults);
 * the members after the thread are gcpmemcard_StartWorkerThread's OSCreateThread arguments and probe alarm */
typedef struct GcpMemCardWorker {
    OSThread thread;
    u8* stack;     /* gcpmemcard_SetWorkerStack; OSCreateThread gets stack + stackSize (the top) */
    s32 stackSize;
    s32 priority;  /* gcpmemcard_SetWorkerPriority (0..31, default 15) */
    u16 attr;
    u8 pad326[0x328 - 0x326];
    void* (*func)(void*); /* the thread entry (gcpmemcard_WorkerLoop) */
    u8 pad32C[0x330 - 0x32C];
    OSAlarm alarm; /* periodic alarm running gcpmemcard_ProbeTimerCallback */
    OSTime period; /* the probe alarm's start and period (0xA4CB8 ticks) */
} GcpMemCardWorker;

/* a save sector on the card; the head of region 0 is stored in the same form behind the save descriptor */
typedef struct GcpMemCardSector {
    /* 0x00 */ u8 checksum[0x10]; /* HSD_Checksum of head and data */
    /* 0x10 */ u8 head[0x10];     /* gcpmemcard_DecodeSectorHeader: [0..1] number of the region's block, [2] serial (counts up
                                   * with every save), [3] region (index into McDesc.entries), [4] top 2 bits McEntry.mode, then the
                                   * region's size in 22 bits */
    /* 0x20 */ u8 data[1];        /* to the end of the sector */
} GcpMemCardSector;

/* one queued request (0x50); gcpmemcard_GetActiveWorkerRequest returns &req[rd] */
typedef struct GcpMemCardRequest {
    s32 chan;
    McDesc* desc;
    s32 cmd;           /* StepWorkerRequest's phase switch (0 check space .. 7 write icon table) */
    s32 result;        /* 0xB while queued */
    char fileName[0x20];
    char newName[0x20];
} GcpMemCardRequest;

/* one card slot (0x1C) */
typedef struct GcpMemCardSlot {
    s32 probeResult; /* the last CARDProbeEx result (CARD_RESULT_NOCARD at init) */
    s32 memSize;
    s32 sectorSize;
    s32 changed[2];  /* set when probeResult changes: [0] cleared by the worker after remounting (gcpmemcard_EnsureSaveContextCurrent),
                      * [1] read / cleared by lbmemcard (gcpmemcard_GetSlotProbeChanged / gcpmemcard_SetSlotProbeChanged) */
    s32 result;      /* probeResult as a GCP result code (1 at init) */
    s32 state;       /* gcpmemcard_CheckSaveSpaceStatus after each request (gcpmemcard_SetSlotState) */
} GcpMemCardSlot;

#define GCP_MEMCARD_SECTORS 2043

typedef struct GcpMemCardWork {
    McDesc* desc;                   /* the mounted save */
    GcpMemCardRequest req[16];
    s32 rd;
    s32 wr;
    s32 chan;
    s32 needSectors;                /* gcpmemcard_GetRequiredSectorCount */
    s32 freeSectors;                /* gcpmemcard_GetFreeSectorCount */
    CARDFileInfo fileInfo;
    CARDStat stat;
    s32 lastResult;                 /* 0x598 */
    s32 state;                      /* 0x59C, the running phase (mutex[0]) */
    OSMutex mutex[4];               /* 0x5A0: [0] state, [1] request ring */
    GcpMemCardSlot slot[2];         /* 0x600 */
    s32 workerRunning;              /* 0x638 */
    u8 stack[0x5000];               /* 0x63C, the worker thread's stack */
    s32 sector2block[GCP_MEMCARD_SECTORS]; /* 0x563C */
    s32 serial[GCP_MEMCARD_SECTORS];       /* 0x7628 */
    s32 valid[GCP_MEMCARD_SECTORS];        /* 0x9614 */
    union {                         /* 0xB600, one sector as it goes to the card */
        u8 sectorBuf[0x2000];
        GcpMemCardSector sector;
    };
    u8 workArea[CARD_WORKAREA_SIZE]; /* 0xD600, CARDMount's */
} GcpMemCardWork;

extern GcpMemCardWork gcpMemCardWork;

s32 gcpmemcard_GetSlotProbeResult(s32 i);
s32 gcpmemcard_GetSlotProbeChanged(s32 i);

s32 gcpmemcard_GetState(void);
void gcpmemcard_Init(s32 arg);
void gcpmemcard_FlushLogBuffer(void);

s32 gcpmemcard_MountCheckOpenFile(s32 chan);
s32 gcpmemcard_MountAndCheckCard(s32 chan);
s32 gcpmemcard_PreloadSaveFile(void);
s32 gcpmemcard_GetSectorSize(s32 i);
s32 gcpmemcard_GetFirstChunkSize(McEntry* e, McIcon* icon, s32 ss);
s32 gcpmemcard_GetFirstSectorRoom(McIcon* icon, s32 ss);
void gcpmemcard_RefreshLinearRegionState(s32 region);
void gcpmemcard_RefreshRemappedRegionState(s32 chan);
s32 gcpmemcard_MountCard(s32 chan);
s32 gcpmemcard_CheckCard(s32 chan);
s32 gcpmemcard_OpenCurrentSaveFile(void);
s32 gcpmemcard_FormatCard(void);
s32 gcpmemcard_WriteLinearRegionPayload(s32 i);
s32 gcpmemcard_WriteSingleRegionPayload(s32 x);
s32 gcpmemcard_WriteRegionByMode(s32 i);
s32 gcpmemcard_WriteChangedRegions(void);
s32 fn_gcpmemcard_RewriteAllRegions(void);
s32 gcpmemcard_CloseCurrentSaveFile(s32 chan);
void gcpmemcard_UpdateCardStatus(void);
s32 fn_gcpmemcard_PhaseCheckSaveSpace(void);
s32 gcpmemcard_PhaseFormat(void);
s32 gcpmemcard_PhaseCreateSaveFile(void);
s32 gcpmemcard_PhaseDeleteSaveFile(void);
s32 gcpmemcard_PhaseRenameSaveFile(void);
s32 gcpmemcard_PhaseSave(void);
s32 gcpmemcard_PhaseSaveIcon(void);
s32 gcpmemcard_GetRequestResult(s32 i);
s32 fn_gcpmemcard_RefreshSlotCardStatus(s32 chan);
s32 gcpmemcard_CheckSaveSpaceStatus(void);
s32 gcpmemcard_StepWorkerRequest(void);
u32 gcpmemcard_GetFreeSectorCount(void);
s32 gcpmemcard_GetRequiredSectorCount(void);
void gcpmemcard_SetSlotState(s32 i, s32 state);
GcpMemCardRequest* gcpmemcard_GetActiveWorkerRequest(void);
void* gcpmemcard_WorkerLoop(void* unused);
s32 gcpmemcard_GetSlotContextDirty(s32 i);
void gcpmemcard_SetSlotContextDirty(s32 i, s32 v);
s32 gcpmemcard_PollCardProbeStatus(void);
s32 CeilDiv(s32 a, s32 b);
s32 gcpmemcard_CountPayloadSectorsCeil(s32 a, s32 b);
s32 gcpmemcard_CompareSerial(s32 a, s32 b);
void gcpmemcard_FillBytes(void* dst, u8 v, s32 n);
s32 gcpmemcard_StringLength(const char* s);
void gcpmemcard_SetWorkerPriority(s32 x);
void gcpmemcard_SetWorkerStack(u8* stack, u32 size);
void gcpmemcard_ProbeTimerCallback(OSAlarm* alarm, OSContext* context); /* the worker thread's periodic probe alarm handler */
s32 gcpmemcard_StartWorkerThread(void* arg);
void gcpmemcard_SuspendWorkerThread(void);
void gcpmemcard_ResumeWorkerThread(void);
void gcpmemcard_InitWorkerThreadDefaults(void);
u8 encryptByte(u8 prev, s32 cur);
void gcpmemcard_SetWorkerFunc(void* (*func)(void*));
u8 decryptByte(u8 prev, u8 cur);
void gcpmemcard_CopyBytes(void* dst, void* src, s32 n);


/* more functions of gcpmemcard.c */
s32 gcpmemcard_DecodeSectorHeader(u8* head, s32* region, s32* block, s32* serial, s32* mode, s32* size);
s32 gcpmemcard_RebuildSaveContext(s32 chan, McDesc* desc);
s32 gcpmemcard_EnsureSaveContextCurrent(GcpMemCardRequest* req);
s32 gcpmemcard_CompareBytes(const u8* s1, const u8* s2, s32 n);
void gcpmemcard_CopyString(char* dst, const char* src);
s32 gcpmemcard_VerifySectorChecksum(u8* data, s32 len);
void HSD_Checksum(u8* data, s32 len, void* out);
s32 HSD_Encrypt(u8* data, s32 len);
void gcpmemcard_UpdateIconDataSectorCount(McIcon* icon, s32 ss);
s32 HSD_Decrypt(u8* data, s32 len);
McDesc* gcpmemcard_GetDesc(void);

s32 gcpmemcard_GetLastResult(void);
s32 gcpmemcard_EnqueueFormat(s32 chan);
s32 gcpmemcard_SetSlotProbeChanged(s32 i, s32 v);

#endif
