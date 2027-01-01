#include "types.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/mnlib.h"
#include "game/lbarchive.h"
#include "game/lbairride.h"
#include "game/mnmenu.h"

void mnSetLanTime(s32 n)
{
    HSD_GObj* g = mnGetGlobal()->lan.time.gobj[0];
    if (g != NULL) {
        MnLanTimePanel* u = g->user_data;
        if (n < 0) {
            n = 0;
        }
        n %= 1000;
        HSD_JObjReqAnimAll(u->jobj[0], (f32)(n % 10));
        HSD_JObjReqAnimAll(u->jobj[1], (f32)((n / 10) % 10));
        HSD_JObjReqAnimAll(u->jobj[2], (f32)((n / 100) % 10));
        HSD_JObjAnimAll(u->jobj[0]);
        HSD_JObjAnimAll(u->jobj[1]);
        HSD_JObjAnimAll(u->jobj[2]);
    }
}

void mnShowLanTime(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->lan.time.gobj[0] != NULL) {
        mnShowElement(d->lan.time.gobj[0]);
    }
}

void mnHideLanTime(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->lan.time.gobj[0] != NULL) {
        mnHideElement(d->lan.time.gobj[0]);
    }
}

void mnLanTimeThink(HSD_GObj* gobj)
{
}

void mnLoadLanTimeSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetLanArchive(), &d->lan.time, "ScMenLanTime_scene_models", 0);
}

void mnCreateLanTime(void) {
    MnGlobal* p;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnLanTimePanel* d;

    p = mnGetGlobal();
    gobj = mnCreateElementGObj((*p->lan.time.scene_models)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnLanTimeThink, 1);
    mnAddAnim(jobj, *p->lan.time.scene_models, 0.0f, 1.0f);
    d = mnAddElementData(gobj, 0xBA);
    d->jobj[0] = GObj_GetJObjAtIndex(gobj, 1);
    d->jobj[1] = GObj_GetJObjAtIndex(gobj, 2);
    d->jobj[2] = GObj_GetJObjAtIndex(gobj, 3);
    p->lan.time.gobj[0] = gobj;
}

void mnDestroyLanTime(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->lan.time.gobj[0] != NULL) {
        HSD_GObjFree(d->lan.time.gobj[0]);
        d->lan.time.gobj[0] = NULL;
    }
}
