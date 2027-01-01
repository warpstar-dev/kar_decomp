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

void mnSelmapFrameThink(HSD_GObj* g) {
    HSD_JObjAnimAll(g->hsd_obj);
}

void mnLoadSelmapFrameSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelmapArchive(), &d->selmap.frame, "ScMenSelmapFrame_scene_models", 0);
}

void mnCreateSelmapFrame(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g;
    HSD_JObj* j;

    g = mnCreateElementGObj((*d->selmap.frame.scene_models)->joint);
    j = g->hsd_obj;
    HSD_GObj_SetupProc(g, mnSelmapFrameThink, 1);
    mnAddAnim(j, *d->selmap.frame.scene_models, 0.0f, 1.0f);
    mnAddElementData(g, 0x20);
    d->selmap.frame.gobj[0] = g;
}

void mnDestroySelmapFrame(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selmap.frame.gobj[0] != NULL) {
        HSD_GObjFree(d->selmap.frame.gobj[0]);
        d->selmap.frame.gobj[0] = NULL;
    }
}
