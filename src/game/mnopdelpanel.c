#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/lbairride.h"
#include "game/mnglobal.h"
#include "game/mnlib.h"
#include "game/mnpanel.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

void mnCloseOptionDeleteBackground(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->mainmenu.opdelpanel.gobj[0];
    if (gobj != NULL) {
        MnMainMenuOpdelPanel* w = gobj->user_data;
        JObj_AddAnimSetFrameAndRate(gobj->hsd_obj, 1, *d->mainmenu.opdelpanel.scene_models, 0.0f, 1.0f);
        w->state = 2;
        mnDestroyOpdelcursor();
    }
}

static void mnOptionDeleteBackgroundThink(HSD_GObj* gobj) {
    HSD_JObj* jobj;
    MnGlobal* d;
    MnMainMenuOpdelPanel* w;
    d = mnGetGlobal();
    jobj = gobj->hsd_obj;
    w = gobj->user_data;
    HSD_JObjAnimAll(jobj);
    if (w->state != 0 && JObj_IsAnimPlaying(jobj) == 0) {
        if (w->state == 2) {
            w->state = 0;
            HSD_GObjFree(d->mainmenu.opdelpanel.gobj[0]);
            d->mainmenu.opdelpanel.gobj[0] = NULL;
        } else {
            w->state = 0;
            mnShowOpdelcursor();
        }
    }
}

void mnLoadOpdelpanelSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetMainMenuArchive(), &d->mainmenu.opdelpanel, "ScMenOpdelpanel_scene_models", 0);
}

void mnCreateOptionDeleteBackground(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnMainMenuOpdelPanel* w;
    if (d->mainmenu.opdelpanel.gobj[0] != NULL) {
        HSD_GObjFree(d->mainmenu.opdelpanel.gobj[0]);
        d->mainmenu.opdelpanel.gobj[0] = NULL;
    }
    gobj = mnCreateElementGObj((*d->mainmenu.opdelpanel.scene_models)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnOptionDeleteBackgroundThink, 1);
    mnAddAnim(jobj, *d->mainmenu.opdelpanel.scene_models, 0.0f, 0.0f);
    w = mnAddElementData(gobj, 10);
    JObj_AddAnimSetFrameAndRate(jobj, 0, *d->mainmenu.opdelpanel.scene_models, 0.0f, 1.0f);
    w->state = 1;
    mnHideOpdelcursor();
    d->mainmenu.opdelpanel.gobj[0] = gobj;
}

void mnDestroyOptionDeleteBackground(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->mainmenu.opdelpanel.gobj[0] != NULL) {
        HSD_GObjFree(d->mainmenu.opdelpanel.gobj[0]);
        d->mainmenu.opdelpanel.gobj[0] = NULL;
    }
}
