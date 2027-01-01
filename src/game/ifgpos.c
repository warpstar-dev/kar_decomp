#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/greventlighthouse.h"
#include "game/ifwork.h"
#include "game/lbarchive.h"
#include "game/plclearchecker.h"

void ifGposThink(HSD_GObj* gobj) {
    ifGetWork();
}

void ifLoadGposSceneModels(void) {
    IfSceneSet2* p;
    struct HSD_Archive** arc;

    (u8*)ifGetWork();
    p = &ifGetWork()->gpos;
    arc = ifGetScreenArchive();
    switch (gmGetPlyViewNum()) {
    case 2:
        lbArchive_LoadSections(*arc, &p->scene_models[0], "ScInfGpos2_scene_models", 0);
        break;
    case 1:
        break;
    default:
        lbArchive_LoadSections(*arc, &p->scene_models[1], "ScInfGpos4_scene_models", 0);
        break;
    }
}
