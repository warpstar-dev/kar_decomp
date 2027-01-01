#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

void mnShowSelstadiumSicon(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->selstadium.sicon.gobj[0];
    if (gobj != NULL && ((MnSelstadiumSiconPanel*)gobj->user_data)->icon != -1) {
        mnShowElement(gobj);
    }
}

void mnSetSelstadiumSiconIcon(s8 icon) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->selstadium.sicon.gobj[0];
    if (gobj != NULL) {
        ((MnSelstadiumSiconPanel*)gobj->user_data)->icon = icon;
        if (icon == -1) {
            mnHideElement(gobj);
        } else {
            mnShowElement(gobj);
            mnAddAnim(gobj->hsd_obj, *d->selstadium.sicon.scene_models, icon, 0.0f);
        }
    }
}

void mnHideSelstadiumSicon(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selstadium.sicon.gobj[0] != NULL) {
        mnHideElement(d->selstadium.sicon.gobj[0]);
    }
}

static void mnSelstadiumSiconThink(HSD_GObj* gobj) {
    HSD_JObjAnimAll(gobj->hsd_obj);
}

void mnLoadSelstadiumSiconSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelstadiumArchive(), &d->selstadium.sicon, "ScMenSelstadiumSicon_scene_models", 0);
}

void mnCreateSelstadiumSicon(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnSelstadiumSiconPanel* u;
    gobj = mnCreateElementGObj((*d->selstadium.sicon.scene_models)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnSelstadiumSiconThink, 1);
    mnAddAnim(jobj, *d->selstadium.sicon.scene_models, 0.0f, 0.0f);
    u = mnAddElementData(gobj, 0xB5);
    u->icon = 0;
    d->selstadium.sicon.gobj[0] = gobj;
}

void mnDestroySelstadiumSicon(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selstadium.sicon.gobj[0] != NULL) {
        HSD_GObjFree(d->selstadium.sicon.gobj[0]);
        d->selstadium.sicon.gobj[0] = NULL;
    }
}
