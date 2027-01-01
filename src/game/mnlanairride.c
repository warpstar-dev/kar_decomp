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

void mnSelectLanAirrideRace(void)
{
    HSD_GObj* g = mnGetGlobal()->lan.airride.gobj[0];
    if (g != NULL) {
        HSD_JObj* j = g->hsd_obj;
        HSD_JObjReqAnimAll(j, 0.0f);
        HSD_JObjAnimAll(j);
    }
}

void mnSelectLanAirrideRules(void)
{
    HSD_GObj* g = mnGetGlobal()->lan.airride.gobj[0];
    if (g != NULL) {
        HSD_JObj* j = g->hsd_obj;
        HSD_JObjReqAnimAll(j, 1.0f);
        HSD_JObjAnimAll(j);
    }
}

void mnShowLanAirride(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->lan.airride.gobj[0] != NULL) {
        mnShowElement(d->lan.airride.gobj[0]);
    }
}

void mnHideLanAirride(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->lan.airride.gobj[0] != NULL) {
        mnHideElement(d->lan.airride.gobj[0]);
    }
}

static void mnLanAirrideThink(HSD_GObj* gobj)
{
}

void mnLoadLanAirrideSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetLanArchive(), &d->lan.airride, "ScMenLanAirride_scene_models", 0);
}

void mnCreateLanAirride(void) {
    MnGlobal* d;
    HSD_GObj* gobj;
    HSD_JObj* jobj;

    d = mnGetGlobal();
    gobj = mnCreateElementGObj((*d->lan.airride.scene_models)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnLanAirrideThink, 1);
    mnAddAnim(jobj, *d->lan.airride.scene_models, 0.0f, 1.0f);
    mnAddElementData(gobj, 0xBA);
    d->lan.airride.gobj[0] = gobj;
}

void mnDestroyLanAirride(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->lan.airride.gobj[0] != NULL) {
        HSD_GObjFree(d->lan.airride.gobj[0]);
        d->lan.airride.gobj[0] = NULL;
    }
}
