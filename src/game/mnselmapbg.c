#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/mnmenu.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"

void mnSelmapBgThink(HSD_GObj* g) {
    HSD_JObjAnimAll(g->hsd_obj);
}

void mnLoadSelmapBgSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelmapArchive(), &d->selmap.bg, "ScMenSelmapBg_scene_models", 0);
}

void mnCreateSelmapBg(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g;
    HSD_JObj* j;

    g = mnCreateElementGObj((*d->selmap.bg.scene_models)->joint);
    j = g->hsd_obj;
    HSD_GObj_SetupProc(g, mnSelmapBgThink, 1);
    mnAddAnim(j, *d->selmap.bg.scene_models, 0.0f, 1.0f);
    mnAddElementData(g, 0x1f);
    d->selmap.bg.gobj[0] = g;
}

void mnDestroySelmapBg(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selmap.bg.gobj[0] != NULL) {
        HSD_GObjFree(d->selmap.bg.gobj[0]);
        d->selmap.bg.gobj[0] = NULL;
    }
}
