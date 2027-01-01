#include "types.h"
#include "game/rider.h"
#include "game/rdwork.h"
#include "game/stage.h"

void fn_rdLoadKindFiles(s32 idx, s32 a, s32 b) {
    rdLoadKindData(idx, a, b);
}

void rdPreloadKindData(s32 idx, s32 a, s32 b) {
    Rider_PreloadArchive(var_rdKindFiles[idx].file);
    if (rdKindDescTable[idx]->preload_motion != NULL) {
        rdKindDescTable[idx]->preload_motion(a, b);
    }
}

void rdLoadStageKinds(s32 kind) {
    if (stGetKirby(kind)) {
        if (stGetWalk(kind)) {
            rdPreloadKindData(0, 0, 1);
        } else {
            rdPreloadKindData(0, 0, 0);
        }
    }
    if (stGetDedede(kind)) {
        rdPreloadKindData(1, 0, 0);
    }
}
