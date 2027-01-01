#include "types.h"
#include "game/ifwork.h"
#include "game/lbarchive.h"
#include "game/plclearchecker.h"

void ifShowSafe(s32 i) {
    IfWork* w = ifGetWork();
    if (w->safe.gobj[i] != NULL) {
        ifSetVisible(w->safe.gobj[i]);
    }
}

void ifHideSafe(s32 i) {
    IfWork* w = ifGetWork();
    if (w->safe.gobj[i] != NULL) {
        ifSetHidden(w->safe.gobj[i]);
    }
}

void ifLoadSafeSceneModels(void) {
    DynamicModelDesc*** s;
    struct HSD_Archive** arch;
    IfWork* w;
    w = ifGetWork();
    s = &w->safe.scene_models;
    arch = ifGetStadiumScreenArchive();

    switch (gmGetPlyViewNum()) {
    case 1:
        lbArchive_LoadSections(*arch, s, "ScInfSafe1_scene_models", 0);
        break;
    case 2:
        lbArchive_LoadSections(*arch, s, "ScInfSafe2_scene_models", 0);
        break;
    default:
        lbArchive_LoadSections(*arch, s, "ScInfSafe4_scene_models", 0);
        break;
    }
}

void ifDestroyAllSafe(void) {
    s32 i;
    IfPlySceneSet* s;
    IfWork* w = ifGetWork();
    s = &w->safe;
    for (i = 0; i < 4; i++) {
        if (s->gobj[i] != NULL) {
            ifDestroyGObj(s->gobj[i]);
            s->gobj[i] = NULL;
        }
    }
}
