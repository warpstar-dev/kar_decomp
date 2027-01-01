#include "types.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

void mnLoadResultSicon4SceneModels(void) {
    MnGlobal* d;
    d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResult4Archive(), &d->result.sicon4, "ScMenResultSicon4_scene_models", 0);
}

static inline void destroy(s8 i) {
    MnGlobal* m = mnGetGlobal();
    HSD_GObj** g = m->result.sicon4.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroyResultSicon4(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        destroy(i);
    }
}
