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

void mnShowLanWait(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->lan.wait.gobj[0] != NULL) {
        mnShowElement(d->lan.wait.gobj[0]);
    }
}

void mnHideLanWait(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->lan.wait.gobj[0] != NULL) {
        mnHideElement(d->lan.wait.gobj[0]);
    }
}

void mnLanWaitThink(HSD_GObj* g) {
    HSD_JObjAnimAll(g->hsd_obj);
}

void mnLoadLanWaitSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetLanArchive(), &d->lan.wait, "ScMenLanWait_scene_models", 0);
}

void mnCreateLanWait(void) {
    MnGlobal* d;
    HSD_GObj* gobj;
    HSD_JObj* jobj;

    d = mnGetGlobal();
    gobj = mnCreateElementGObj((*d->lan.wait.scene_models)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnLanWaitThink, 1);
    mnAddAnim(jobj, *d->lan.wait.scene_models, 0.0f, 1.0f);
    mnAddElementData(gobj, 0xBA);
    d->lan.wait.gobj[0] = gobj;
}

void mnDestroyLanWait(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->lan.wait.gobj[0] != NULL) {
        HSD_GObjFree(d->lan.wait.gobj[0]);
        d->lan.wait.gobj[0] = NULL;
    }
}
