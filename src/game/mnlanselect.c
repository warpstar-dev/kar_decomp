#include "types.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "game/mnglobal.h"
#include "game/mnlib.h"
#include "game/lbarchive.h"
#include "game/lbairride.h"
#include "game/mnmenu.h"

void mnSelectLanSelectAirRide(void)
{
    HSD_GObj* g = mnGetGlobal()->lan.select.gobj[0];
    if (g != NULL) {
        HSD_JObj* j = g->hsd_obj;
        HSD_JObjReqAnimAll(j, 0.0f);
        HSD_JObjAnimAll(j);
    }
}

void mnSelectLanSelectCityTrial(void)
{
    HSD_GObj* g = mnGetGlobal()->lan.select.gobj[0];
    if (g != NULL) {
        HSD_JObj* j = g->hsd_obj;
        HSD_JObjReqAnimAll(j, 1.0f);
        HSD_JObjAnimAll(j);
    }
}

void mnSelectLanSelectFinish(void)
{
    HSD_GObj* g = mnGetGlobal()->lan.select.gobj[0];
    if (g != NULL) {
        HSD_JObj* j = g->hsd_obj;
        HSD_JObjReqAnimAll(j, 2.0f);
        HSD_JObjAnimAll(j);
    }
}

void mnShowLanSelect(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->lan.select.gobj[0] != NULL) {
        mnShowElement(d->lan.select.gobj[0]);
    }
}

void mnHideLanSelect(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->lan.select.gobj[0] != NULL) {
        mnHideElement(d->lan.select.gobj[0]);
    }
}

static void mnLanSelectThink(HSD_GObj* gobj)
{
}

void mnLoadLanSelectSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetLanArchive(), &d->lan.select, "ScMenLanSelect_scene_models", 0);
}

void mnCreateLanSelect(void) {
    MnGlobal* d;
    HSD_GObj* gobj;
    HSD_JObj* jobj;

    d = mnGetGlobal();
    gobj = mnCreateElementGObj((*d->lan.select.scene_models)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnLanSelectThink, 1);
    mnAddAnim(jobj, *d->lan.select.scene_models, 0.0f, 1.0f);
    mnAddElementData(gobj, 0xBA);
    d->lan.select.gobj[0] = gobj;
}

void mnDestroyLanSelect(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->lan.select.gobj[0] != NULL) {
        HSD_GObjFree(d->lan.select.gobj[0]);
        d->lan.select.gobj[0] = NULL;
    }
}
