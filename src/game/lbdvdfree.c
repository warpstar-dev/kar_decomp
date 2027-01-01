#include "types.h"
#include "dolphin/os/OSInterrupt.h"
#include "game/lbdvd.h"

s32 lbDvd_FreeHeapEntries(s32 id) {
    s32 intr;
    PreloadCache* m;
    PreloadEntry* e;
    s32 i;
    s32 result;

    result = 0;
    intr = (s32)OSDisableInterrupts();
    m = &preloadCache;
    if (m->persistent_heap == id) {
        result = 1;
    } else {
        for (i = 0; i < 120; i++) {
            e = &m->entries[i];
            if (e->state != 0 && e->heap == id) {
                if (e->state == 2) {
                    result = 1;
                } else {
                    lbDvd_FreePreloadEntry(i);
                }
            }
        }
    }
    OSRestoreInterrupts(intr);
    return result;
}

s32 lbDvd_FreeUnusedEntry(s32 id) {
    s32 intr;
    PreloadCache* m;
    PreloadEntry* e;
    s32 i;
    s32 result;

    result = 0;
    intr = (s32)OSDisableInterrupts();
    m = &preloadCache;
    if (m->persistent_heap == id) {
        result = 1;
    } else {
        for (i = 0; i < 120; i++) {
            e = &m->entries[i];
            if ((e->state == 3 || e->state == 4) && e->heap == id && e->load_score < 0 && e->load_state == 2) {
                lbDvd_FreePreloadEntry(i);
            }
        }
    }
    OSRestoreInterrupts(intr);
    return result;
}
