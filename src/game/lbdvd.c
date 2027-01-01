#include "types.h"
#include "msl/string.h"
#include "dolphin/os/OSInterrupt.h"
#include "dolphin/os/OSError.h"
#include "dolphin/dvd.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/memory.h"
#include "game/lbarchive.h"
#include "game/lbdvd.h"
#include "game/lbheap.h"
#include "game/lbfile.h"
#include "game/efdata.h"
#include "game/ifwork.h"
#include "game/stage.h"
#include "game/a2d_courseperform.h"
#include "game/pltrick.h"
#include "game/mnlib.h"
#include "game/gmglobal.h"

void lbDvd_FreeUnusedEntriesAndWait(s32 a) {
    while (lbDvd_FreeUnusedEntry(a) != 0) {
        lbDvdCheckDiskError();
    }
}

void lbDvd_ClearMenuFilesAndWait(void) {
    lbDvd_ClearMenuFiles();
    while (lbDvd_FreeHeapEntries(6) != 0) {
        lbDvdCheckDiskError();
    }
}

void lbDvd_ResetGameCacheAndWait(void) {
    lbDvd_ResetSceneGameCache();
    while (lbDvd_FreeHeapEntries(4) != 0) {
        lbDvdCheckDiskError();
    }
}

/* the preload cache */
static inline BOOL same(s32 a, int b)
{
    BOOL result = FALSE;
    if (a == b) {
        result = TRUE;
    }
    return result;
}
PreloadScene lbDvdDefaultPreloadScene = { { 0, 0, 0, 0 }, 0, 0, { 59, -1, -1, 0, 0, { 0, 0, 0, 0, 255, 255, 255, 255, 255, 255, 255, 255, 19, 0, 0, 0, 0, 0, 0, 0, 255, 255, 255, 255, 255, 255, 255, 255, 19, 0, 0, 0, 0, 0, 0, 0, 255, 255, 255, 255, 255, 255, 255, 255, 19, 0, 0, 0, 0, 0, 0, 0, 255, 255, 255, 255, 255, 255, 255, 255, 19, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } }, -1, { 0, 0, 0 } };
PreloadEntry lbDvdEmptyPreloadEntry = { 0, 0, 0, 0, 255, 0, -1, 0, { 0, 0 }, 0, 0, 0, 0, 0, 0, 0 };

static PreloadEntry* lbDvd_RequestResourceLoad(s32 type, s32 entry_num, s32 transient_heap, s32 heap, s32 size, s32 load_state,
                          s32 load_score, s32 flags, s32 effect_index)
{
    BOOL intr;
    s32 i;
    PreloadEntry* entry;
    s32 free_index;

    free_index = -1;
    intr = OSDisableInterrupts();
    for (i = 0; i < 120; i++) {
        entry = &preloadCache.entries[i];
        if (entry->state == 0) {
            if (free_index == -1) {
                free_index = i;
            }
        } else if (entry->entry_num == entry_num && same(entry->heap, transient_heap)) {
            if (entry->state == 1) {
                if (entry->load_score < 0) {
                    entry->load_score *= -1;
                    if (entry->load_score <= 8980) {
                        entry->load_score += 10;
                    }
                }
            } else {
                entry->load_score = 9999;
            }
            goto done;
        }
    }
    if (free_index == -1) {
        __assert("lbdvd.c", 0x332, "free_index != -1");
    }
    entry = &preloadCache.entries[free_index];
    entry->state = 1;
    entry->type = type;
    entry->entry_num = entry_num;
    if (lbheap_GetStatus(heap) != LbHeapStatus_Create) {
        OSReport("%d, %d\n", heap, entry_num);
        __assert("lbdvd.c", 0x33B, "0");
    }
    entry->heap = heap;
    entry->size = size;
    entry->archive = NULL;
    entry->raw_data = NULL;
    entry->addr = NULL;
    entry->load_state = load_state;
    entry->load_score = load_score;
    entry->flags = flags;
    entry->effect_index = effect_index;
    entry->path = 0;
    OSRestoreInterrupts(intr);
done:
    return entry;
}

void lbDvd_CreatePreloadEntry(s32 a, char* name, s32 c, s32 d, s32 e, s32 f, s32 g, s32 h, s32 i) {
    lbDvd_RequestResourceLoad(a, DVDConvertPathToEntrynum(lbfile_BuildLocalizedFilename(name)), c, d, e, f, g, h, i)->path = name;
}

void fn_lbDvd_PreloadAirRideDemoFiles(void) {
    PreloadScene* p = lbDvd_GetPreloadCacheScene();
    p->file_list = 1;
    lbDvd_PreloadUpdate();
}

void fn_lbDvd_PreloadCityDemoFiles(void) {
    PreloadScene* p = lbDvd_GetPreloadCacheScene();
    p->file_list = 3;
    lbDvd_PreloadUpdate();
}

static inline void releaseEntry(s32 index)
{
    PreloadEntry* e = &preloadCache.entries[index];

    if (e->archive != NULL) {
        lbheap_Free(e->heap, e->archive->addr);
    }
    if (e->raw_data != NULL) {
        lbheap_Free(e->heap, e->raw_data->addr);
    }
    *e = lbDvdEmptyPreloadEntry;
}

