#ifndef GAME_LBDVD_H
#define GAME_LBDVD_H

/*
 * lbdvd.c (0x80072AD8..0x80073BA0, "free_index != -1"): the file preload cache, .bss 0x80550F68
 * (0x13D0 bytes).  Names follow Melee's PreloadCache / PreloadEntry / GameCache (refs/melee
 * src/melee/lb/types.h); KAR keeps 120 entries of 0x28 bytes (Melee: 80 of 0x1C) and a 0x64-byte
 * game cache.
 */

#include "types.h"
#include "game/lbmemory.h"

/* 0x28: one cached file. */
typedef struct PreloadEntry {
    /* 0x00 */ s8 state;
    /* 0x01 */ s8 type;
    /* 0x02 */ s8 heap;
    /* 0x03 */ s8 load_state;
    /* 0x04 */ u8 flags;
    /* 0x05 */ u8 pad5;
    /* 0x06 */ s16 entry_num;
    /* 0x08 */ s16 load_score;
    /* 0x0A */ u8 padA[2];
    /* 0x0C */ u32 size;
    /* 0x10 */ HSD_AllocEntry* raw_data;
    /* 0x14 */ HSD_AllocEntry* archive;
    /* 0x18 */ s32 effect_index; /* Melee PreloadEntry.effect_index: the request's last argument (lbDvd_80017740 effect_index; PreloadFile.effect_index) */
    /* 0x1C */ char* path; /* the file name (lbDvd_CreatePreloadEntry / lbDvd_PreloadUpdate store it after the request; KAR only) */
    /* 0x20 */ void* addr;              /* raw_data->addr */
    /* 0x24 */ s32 x24;
} PreloadEntry;

/* 0x64 */
typedef struct GameCache {
    /* 0x00 */ s32 stkind; /* Melee GameCache.stkind: lbDvd_SetPreloadGrKind's value (the stadium's map, 0x34 free run, 9
                         * City Trial); lbDvd_PreloadUpdate loads that stage (Preload_StageFiles) unless 0x3B */
                         /* var_hud_set..var_load_input_samples as lbDvd_PreloadUpdate reads them: */
    /* 0x04 */ s32 var_hud_set;         /* which HUD archives are preloaded beside the IfAll1 ones: 2 the IfAll2 set, 3 the IfAll3 set (with var_view_num > 0) */
    /* 0x08 */ s32 var_view_num;
    /* 0x0C */ s32 var_load_ghost_data;
    /* 0x10 */ s32 var_load_input_samples;
    /* 0x14 */ u8 data[0x64 - 0x14];
} GameCache;

/* 0x80: Melee PreloadedGameModeState. */
typedef struct PreloadScene {
    /* 0x00 */ s32 is_heap_persistent[4]; /* Melee PreloadedGameModeState.is_heap_persistent: gmInitHeaps sets [0] / [3]
                                * / [1] / [2] when lbheap_GetStatus(Init / AllA / Stay / Stay2d) == LbHeapStatus_Create,
                                * TopRideSelect_MinorLoad sets [2] too (Melee: [0] / [1] for heaps 2 / 3, the same Init
                                * / Stay); lbDvd_PreloadUpdate tests them per scene kind ([3] also gates
                                * mnPreloadMenuFiles) */
    /* 0x10 */ s32 file_list;           /* 1 / 2 / 3: which of the three PreloadFile lists lbDvd_PreloadUpdate requests, 0 = none (the auto demo sets 1 or 3 by its kind) */
    /* 0x14 */ s32 mode_scene_changes;
    /* 0x18 */ GameCache game_cache;
    /* 0x7C */ s8 topride_course; /* gmPreloadTopRideCourse / CSS_topRide_MinorLoad store gmGetTopRideCourse() through
                                 * lbDvd_SetPreloadTopRideCourse; lbDvd_PreloadUpdate passes it to
                                 * CourseBgDesc_GetBgFile / CourseBgDesc_GetEfFile while >= 0 */
    u8 pad7D[3];
} PreloadScene;

/* 0x13D0 */
typedef struct PreloadCache {
    /* 0x0000 */ s32 persistent_heaps;
    /* 0x0004 */ PreloadScene scene;
    /* 0x0084 */ PreloadScene new_scene;
    /* 0x0104 */ PreloadEntry entries[120];
    /* 0x13C4 */ s32 persistent_heap;
    /* 0x13C8 */ s32 preloaded;
    /* 0x13CC */ s32 x13CC;
} PreloadCache;

extern PreloadCache preloadCache;
/* 0x80499D20, the default scene state (Melee preload_cache_scene) that lbDvd_SetPersistentHeaps copies into
 * preloadCache.scene field by field, per persistent-heap mode */
extern PreloadScene lbDvdDefaultPreloadScene;

/* the disk-error state (.bss 0x80552338 lbDvdDiskError, 0x10). lbDvdInitDiskError clears it to -1;
 * lbDvdPollDiskError stores the polled drive state (DVDGetDriveStatus mapped to 0..5, -1 = no error) in next;
 * lbDvdHandleDiskError / lbDvdDiskErrorThink show error cur (lbErrorText_Draw), prev the one shown before
 * (lbErrorText_Set(prev, cur) on a change), step the step of lbDvdDiskErrorThink (0 start, 1 show, 2 end, -1
 * idle). */
