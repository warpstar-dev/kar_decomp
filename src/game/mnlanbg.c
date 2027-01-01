#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnlib.h"
#include "game/mnglobal.h"
#include "game/lbairride.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

void mnShowLanBg(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->lan.bg.gobj[0] != NULL) {
        mnShowElement(d->lan.bg.gobj[0]);
    }
}

void mnHideLanBg(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->lan.bg.gobj[0] != NULL) {
        mnHideElement(d->lan.bg.gobj[0]);
    }
}

void mnLanBgThink(HSD_GObj* g) {
    HSD_JObjAnimAll(g->hsd_obj);
}

void mnLoadLanBgSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetLanArchive(), &d->lan.bg, "ScMenLanBg_scene_models", 0);
}

void mnCreateLanBg(void) {
    MnGlobal* d;
    HSD_GObj* gobj;
    HSD_JObj* jobj;

    d = mnGetGlobal();
    gobj = mnCreateElementGObj((*d->lan.bg.scene_models)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnLanBgThink, 1);
    mnAddAnim(jobj, *d->lan.bg.scene_models, 0.0f, 1.0f);
    mnAddElementData(gobj, 0xBA);
    d->lan.bg.gobj[0] = gobj;
}

void mnDestroyLanBg(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->lan.bg.gobj[0] != NULL) {
        HSD_GObjFree(d->lan.bg.gobj[0]);
        d->lan.bg.gobj[0] = NULL;
    }
}
