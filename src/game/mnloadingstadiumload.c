#include "types.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

void mnLoadLoadingStadiumLoadSceneModels(void) {
    MnGlobal* p = mnGetGlobal();
    lbArchive_LoadSections(*mnGetLoadingStadiumArchive(), &p->loading.stadiumload, "ScMenLoadingStadiumLoad_scene_models", 0);
}

void mnDestroyLoadingStadiumLoad(void) {
    MnGlobal* p = mnGetGlobal();
    if (p->loading.stadiumload.gobj[0] != NULL) {
        HSD_GObjFree(p->loading.stadiumload.gobj[0]);
        p->loading.stadiumload.gobj[0] = NULL;
    }
}