typedef struct LbDvdDiskError {
    /* 0x0 */ s32 prev;             /* the error shown before (lbDvdUpdateDiskError: prev = cur) */
    /* 0x4 */ s32 cur;              /* the error being shown (lbDvdUpdateDiskError: cur = next) */
    /* 0x8 */ s32 step;             /* lbDvdDiskErrorThink's step */
    /* 0xC */ s32 next;             /* the polled drive state (lbDvdPollDiskError) */
} LbDvdDiskError;

#ifdef __cplusplus
extern "C" {
#endif
#ifdef __cplusplus
}
#endif

/* the disk-error message: text is the HSD_SisLib text object lbErrorText_Create creates (lbErrorText_Set sets its
 * lines, lbErrorText_Draw draws it, lbErrorText_Destroy destroys it), dist the gmGetDist() choice
 * lbErrorText_Init stores (0: the Japanese messages and their font size, 1: the English ones). */
typedef struct LbErrorText {
    struct HSD_Text* text;
    s32 dist;
} LbErrorText;

/* one message per drive state (LbDvdDiskError.cur indexes the tables): three lines */
typedef struct LbErrorMessage {
    char* lines[3];
} LbErrorMessage;

#ifdef __cplusplus
extern "C" {
#endif
extern LbErrorText var_lbErrorText;
void lbDvd_ClearMenuFilesAndWait(void); /* 0x80072A68 */
void lbDvd_PreloadUpdate(void); /* 0x80073FBC */
/* more functions of this file */
void lbDvd_OnHeapCompacted(s32 heap);
void* lbDvd_GetPreloadedArchive(s32 entry_num);
PreloadScene* lbDvd_GetPreloadCacheScene(void); /* &preloadCache.scene */

struct Script2;
void lbDvd_FreePreloadEntry(s32 i);
s32 lbDvd_FreeHeapEntries(s32 id);
s32 lbDvd_FreeUnusedEntry(s32 id);
struct HSD_Archive* lbDvd_GetPreloadedFile(const char* name);
void lbDvd_CreatePreloadEntry(s32 a, char* name, s32 c, s32 d, s32 e, s32 f, s32 g, s32 h, s32 i);
s32 lbDvd_PollFilePreload(s32 entry_num);
void lbDvd_WaitFilePreload(s32 entry_num);
s32 lbDvd_PollPreload(u8 flags);
void lbDvd_ResetSceneGameCache(void);
void lbDvd_ClearMenuFiles(void);
BOOL fn_lbDvd_HasDiskError(void);
s32 lbDvdHandleDiskError(void);
s32 lbDvdPollDiskError(void);
s32 lbDvdGetNextDiskError(void);
void lbDvdUpdateDiskError(void);
s32 lbDvdSetDiskErrorStep(void);
s32 lbDvdGetDiskErrorStep(void);

void lbDvd_SetPreloadGrKind(s32 stkind);
void lbDvd_OnPreloadLoaded(s32 key, s32 index, void* value, s32 cancelflag);
s32 lbDvd_SetPreloadLoadState(const char* name, s8 load_state);
s32 lbDvd_GetPreloadLoadState(const char* name);
void* lbDvd_GetPreloadedDataByName(const char* name);
u32 lbDvd_GetPreloadedFileSize(s32 entry_num);
void lbDvd_WaitPreload(u8 flags);
s32 gmResetSystem(s32 arg0);
BOOL lbDvdStepDiskError(void);

struct HSD_GObj;
s32 lbDvd_GetPersistentHeaps(void);
void lbDvd_RequestGhostData(void);
void lbDvd_RequestInputSamples(void);
void lbDvd_FreeUnusedEntriesAndWait(s32 a);
void lbDvd_ResetGameCacheAndWait(void);
void fn_lbDvd_PreloadAirRideDemoFiles(void);
void fn_lbDvd_PreloadCityDemoFiles(void);
void lbDvd_InvalidatePreload(void);
void lbDvd_SetPersistentHeaps(s32 mode);
void lbDvd_InitPreload(void);
void lbDvdInitDiskError(void);
s32 lbDvdDiskErrorThink(void);

void lbDvd_SetPreloadTopRideCourse(s8 topride_course); /* stores the top ride course (gmGetTopRideCourse()) in the preload scene */
void* lbDvd_GetGhostRecorderBuffer(void); /* the preloaded archive 0x7D1 (the replay buffer: ghLoadRecorderBuffer) */
void* lbDvd_GetInputSampleBuffer(void); /* the preloaded archive 0x7D2 (cpInputSampleBuffer: cpInitInputSampleBuffer) */
void lbDvd_CacheNextPreloadEntry(void);

extern PreloadEntry lbDvdEmptyPreloadEntry; /* the empty preload entry */
s32 lbDvd_CompactHeap(s32 id);

void lbDvdCheckDiskError(void);
#ifdef __cplusplus
}
#endif

#endif
