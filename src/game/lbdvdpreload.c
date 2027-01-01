#include "types.h"
#include "game/lbdvd.h"
#include "game/lbheap.h"

PreloadCache preloadCache;

s32 lbDvd_GetPersistentHeaps(void) {
    return preloadCache.persistent_heaps;
}

void lbDvd_SetPreloadGrKind(s32 stkind) {
    lbDvd_GetPreloadCacheScene()->game_cache.stkind = stkind;
}

void lbDvd_RequestGhostData(void) {
    PreloadScene* p = lbDvd_GetPreloadCacheScene();
    p->game_cache.var_load_ghost_data = 1;
}

void lbDvd_RequestInputSamples(void) {
    PreloadScene* p = lbDvd_GetPreloadCacheScene();
    p->game_cache.var_load_input_samples = 1;
}

void lbDvd_SetPreloadTopRideCourse(s8 topride_course) {
    lbDvd_GetPreloadCacheScene()->topride_course = topride_course;
}

void* lbDvd_GetGhostRecorderBuffer(void) {
    return lbDvd_GetPreloadedArchive(0x7D1);
}

void* lbDvd_GetInputSampleBuffer(void) {
    return lbDvd_GetPreloadedArchive(0x7D2);
}

void lbDvd_FreePreloadEntry(s32 i) {
    PreloadEntry* e = &preloadCache.entries[i];
    if (e->archive != NULL) {
        lbheap_Free(e->heap, e->archive->addr);
    }
    if (e->raw_data != NULL) {
        lbheap_Free(e->heap, e->raw_data->addr);
    }
    *e = lbDvdEmptyPreloadEntry;
}