s32 lbDvd_CompactHeap(s32 id)
{
    PreloadEntry* e;
    s32 intr;
    s32 i;
    s32 r;

    intr = (s32)OSDisableInterrupts();
    for (i = 0; i < 120; i++) {
        e = &preloadCache.entries[i];
        if (e->state == 3 && e->heap == id && e->load_score < 0) {
            releaseEntry(i);
        }
    }
    OSRestoreInterrupts(intr);
    preloadCache.persistent_heap = id;
    r = lbheap_Compact(id, lbDvd_OnHeapCompacted, id);
    if (r == 0) {
        preloadCache.persistent_heap = 10;
    }
    return r;
}

void lbDvd_OnHeapCompacted(s32 heap) {
    preloadCache.persistent_heap = 10;
    lbDvd_CacheNextPreloadEntry();
}

static inline void cachePreloadedFile(s32 index)
{
    PreloadEntry* entry = &preloadCache.entries[index];
    s32 result;
    s32 size;

    result = lbDvd_CompactHeap(entry->heap);
    if (result == 0) {
        if (entry->size == 0) {
            entry->size = lbfile_GetSizeByEntrynum(entry->entry_num);
        }
        size = (entry->size + 0x1F) & ~0x1F;
        entry->raw_data = lbheap_Alloc(entry->heap, size);
        entry->addr = entry->raw_data->addr;
        if (entry->type == 2 || entry->type == 3) {
            entry->archive = lbheap_Alloc(entry->heap, 0x44);
        }
        if (entry->raw_data == NULL) {
            lbDvd_OnPreloadLoaded(0, index, 0, 1);
        } else if (entry->type == 0) {
            lbDvd_OnPreloadLoaded(0, index, 0, 0);
        } else {
            entry->state = 2;
            entry->load_score = 9999;
            lbfile_ReadEntrynumAsync(entry->entry_num, entry->raw_data->addr, &entry->size,
                        entry->type == 5 ? 1 : 2, lbDvd_OnPreloadLoaded, (void*)index);
        }
    }
}

void lbDvd_CacheNextPreloadEntry(void)
{
    PreloadEntry* entry;
    s32 file_to_cache;
    s32 file_already_cached;
    s32 max_load_score;
    s32 i;
    s32 enabled;

    file_already_cached = -1;
    max_load_score = 0;
    file_to_cache = -1;

    if (preloadCache.persistent_heap == 10) {
        enabled = (s32)OSDisableInterrupts();
        for (i = 0; i < 120; i++) {
            entry = &preloadCache.entries[i];
            switch (entry->state) {
            case 0:
            case 3:
                break;
            case 2:
                file_already_cached = i;
                break;
            case 1:
                if (entry->load_score > max_load_score) {
                    max_load_score = entry->load_score;
                    file_to_cache = i;
                }
                break;
            }
        }
        (s32)OSRestoreInterrupts(enabled);

        if (file_already_cached == -1 && file_to_cache != -1) {
            cachePreloadedFile(file_to_cache);
        }
    }
}

void lbDvd_OnPreloadLoaded(s32 key, s32 index, void* value, s32 cancelflag)
{
    PreloadEntry* entry = &preloadCache.entries[index];

    if (cancelflag != 0) {
        __assert("lbdvd.c", 0x76D, "0");
    } else {
        entry->state = 3;
    }
    lbDvd_CacheNextPreloadEntry();
}

static inline s32 getLoadState(s32 entry_num)
{
    PreloadEntry* entry;
    s32 i;
    s32 result;
    s32 enabled;

    result = 3;
    enabled = (s32)OSDisableInterrupts();
    for (i = 0; i < 120; i++) {
        entry = &preloadCache.entries[i];
        if (entry->state != 0 && entry->entry_num == entry_num) {
            result = entry->load_state;
            break;
        }
    }
    (s32)OSRestoreInterrupts(enabled);
    return result;
}

s32 lbDvd_GetPreloadLoadState(const char* name)
{
    return getLoadState(DVDConvertPathToEntrynum(lbfile_BuildLocalizedFilename((char*)name)));
}

static inline s32 setLoadState(s32 entry_num, s8 load_state)
{
    PreloadEntry* entry;
    s32 i;
    s32 result;
    s32 enabled;

    result = 0;
    enabled = (s32)OSDisableInterrupts();
    for (i = 0; i < 120; i++) {
        entry = &preloadCache.entries[i];
        if (entry->state != 0 && entry->entry_num == entry_num) {
            entry->load_state = load_state;
            result = 1;
            break;
        }
    }
    (s32)OSRestoreInterrupts(enabled);
    return result;
}

s32 lbDvd_SetPreloadLoadState(const char* name, s8 load_state)
{
    return setLoadState(DVDConvertPathToEntrynum(lbfile_BuildLocalizedFilename((char*)name)), load_state);
}

u32 lbDvd_GetPreloadedFileSize(s32 entry_num)
{
    PreloadEntry* entry;
    s32 i;
    u32 result;
    s32 enabled;

    enabled = (s32)OSDisableInterrupts();
    for (i = 0; i < 120; i++) {
        entry = &preloadCache.entries[i];
        if (entry->state != 0 && entry->load_score > 0 && entry->entry_num == entry_num) {
            break;
        }
    }
    if (i == 120) {
        result = 0;
    } else {
        result = entry->size;
    }
    (s32)OSRestoreInterrupts(enabled);
    return result;
}

