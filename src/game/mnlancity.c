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

void mnSelectLanCityCityTrial(void)
{
    HSD_GObj* g = mnGetGlobal()->lan.city.gobj[0];
    if (g != NULL) {
        HSD_JObj* j = g->hsd_obj;
        HSD_JObjReqAnimAll(j, 0.0f);
        HSD_JObjAnimAll(j);
    }
}

void mnSelectLanCityStadium(void)
{
    HSD_GObj* g = mnGetGlobal()->lan.city.gobj[0];
    if (g != NULL) {
        HSD_JObj* j = g->hsd_obj;
        HSD_JObjReqAnimAll(j, 1.0f);
        HSD_JObjAnimAll(j);
    }
}

void mnSelectLanCityFree(void)
{
    HSD_GObj* g = mnGetGlobal()->lan.city.gobj[0];
    if (g != NULL) {
        HSD_JObj* j = g->hsd_obj;
        HSD_JObjReqAnimAll(j, 2.0f);
        HSD_JObjAnimAll(j);
    }
}

void mnSelectLanCityRules(void)
{
    HSD_GObj* g = mnGetGlobal()->lan.city.gobj[0];
    if (g != NULL) {
        HSD_JObj* j = g->hsd_obj;
        HSD_JObjReqAnimAll(j, 3.0f);
        HSD_JObjAnimAll(j);
    }
}

void mnShowLanCity(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->lan.city.gobj[0] != NULL) {
        mnShowElement(d->lan.city.gobj[0]);
    }
}

void mnHideLanCity(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->lan.city.gobj[0] != NULL) {
        mnHideElement(d->lan.city.gobj[0]);
    }
}

static void mnLanCityThink(HSD_GObj* gobj)
{
}

void mnLoadLanCitySceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetLanArchive(), &d->lan.city, "ScMenLanCity_scene_models", 0);
}

void mnCreateLanCity(void) {
    MnGlobal* d;
    HSD_GObj* gobj;
    HSD_JObj* jobj;

    d = mnGetGlobal();
    gobj = mnCreateElementGObj((*d->lan.city.scene_models)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnLanCityThink, 1);
    mnAddAnim(jobj, *d->lan.city.scene_models, 0.0f, 1.0f);
    mnAddElementData(gobj, 0xBA);
    d->lan.city.gobj[0] = gobj;
}

void mnDestroyLanCity(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->lan.city.gobj[0] != NULL) {
        HSD_GObjFree(d->lan.city.gobj[0]);
        d->lan.city.gobj[0] = NULL;
    }
}
