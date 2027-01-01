#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

void mnLoadSelplyCursor2SceneModels(void)
{
    MnGlobal* m = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplyArchive(), &m->selply.cursor2, "ScMenSelplyCursor2_scene_models", 0);
}

static inline void destroy(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selply.cursor2.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroySelplyCursor2(void)
{
    s32 i;
    for (i = 0; i < 4; i++) {
        destroy(i);
    }
}