void* lbDvd_GetPreloadedArchive(s32 entry_num)
{
    PreloadEntry* entry;
    s32 i;
    s32 enabled;
    s8 type;

    enabled = (s32)OSDisableInterrupts();
    for (i = 0; i < 120; i++) {
        entry = &preloadCache.entries[i];
        if (entry->state != 0 && entry->load_score > 0 && entry->entry_num == entry_num) {
            break;
        }
    }
    if (i == 120) {
        (s32)OSRestoreInterrupts(enabled);
        return NULL;
    }
    if (entry->state == 1) {
        entry->load_score = 8980;
    }
    (s32)OSRestoreInterrupts(enabled);
    lbDvd_WaitFilePreload(entry_num);
    if (entry->load_state == 1) {
        PreloadEntry* entry = &preloadCache.entries[i];
        type = entry->type;
        switch (type) {
        case 0:
        case 1:
        case 3:
            break;
        case 2:
            lbArchive_InitializeDAT(entry->archive->addr, entry->raw_data->addr, entry->size);
            break;
        case 5:
            goto skip;
        default:
            __assert("lbdvd.c", 0x796, "0");
            break;
        }
        entry->load_state = 2;
    }
skip:
    if (entry->archive) {
        return entry->archive->addr;
    }
    return entry->raw_data->addr;
}

struct HSD_Archive* lbDvd_GetPreloadedFile(const char* name)
{
    PreloadEntry* entry;
    s32 i;
    s32 entry_num;
    s32 enabled;
    s8 type;

    entry_num = DVDConvertPathToEntrynum(lbfile_BuildLocalizedFilename((char*)name));
    enabled = (s32)OSDisableInterrupts();
    for (i = 0; i < 120; i++) {
        entry = &preloadCache.entries[i];
        if (entry->state != 0 && entry->load_score > 0 && entry->entry_num == entry_num) {
            break;
        }
    }
    if (i == 120) {
        (s32)OSRestoreInterrupts(enabled);
        return NULL;
    }
    if (entry->state == 1) {
        entry->load_score = 8980;
    }
    (s32)OSRestoreInterrupts(enabled);
    lbDvd_WaitFilePreload(entry_num);
    if (entry->load_state == 1) {
        PreloadEntry* entry = &preloadCache.entries[i];
        type = entry->type;
        switch (type) {
        case 0:
        case 1:
        case 3:
            break;
        case 2:
            lbArchive_InitializeDAT(entry->archive->addr, entry->raw_data->addr, entry->size);
            break;
        case 5:
            goto skip;
        default:
            __assert("lbdvd.c", 0x796, "0");
            break;
        }
        entry->load_state = 2;
    }
skip:
    if (entry->archive) {
        return entry->archive->addr;
    }
    return entry->raw_data->addr;
}

static inline void* getData(s32 entry_num)
{
    PreloadEntry* entry;
    s32 i;
    s32 enabled;
    void* data;

    enabled = (s32)OSDisableInterrupts();
    for (i = 0; i < 120; i++) {
        entry = &preloadCache.entries[i];
        if (entry->state != 0 && entry->load_score > 0 && entry->entry_num == entry_num) {
            break;
        }
    }
    if (i == 120) {
        (s32)OSRestoreInterrupts(enabled);
        data = NULL;
    } else {
        if (entry->state == 1 && entry->heap != 3) {
            entry->load_score = 8980;
        }
        (s32)OSRestoreInterrupts(enabled);
        lbDvd_WaitFilePreload(entry_num);
        data = entry->raw_data->addr;
        if ((u32)data < 0x80000000) {
            data = HSD_Alloc((entry->size + 0x1F) & ~0x1F);
            lbfile_CopyARAMToDRAM(entry->raw_data->addr, data, (entry->size + 0x1F) & ~0x1F, 1);
        }
    }
    return data;
}

void* lbDvd_GetPreloadedDataByName(const char* name)
{
    return getData(DVDConvertPathToEntrynum(lbfile_BuildLocalizedFilename((char*)name)));
}

PreloadScene* lbDvd_GetPreloadCacheScene(void)
{
    return &preloadCache.scene;
}

void lbDvd_InvalidatePreload(void)
{
    preloadCache.scene.mode_scene_changes = preloadCache.new_scene.mode_scene_changes + 1;
}

/* Preload list entries: the fields feed the lbDvd_RequestResourceLoad parameters of the same names (flags is
 * stored to PreloadEntry.flags; effect_index is its last argument, stored to PreloadEntry.effect_index).  PreloadFile is
 * Melee lbdvd.c's struct PreloadFile {type, name, effect_index} (preloadFile -> lbDvd_80017740). */
typedef struct PreloadFile { u8 type; u8 pad[3]; char* path; s32 effect_index; } PreloadFile;
typedef struct E16 { s32 load_score; u8 flags; u8 type; u8 pad[2]; char* path; s32 effect_index; } E16;
typedef struct E20 { s32 load_score; u8 flags; u8 type; u8 pad[2]; char* path; s32 effect_index; s32 load_state; } E20;

static inline void mark(void) {
    PreloadEntry* s;
    s32 i;
    s32 lvl2;
    lvl2 = OSDisableInterrupts();
    for (i = 0; i < 120; i++) {
        s = &preloadCache.entries[i];
        if (s->state != 0 && s->load_score > 0) {
            s->load_score *= -1;
        }
    }
    OSRestoreInterrupts(lvl2);
}

/* ask for a file by its name */
static inline void preloadFile(u8 type, char* path, s8 heap, s8 next_heap, s32 size, s32 load_state, s32 load_score, u8 flags, s32 effect_index)
{
    s32 entry_num = DVDConvertPathToEntrynum(lbfile_BuildLocalizedFilename(path));
    lbDvd_RequestResourceLoad(type, entry_num, heap, next_heap, size, load_state, load_score, flags, effect_index)->path = path;
}

