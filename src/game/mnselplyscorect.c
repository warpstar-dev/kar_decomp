#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/mnmenu.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"
#include "game/mnlib.h"

void mnSelplyScoreCtThink(HSD_GObj* gobj) {
}

void mnLoadSelplyScoreCtSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplyCtArchive(), &d->selplyct.score, "ScMenSelplyScoreCt_scene_models", 0);
}

void mnCreateSelplyScoreCt(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = mnCreateGObj((*d->selplyct.score.scene_models)->joint, 4, 0x50);
    HSD_GObj_SetupProc(g, mnSelplyScoreCtThink, 1);
    mnAddElementData(g, 0x54);
    d->selplyct.score.gobj[0] = g;
}

void mnDestroySelplyScoreCt(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selplyct.score.gobj[0] != NULL) {
        HSD_GObjFree(d->selplyct.score.gobj[0]);
        d->selplyct.score.gobj[0] = NULL;
    }
}
