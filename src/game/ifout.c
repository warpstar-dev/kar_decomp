#include "types.h"
#include "game/ifwork.h"
#include "game/lbarchive.h"
#include "game/plclearchecker.h"

void ifShowOut(s32 i) {
    IfWork* w = ifGetWork();
    if (w->out.gobj[i] != NULL) {
        ifSetVisible(w->out.gobj[i]);
    }
}

void ifHideOut(s32 i) {
    IfWork* w = ifGetWork();
    if (w->out.gobj[i] != NULL) {
        ifSetHidden(w->out.gobj[i]);
    }
}

void ifLoadOutSceneModels(void) {
    void* s;
    struct HSD_Archive** arch;
    IfWork* w;
    w = ifGetWork();
    s = &w->out;
    arch = ifGetStadiumScreenArchive();

    switch (gmGetPlyViewNum()) {
    case 1:
        lbArchive_LoadSections(*arch, s, "ScInfOut1_scene_models", 0);
        break;
    case 2:
        lbArchive_LoadSections(*arch, s, "ScInfOut2_scene_models", 0);
        break;
    default:
        lbArchive_LoadSections(*arch, s, "ScInfOut4_scene_models", 0);
        break;
    }
}

void ifDestroyAllOut(void) {
    s32 i;
    IfPlySceneSet* s;
    IfWork* w = ifGetWork();
    s = &w->out;
    for (i = 0; i < 4; i++) {
        if (s->gobj[i] != NULL) {
            ifDestroyGObj(s->gobj[i]);
            s->gobj[i] = NULL;
        }
    }
}