/* the files kept on LbHeapKind_Init */
static inline void preloadCommonFiles(void)
{
    PreloadFile files[5] = {
        { 2, { 0 }, "LbRumble.dat", 0 },
        { 2, { 0 }, "Stage.dat", 0 },
        { 2, { 0 }, "GmData.dat", 0 },
        { 2, { 0 }, "LbMcGame.dat", 0 },
        { 2, { 0 }, "MnMemIconAll.dat", 0 },
    };
    if (preloadCache.new_scene.is_heap_persistent[0] != 0) {
        u32 i;

        for (i = 0; i < 5; i++) {
            preloadFile(files[i].type, files[i].path, 2, 2, 0, 1, 0xA, 0x80, files[i].effect_index);
        }
    }
}

/* the three file sets PreloadScene.file_list picks from: the Air Ride demo's (fn_lbDvd_PreloadAirRideDemoFiles), the city
 * demo's (fn_lbDvd_PreloadCityDemoFiles) and the Top Ride files */
static inline void preloadAirRideDemoFiles(void)
{
    PreloadFile files[32] = {
        { 5, { 0 }, "PlData.dat", 0 },
        { 5, { 0 }, "Enemy.dat", 0 },
        { 5, { 0 }, "LbBgFlash.dat", 0 },
        { 5, { 0 }, "DbCommon.dat", 0 },
        { 5, { 0 }, "CmCommon.dat", 0 },
        { 5, { 0 }, "RdCommon.dat", 0 },
        { 5, { 0 }, "ItCommon.dat", 0 },
        { 5, { 0 }, "GrCommon.dat", 0 },
        { 5, { 0 }, "YkCommon.dat", 0 },
        { 5, { 0 }, "WnCommon.dat", 0 },
        { 5, { 0 }, "VcCommon.dat", 0 },
        { 5, { 0 }, "RdKirby.dat", 0 },
        { 5, { 0 }, "IfAll1c.dat", 0 },
        { 5, { 0 }, "EfCommon.dat", 0 },
        { 5, { 0 }, "EfPtclVehicle.dat", 0 },
        { 5, { 0 }, "EmBroomData.dat", 0 },
        { 5, { 0 }, "EmBrontData.dat", 0 },
        { 5, { 0 }, "EmScarfyData.dat", 0 },
        { 5, { 0 }, "EmSwordData.dat", 0 },
        { 5, { 0 }, "EmCappyData.dat", 0 },
        { 5, { 0 }, "EmWheelieData.dat", 0 },
        { 5, { 0 }, "EmElephantData.dat", 0 },
        { 5, { 0 }, "EmNoddyData.dat", 0 },
        { 5, { 0 }, "EmChillyData.dat", 0 },
        { 5, { 0 }, "EmFlappyData.dat", 0 },
        { 5, { 0 }, "EmPlasmaData.dat", 0 },
        { 5, { 0 }, "EmGordoData.dat", 0 },
        { 5, { 0 }, "EmBombboneData.dat", 0 },
        { 5, { 0 }, "EmPichicriData.dat", 0 },
        { 5, { 0 }, "EmDaylData.dat", 0 },
        { 5, { 0 }, "EmWalkyData.dat", 0 },
        { 5, { 0 }, "EmDeeData.dat", 0 },
    };
    u32 i;

    for (i = 0; i < 32; i++) {
        preloadFile(files[i].type, files[i].path, 6, 6, 0, 1, 0xA, 0x80, files[i].effect_index);
    }
}

static inline void preloadCityDemoFiles(void)
{
    PreloadFile files[29] = {
        { 5, { 0 }, "PlData.dat", 0 },
        { 5, { 0 }, "Enemy.dat", 0 },
        { 5, { 0 }, "LbBgFlash.dat", 0 },
        { 5, { 0 }, "DbCommon.dat", 0 },
        { 5, { 0 }, "CmCommon.dat", 0 },
        { 5, { 0 }, "RdCommon.dat", 0 },
        { 5, { 0 }, "ItCommon.dat", 0 },
        { 5, { 0 }, "GrCommon.dat", 0 },
        { 5, { 0 }, "YkCommon.dat", 0 },
        { 5, { 0 }, "WnCommon.dat", 0 },
        { 5, { 0 }, "VcCommon.dat", 0 },
        { 5, { 0 }, "RdKirby.dat", 0 },
        { 5, { 0 }, "IfAll1c.dat", 0 },
        { 5, { 0 }, "EfCommon.dat", 0 },
        { 5, { 0 }, "EfPtclVehicle.dat", 0 },
        { 5, { 0 }, "VcStar.dat", 0 },
        { 5, { 0 }, "VcStarDevil.dat", 0 },
        { 5, { 0 }, "VcStarFlight.dat", 0 },
        { 5, { 0 }, "VcStarFormula.dat", 0 },
        { 5, { 0 }, "VcStarHeavy.dat", 0 },
        { 5, { 0 }, "VcStarJet.dat", 0 },
        { 5, { 0 }, "VcStarLight.dat", 0 },
        { 5, { 0 }, "VcStarNormal.dat", 0 },
        { 5, { 0 }, "VcStarRocket.dat", 0 },
        { 5, { 0 }, "VcStarRuins.dat", 0 },
        { 5, { 0 }, "VcStarSlick.dat", 0 },
        { 5, { 0 }, "VcStarTurbo.dat", 0 },
        { 5, { 0 }, "VcStarWagon.dat", 0 },
        { 5, { 0 }, "VcStarWing.dat", 0 },
    };
    u32 i;

    for (i = 0; i < 29; i++) {
        preloadFile(files[i].type, files[i].path, 6, 6, 0, 1, 0xA, 0x80, files[i].effect_index);
    }
}

