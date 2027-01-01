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

void mnSelmapBgm2dThink(HSD_GObj* g) {
    HSD_JObjAnimAll(g->hsd_obj);
}

void mnLoadSelmapBgm2dSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelmapm2dArchive(), &d->selmapm2d.bg, "ScMenSelmapBgm2d_scene_models", 0);
}

void mnCreateSelmapBgm2d(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g;
    HSD_JObj* j;

    g = mnCreateElementGObj((*d->selmapm2d.bg.scene_models)->joint);
    j = g->hsd_obj;
    HSD_GObj_SetupProc(g, mnSelmapBgm2dThink, 1);
    mnAddAnim(j, *d->selmapm2d.bg.scene_models, 0.0f, 1.0f);
    mnAddElementData(g, 0x26);
    d->selmapm2d.bg.gobj[0] = g;
}

void mnDestroySelmapBgm2d(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selmapm2d.bg.gobj[0] != NULL) {
        HSD_GObjFree(d->selmapm2d.bg.gobj[0]);
        d->selmapm2d.bg.gobj[0] = NULL;
    }
}
