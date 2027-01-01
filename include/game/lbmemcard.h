#ifndef GAME_LBMEMCARD_H
#define GAME_LBMEMCARD_H

/* lbmemcard.c: the memory-card save. */

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

s32 lbMemCardReqSave(void); /* 0x80078990 */

/* the rest of lbmemcard.c's functions that other files declare */
s32 lbMemCardNeedsCheck(void);
s32 lbMemCardGetSlotProbeChanged(void);
s32 lbMemCardClearSlotProbeChanged(void);
void lbMemCardReqCheck(void);
void lbMemCardReqDelete(void);
void lbMemCardReqFormat(void);
void fn_80078CB0(s32 arg0);
s32 lbMemCardIsDataLoaded(void);
void lbMemCardSetDataLoaded(s32 loaded);
void lbMemCardWaitIdle(void);
BOOL lbMemCardIsInserted(void);
void lbMemCardWriteEntryByte(s32 idx, s32 off, u8 val);
void fn_lbMemCardLibTest(void);
s32 lbMemCardUpdateSaveStatus(void);
s32 Memcard_GetSaveStatus(void);
void Memcard_SetSaveStatus(s32 status);
s32 lbMemCardGetResult(void);
s32 lbMemCardClearResult(void);
void lbMemCardThink(void);
void lbLoadMcGame(void);
s32 lbMemCardLoadExisting(void);
s32 lbMemCardTryLoad(void);
void lbMemCardResetLoadState(void);
void lbMemCardInit(void);


s32 lbMemCardGetStatus(void);

#ifdef __cplusplus
}
#endif

/* the save-file description (lbmemcard.c and its clones). gcpmemcard.c (lib/gcpmemcard.c) reads the same records:
 * McEntry = one save region (its "region[%2d]" logs), McIcon = the banner / icon setup CARDSetStatus copies into the
 * CARDStat. */
typedef struct {
    s32 size;
    s32 mode;      /* region 0 must be GCP_MemRegionTypeDirect (0) */
    u8* data;
    s32 count;     /* sectors */
    s32 base;      /* first sector index */
    s32 serial[2]; /* per card slot: the serial preload accepted */
    s32 state[2];  /* per card slot: 0 ok, 1 not checked yet, 2 no valid data, 3 valid data beside an old or bad copy */
} McEntry;

typedef struct {
    u8 bannerFormat;
    u8 iconAnim;
    u8 iconFormat[8];
    u8 iconSpeed[8];
    u8 pad12[2];
    void* banner; /* MemCardBanner_01 */
    void* icon;   /* MemCardIcon_01 */
    s32 bannerSize; /* gcpmemcard_CalcIconDataSize: 0x1800 for an RGB5A3 banner, 0xE00 for C8 */
    s32 iconSize;   /* the icon frames: 0x800 each RGB5A3, 0x400 each C8 (+0x200 for the shared C8 palette) */
    s32 regionCount;
    s32 needs_write;                    /* 0x28: set when an icon sector's check fails (vistVerify); writing the changed regions clears it */
} McIcon;

typedef struct {
    char title[0x20];
    char comment[0x20];
    char fileName[0x20];
    McEntry* entries;
    McIcon* icon;
} McDesc;



/* lbMemCardState (.bss 0x805528F8, 0x28): MemcardUnk in the community map (refs/UnclePunch_hoshi memcard.h);
 * save_status = what Memcard_GetSaveStatus / Memcard_SetSaveStatus read and write. */
typedef struct MemcardUnk {
    s32 save_status;
    s32 result;          /* the last gcpmemcard poll result (lbMemCardThink, while a request is pending) */
    s32 var_save_loaded;
    s32 status;
    struct HSD_GObj* save_cam_gobj; /* mnCreateMemIcon */
    s32 save_panel_shown;               /* 0x14: save_cam_gobj's panel is shown */
    s32 save_panel_timer;               /* 0x18: frames it stays shown at least (30 from the show) */
    s32 x1C;
    s32 pending;         /* set before each gcpmemcard_Enqueue* request, cleared once the poll stops returning 0xB */
    char* save_name;
} MemcardUnk;

extern MemcardUnk lbMemCardState;

s32 lbMemCardReqCreate(void);
s32 lbMemCardReqLoad(void);

u32 lbMemCardGetLastResult(void);

#endif