static inline void preloadTopRideCommonFiles(void)
{
    PreloadFile files[5] = {
        { 1, { 0 }, "A2Item.dat", 0 },
        { 1, { 0 }, "A2Kirby.dat", 0 },
        { 1, { 0 }, "A2Texture.dat", 0 },
        { 1, { 0 }, "A2Window.dat", 0 },
        { 1, { 0 }, "A2Info.dat", 0 },
    };
    u32 i;

    for (i = 0; i < 5; i++) {
        preloadFile(files[i].type, files[i].path, 6, 6, 0, 1, 0xA, 0x80, files[i].effect_index);
    }
}

static inline void preloadFileList(void)
{
    if (preloadCache.new_scene.file_list != 0) {
        switch (preloadCache.new_scene.file_list) {
        case 1:
            preloadAirRideDemoFiles();
            break;
        case 3:
            preloadCityDemoFiles();
            break;
        case 2:
            preloadTopRideCommonFiles();
            break;
        }
    }
}

/* the files the 3D modes keep on LbHeapKind_Stay */
static inline void preloadPlayFiles(void)
{
    PreloadFile files[11] = {
        { 2, { 0 }, "PlData.dat", 0 },
        { 2, { 0 }, "Enemy.dat", 0 },
        { 2, { 0 }, "LbBgFlash.dat", 0 },
        { 2, { 0 }, "DbCommon.dat", 0 },
        { 2, { 0 }, "CmCommon.dat", 0 },
        { 2, { 0 }, "RdCommon.dat", 0 },
        { 2, { 0 }, "ItCommon.dat", 0 },
        { 2, { 0 }, "GrCommon.dat", 0 },
        { 2, { 0 }, "YkCommon.dat", 0 },
        { 2, { 0 }, "WnCommon.dat", 0 },
        { 2, { 0 }, "VcCommon.dat", 0 },
    };
    if (preloadCache.new_scene.is_heap_persistent[1] != 0) {
        u32 i;

        for (i = 0; i < 11; i++) {
            preloadFile(files[i].type, files[i].path, 3, 3, 0, 1, 2, 0x40, files[i].effect_index);
        }
        ifPreloadIfAll();
        efPreloadCommon();
        efPreloadPtclVehicle();
    }
}

/* the rider's motion files and the machine files: no function that used them is left in the game */
static const char* const rdKirbyFiles[5] = { "RdKirbyMotionDemo.dat", "RdKirbyMotion.dat", "RdKirbyMotionWalk.dat", "RdKirbyAbility.dat", NULL };
static const E16 vcFiles[4] = {
    { 1, 0x02, 2, { 0 }, "VcStar.dat", 0 },
    { 1, 0x02, 2, { 0 }, "VcWheel.dat", 0 },
    { 1, 0x02, 2, { 0 }, "VcWingKirby.dat", 0 },
    { 1, 0x02, 2, { 0 }, "VcWheelKirby.dat", 0 },
};

/* what the Top Ride major (5) needs of the 3D modes' files and its courses' effects, on LbHeapKind_AllA */
static inline void preloadTopRideModeFiles(void)
{
    E20 files[21] = {
        { 2, 0x20, 5, { 0 }, "PlData.dat", 0, 1 },
        { 2, 0x20, 5, { 0 }, "LbBgFlash.dat", 0, 1 },
        { 2, 0x20, 5, { 0 }, "CmCommon.dat", 0, 1 },
        { 2, 0x20, 5, { 0 }, "RdCommon.dat", 0, 1 },
        { 2, 0x20, 5, { 0 }, "ItCommon.dat", 0, 1 },
        { 2, 0x20, 5, { 0 }, "GrCommon.dat", 0, 1 },
        { 2, 0x20, 5, { 0 }, "VcCommon.dat", 0, 1 },
        { 2, 0x20, 5, { 0 }, "EfPtclVehicle.dat", 0, 0 },
        { 2, 0x20, 5, { 0 }, "EfPtclMenu.dat", 0, 0 },
        { 2, 0x20, 5, { 0 }, "RdKirby.dat", 0, 1 },
        { 2, 0x20, 5, { 0 }, "RdKirbyMotionDemo.dat", 0, 1 },
        { 2, 0x20, 5, { 0 }, "VcStar.dat", 0, 1 },
        { 2, 0x20, 5, { 0 }, "VcStarFree.dat", 0, 1 },
        { 2, 0x20, 5, { 0 }, "A2EfBg00.dat", 0, 1 },
        { 2, 0x20, 5, { 0 }, "A2EfBg01.dat", 0, 1 },
        { 2, 0x20, 5, { 0 }, "A2EfBg03.dat", 0, 1 },
        { 2, 0x20, 5, { 0 }, "A2EfBg04.dat", 0, 1 },
        { 2, 0x20, 5, { 0 }, "A2EfBg05.dat", 0, 1 },
        { 2, 0x20, 5, { 0 }, "A2EfBg08.dat", 0, 1 },
        { 2, 0x20, 5, { 0 }, "A2EfBg0A.dat", 0, 1 },
        { 2, 0x20, 5, { 0 }, "A2EfCom.dat", 0, 1 },
    };
    if (gmGetCurrentMajor() == 5 && preloadCache.new_scene.is_heap_persistent[3] != 0) {
        u32 i;

        for (i = 0; i < 21; i++) {
            preloadFile(files[i].type, files[i].path, 6, 6, 0, files[i].load_state, files[i].load_score, files[i].flags, files[i].effect_index);
        }
    }
}

