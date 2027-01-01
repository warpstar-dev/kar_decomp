#include "types.h"
#include "game/ifwork.h"
#include "game/lbarchive.h"
#include "game/plclearchecker.h"

void ifShowScorePt(s32 i) {
    IfWork* w = ifGetWork();
    if (w->scorept.gobj[i] != NULL) {
        ifSetVisible(w->scorept.gobj[i]);
    }
}

void ifHideScorePt(s32 i) {
    IfWork* w = ifGetWork();
    if (w->scorept.gobj[i] != NULL) {
        ifSetHidden(w->scorept.gobj[i]);
    }
}

void ifLoadScorePtSceneModels(void)
{
    IfPlySceneSet* base = &ifGetWork()->scorept;
    struct HSD_Archive** p = ifGetStadiumScreenArchive();

    switch (gmGetPlyViewNum()) {
    case 1:
        lbArchive_LoadSections(*p, base, "ScInfScorePt1_scene_models", 0);
        break;
    case 2:
        lbArchive_LoadSections(*p, base, "ScInfScorePt2_scene_models", 0);
        break;
    default:
        lbArchive_LoadSections(*p, base, "ScInfScorePt4_scene_models\0\0\0\0\0", 0);
        break;
    }
}

void ifDestroyAllScorePt(void) {
    s32 i;
    IfPlySceneSet* s;
    IfWork* w = ifGetWork();
    s = &w->scorept;
    for (i = 0; i < 4; i++) {
        if (s->gobj[i] != NULL) {
            ifDestroyGObj(s->gobj[i]);
            s->gobj[i] = NULL;
        }
    }
}
