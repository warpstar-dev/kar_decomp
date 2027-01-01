#include "types.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

void mnLoadSelplyCursor2CtSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplyCtArchive(), &d->selplyct.cursor2, "ScMenSelplyCursor2Ct_scene_models", 0);
}

static inline void removeOne(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selplyct.cursor2.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroySelplyCursor2Ct(void) {
    s32 i;

    for (i = 0; i < 4; i++) {
        removeOne(i);
    }
}