/* the Top Ride files kept on LbHeapKind_Stay2d */
static inline void preloadTopRideFiles(void)
{
    E16 files[5] = {
        { 2, 0x20, 1, { 0 }, "A2Item.dat", 0 },
        { 2, 0x20, 1, { 0 }, "A2Kirby.dat", 0 },
        { 2, 0x20, 1, { 0 }, "A2Texture.dat", 0 },
        { 2, 0x20, 1, { 0 }, "A2Window.dat", 0 },
        { 2, 0x20, 1, { 0 }, "A2Info.dat", 0 },
    };
    if (preloadCache.new_scene.is_heap_persistent[2] != 0) {
        u32 i;

        for (i = 0; i < 5; i++) {
            preloadFile(files[i].type, files[i].path, 7, 7, 0, 1, files[i].load_score, files[i].flags, files[i].effect_index);
        }
    }
}

/* the Top Ride course's ground file (its effect file is looked up only) */
static inline void preloadCourseFiles(PreloadScene* scene)
{
    char* files[2];
    if (scene->topride_course >= 0) {
        files[0] = CourseBgDesc_GetBgFile(scene->topride_course);
        files[1] = CourseBgDesc_GetEfFile(scene->topride_course);
        preloadFile(1, files[0], 8, 8, 0, 0, 2, 0x20, 0);
    }
}

static inline void sweep(void) {
    PreloadEntry* s;
    s32 i;
    s32 lvl2;
    lvl2 = OSDisableInterrupts();
    for (i = 0; i < 120; i++) {
        s = &preloadCache.entries[i];
        if (s->load_score < 0) {
            if (s->state == 1) {
                if (s->archive != NULL) {
                    lbheap_Free(s->heap, s->archive->addr);
                }
                if (s->raw_data != NULL) {
                    lbheap_Free(s->heap, s->raw_data->addr);
                }
                *s = lbDvdEmptyPreloadEntry;
            } else if (s->state == 4) {
                s->state = 3;
            }
        }
    }
    OSRestoreInterrupts(lvl2);
}

void lbDvd_PreloadUpdate(void)
{
    s32 lvl;
    PreloadScene* req;
    PreloadScene* cur;

    cur = &preloadCache.new_scene;
    req = &preloadCache.scene;
    if (memcmp(&preloadCache.new_scene, &preloadCache.scene, 0x80) != 0) {
        *cur = *req;
        lvl = OSDisableInterrupts();
        mark();
        switch (preloadCache.persistent_heaps) {
        case 0:
            break;
        case 1:
            preloadCommonFiles();
            break;
        case 2:
            preloadCommonFiles();
            preloadFileList();
            break;
        case 3:
            preloadCommonFiles();
            preloadPlayFiles();
            if (preloadCache.new_scene.is_heap_persistent[3] != 0) {
                mnPreloadMenuFiles();
            }
            break;
        case 4:
        case 5:
            preloadCommonFiles();
            preloadPlayFiles();
            {
                PreloadCache* p = &preloadCache;
                if (p->new_scene.game_cache.var_load_input_samples != 0) {
                    lbDvd_RequestResourceLoad(0, 0x7D2, 4, 4, 0x28000, 0, 0x64, 0x20, 0);
                }
                if (p->new_scene.game_cache.var_load_ghost_data != 0) {
                    lbDvd_RequestResourceLoad(0, 0x7D1, 4, 4, 0x14000, 0, 0x64, 0x20, 0);
                }
                if (p->new_scene.game_cache.var_view_num > 0) {
                    ifPreloadIfAllArchives(p->new_scene.game_cache.var_view_num, p->new_scene.game_cache.var_hud_set);
                }
                if (p->new_scene.game_cache.stkind != 0x3B) {
                    Preload_StageFiles(p->new_scene.game_cache.stkind);
                }
            }
            Preload_LoadEntries();
            if (preloadCache.new_scene.is_heap_persistent[3] != 0) {
                mnPreloadMenuFiles();
            }
            break;
        case 6:
            preloadCommonFiles();
            preloadTopRideFiles();
            preloadCourseFiles(req);
            preloadTopRideModeFiles();
            if (preloadCache.new_scene.is_heap_persistent[3] != 0) {
                mnPreloadMenuFiles();
            }
            break;
        case 7:
            preloadCommonFiles();
            preloadPlayFiles();
            preloadTopRideFiles();
            if (preloadCache.new_scene.is_heap_persistent[3] != 0) {
                mnPreloadMenuFiles();
            }
            break;
        }
        sweep();
        lbDvd_CacheNextPreloadEntry();
        OSRestoreInterrupts(lvl);
    }
}

s32 lbDvd_PollFilePreload(s32 entry_num)
{
    s32 result = 0;
    PreloadEntry* entry;
    s32 i;

    s32 enabled = (s32)OSDisableInterrupts();
    PreloadEntry* other;
    s32 j;
    BOOL has_pending_entry;
    BOOL has_stale_entry;

    for (i = 0; i < 120; i++) {
        entry = &preloadCache.entries[i];
        if (entry->state == 0) {
            continue;
        }
        if (entry->load_score <= 0) {
            continue;
        }
        if (entry->entry_num != entry_num) {
            continue;
        }
        if (entry->heap == preloadCache.persistent_heap) {
            result = 1;
            break;
        }

        switch (entry->state) {
        case 1:
        case 2:
            result = 1;
            break;
        case 3:
            has_stale_entry = FALSE;
            has_pending_entry = FALSE;
            for (j = 0; j < 120; j++) {
                other = &preloadCache.entries[j];
                if (other->state == 1 && other->heap == entry->heap &&
                    other->load_score > 0)
                {
                    has_pending_entry = TRUE;
                }
                if ((other->state == 2 || other->state == 3) &&
                    other->heap == entry->heap && other->load_score < 0)
                {
                    has_stale_entry = TRUE;
                }
            }
            if (has_pending_entry && has_stale_entry) {
                result = 1;
                break;
            }
            entry->state = 4;
            entry->load_score = 0x270F;
        case 4:
            result = 2;
            break;
        default:
            continue;
        }
        break;
    }

    (s32)OSRestoreInterrupts(enabled);
    return result;
}

