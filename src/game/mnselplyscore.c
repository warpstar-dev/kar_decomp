#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/mnmenu.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"
#include "game/mnlib.h"

void mnSelplyScoreThink(HSD_GObj* gobj) {
}

void mnLoadSelplyScoreSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplyArchive(), &d->selply.score, "ScMenSelplyScore_scene_models", 0);
}

void mnCreateSelplyScore(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = mnCreateGObj((*d->selply.score.scene_models)->joint, 4, 0x50);
    HSD_GObj_SetupProc(gobj, mnSelplyScoreThink, 1);
    mnAddElementData(gobj, 0x40);
    d->selply.score.gobj[0] = gobj;
}

void mnDestroySelplyScore(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selply.score.gobj[0] != NULL) {
        HSD_GObjFree(d->selply.score.gobj[0]);
        d->selply.score.gobj[0] = NULL;
    }
}