void lbDvd_WaitFilePreload(s32 entry_num)
{
    while (lbDvd_PollFilePreload(entry_num) == 1) {
        lbDvdCheckDiskError();
    }
}

s32 lbDvd_PollPreload(u8 flags)
{
    PreloadEntry* other;
    s32 j;
    BOOL has_pending_entry;
    BOOL has_stale_entry;
    s32 result = 0;
    PreloadEntry* entry;
    s32 enabled = (s32)OSDisableInterrupts();
    s32 i;

    for (i = 0; i < 120; i++) {
        entry = &preloadCache.entries[i];
        if (entry->state == 0) {
            continue;
        }
        if (entry->load_score <= 0) {
            continue;
        }
        if (!(entry->flags & flags)) {
            continue;
        }

        if (entry->heap == preloadCache.persistent_heap) {
            result = 1;
            break;
        }

        switch (entry->state) {
        case 1:
        case 2:
            result = 1;
            break;
        case 3:
            has_stale_entry = FALSE;
            has_pending_entry = FALSE;
            for (j = 0; j < 120; j++) {
                other = &preloadCache.entries[j];
                if (other->state == 1 && other->heap == entry->heap &&
                    other->load_score > 0)
                {
                    has_pending_entry = TRUE;
                }
                if ((other->state == 2 || other->state == 3) &&
                    other->heap == entry->heap && other->load_score < 0)
                {
                    has_stale_entry = TRUE;
                }
            }
            if (has_pending_entry && has_stale_entry) {
                result = 1;
                break;
            }
            entry->state = 4;
            entry->load_score = 0x270F;
        case 4:
            result = 2;
            continue;
        default:
            continue;
        }
        break;
    }

    (s32)OSRestoreInterrupts(enabled);
    return result;
}

void lbDvd_WaitPreload(u8 flags)
{
    while (lbDvd_PollPreload(flags) == 1) {
        lbDvdCheckDiskError();
    }
}

void lbDvd_ResetSceneGameCache(void)
{
    Preload_ClearEntries();
    preloadCache.scene.game_cache = lbDvdDefaultPreloadScene.game_cache;
}

void lbDvd_ClearMenuFiles(void)
{
    mnClearPreloadMenuFiles();
    preloadCache.scene.is_heap_persistent[3] = lbDvdDefaultPreloadScene.is_heap_persistent[3];
}

s32 var_lbDvdPersistentHeapKinds[2] = { LbHeapKind_AllM, LbHeapKind_AllA };

static inline void waitDone(s32 id) {
    while (lbDvd_FreeHeapEntries(id)) {
        lbDvdCheckDiskError();
    }
}

#define waitFor(id)                 \
    if (lbheap_GetReqDisable(id) == 1) {     \
        waitDone(id);               \
    }

void lbDvd_SetPersistentHeaps(s32 mode) {
    u32 i;

    if (preloadCache.persistent_heaps != mode) {
        preloadCache.scene.mode_scene_changes = preloadCache.new_scene.mode_scene_changes + 1;
    }
    preloadCache.persistent_heaps = mode;
    lbheap_SetReqDisable(LbHeapKind_Init, 1);
    lbheap_SetReqDisable(LbHeapKind_Stay, 1);
    for (i = 0; i < 2; i++) {
        lbheap_SetReqDisable(var_lbDvdPersistentHeapKinds[i], 1);
    }
    lbheap_SetReqDisable(LbHeapKind_Net, 1);
    lbheap_SetReqDisable(LbHeapKind_Stay2d, 1);
    lbheap_SetReqDisable(LbHeapKind_All2d, 1);
    switch (preloadCache.persistent_heaps) {
    case 0:
        preloadCache.scene.is_heap_persistent[0] = lbDvdDefaultPreloadScene.is_heap_persistent[0];
        preloadCache.scene.is_heap_persistent[1] = lbDvdDefaultPreloadScene.is_heap_persistent[1];
        Preload_ClearEntries();
        preloadCache.scene.game_cache = lbDvdDefaultPreloadScene.game_cache;
        mnClearPreloadMenuFiles();
        preloadCache.scene.is_heap_persistent[3] = lbDvdDefaultPreloadScene.is_heap_persistent[3];
        preloadCache.scene.file_list = lbDvdDefaultPreloadScene.file_list;
        preloadCache.scene.is_heap_persistent[2] = lbDvdDefaultPreloadScene.is_heap_persistent[2];
        preloadCache.scene.topride_course = lbDvdDefaultPreloadScene.topride_course;
        break;
    case 1:
        lbheap_SetReqDisable(LbHeapKind_Init, 0);
        preloadCache.scene.is_heap_persistent[1] = lbDvdDefaultPreloadScene.is_heap_persistent[1];
        Preload_ClearEntries();
        preloadCache.scene.game_cache = lbDvdDefaultPreloadScene.game_cache;
        mnClearPreloadMenuFiles();
        preloadCache.scene.is_heap_persistent[3] = lbDvdDefaultPreloadScene.is_heap_persistent[3];
        preloadCache.scene.file_list = lbDvdDefaultPreloadScene.file_list;
        preloadCache.scene.is_heap_persistent[2] = lbDvdDefaultPreloadScene.is_heap_persistent[2];
        preloadCache.scene.topride_course = lbDvdDefaultPreloadScene.topride_course;
        break;
    case 2:
        lbheap_SetReqDisable(LbHeapKind_Init, 0);
        preloadCache.scene.is_heap_persistent[1] = lbDvdDefaultPreloadScene.is_heap_persistent[1];
        Preload_ClearEntries();
        preloadCache.scene.game_cache = lbDvdDefaultPreloadScene.game_cache;
        lbheap_SetReqDisable(LbHeapKind_AllA, 0);
        preloadCache.scene.is_heap_persistent[2] = lbDvdDefaultPreloadScene.is_heap_persistent[2];
        preloadCache.scene.topride_course = lbDvdDefaultPreloadScene.topride_course;
        break;
    case 3:
        lbheap_SetReqDisable(LbHeapKind_Init, 0);
        lbheap_SetReqDisable(LbHeapKind_Stay, 0);
        Preload_ClearEntries();
        preloadCache.scene.game_cache = lbDvdDefaultPreloadScene.game_cache;
        lbheap_SetReqDisable(LbHeapKind_AllA, 0);
        preloadCache.scene.file_list = lbDvdDefaultPreloadScene.file_list;
        preloadCache.scene.is_heap_persistent[2] = lbDvdDefaultPreloadScene.is_heap_persistent[2];
        preloadCache.scene.topride_course = lbDvdDefaultPreloadScene.topride_course;
        break;
    case 4:
        lbheap_SetReqDisable(LbHeapKind_Init, 0);
        lbheap_SetReqDisable(LbHeapKind_Stay, 0);
        for (i = 0; i < 2; i++) {
            lbheap_SetReqDisable(var_lbDvdPersistentHeapKinds[i], 0);
        }
        preloadCache.scene.file_list = lbDvdDefaultPreloadScene.file_list;
        preloadCache.scene.is_heap_persistent[2] = lbDvdDefaultPreloadScene.is_heap_persistent[2];
        preloadCache.scene.topride_course = lbDvdDefaultPreloadScene.topride_course;
        break;
    case 5:
        lbheap_SetReqDisable(LbHeapKind_Init, 0);
        lbheap_SetReqDisable(LbHeapKind_Stay, 0);
        for (i = 0; i < 2; i++) {
            lbheap_SetReqDisable(var_lbDvdPersistentHeapKinds[i], 0);
        }
        lbheap_SetReqDisable(LbHeapKind_Net, 0);
        preloadCache.scene.file_list = lbDvdDefaultPreloadScene.file_list;
        preloadCache.scene.is_heap_persistent[2] = lbDvdDefaultPreloadScene.is_heap_persistent[2];
        preloadCache.scene.topride_course = lbDvdDefaultPreloadScene.topride_course;
        break;
    case 6:
        lbheap_SetReqDisable(LbHeapKind_Init, 0);
        preloadCache.scene.is_heap_persistent[1] = lbDvdDefaultPreloadScene.is_heap_persistent[1];
        Preload_ClearEntries();
        preloadCache.scene.game_cache = lbDvdDefaultPreloadScene.game_cache;
        lbheap_SetReqDisable(LbHeapKind_AllA, 0);
        preloadCache.scene.file_list = lbDvdDefaultPreloadScene.file_list;
        lbheap_SetReqDisable(LbHeapKind_Stay2d, 0);
        lbheap_SetReqDisable(LbHeapKind_All2d, 0);
        break;
    case 7:
        lbheap_SetReqDisable(LbHeapKind_Init, 0);
        lbheap_SetReqDisable(LbHeapKind_Stay, 0);
        Preload_ClearEntries();
        preloadCache.scene.game_cache = lbDvdDefaultPreloadScene.game_cache;
        lbheap_SetReqDisable(LbHeapKind_AllA, 0);
        preloadCache.scene.file_list = lbDvdDefaultPreloadScene.file_list;
        lbheap_SetReqDisable(LbHeapKind_Stay2d, 0);
        preloadCache.scene.topride_course = lbDvdDefaultPreloadScene.topride_course;
        break;
    }
    waitFor(LbHeapKind_Init)
    waitFor(LbHeapKind_Stay)
    for (i = 0; i < 2; i++) {
        waitFor(var_lbDvdPersistentHeapKinds[i])
    }
    waitFor(LbHeapKind_Stay2d)
    waitFor(LbHeapKind_All2d)
    lbheap_RecreateHeaps();
}

void lbDvd_InitPreload(void) {
    PreloadEntry b40;
    PreloadScene b128;
    s32 i;
    s32 j;

    preloadCache.persistent_heaps = 0;
    b128 = lbDvdDefaultPreloadScene;
    preloadCache.scene = b128;
    preloadCache.new_scene = b128;
    b40 = lbDvdEmptyPreloadEntry;
    for (i = 0; i < 15; i++) {
        for (j = 0; j < 8; j++) {
            (&preloadCache.entries[i * 8])[j] = lbDvdEmptyPreloadEntry;
        }
    }
    preloadCache.persistent_heap = 10;
    preloadCache.preloaded = 0;
}
