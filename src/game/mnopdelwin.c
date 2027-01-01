#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

void mnSetOpdelwinChoice(s8 confirm, s8 choice) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->mainmenu.opdelwin.gobj[0];
    if (gobj != NULL) {
        MnMainMenuOpdelwinPanel* w = gobj->user_data;
        w->confirm = confirm;
        w->choice = choice;
        JObj_SetFrameAndRate(gobj->hsd_obj, choice + confirm * 2, 0.0f);
    }
}

static void mnOpdelwinThink(HSD_GObj* gobj) {
    (void*)mnGetGlobal();
    HSD_JObjAnimAll(gobj->hsd_obj);
}

void mnLoadOpdelwinSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetMainMenuArchive(), &d->mainmenu.opdelwin, "ScMenOpdelwin_scene_models", 0);
}

void mnCreateOpdelwin(s8 confirm, s8 choice) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnMainMenuOpdelwinPanel* w;
    if (d->mainmenu.opdelwin.gobj[0] != NULL) {
        HSD_GObjFree(d->mainmenu.opdelwin.gobj[0]);
        d->mainmenu.opdelwin.gobj[0] = NULL;
    }
    gobj = mnCreateGObj((*d->mainmenu.opdelwin.scene_models)->joint, 2, 0x50);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnOpdelwinThink, 1);
    mnAddAnim(jobj, *d->mainmenu.opdelwin.scene_models, 0.0f, 0.0f);
    w = mnAddElementData(gobj, 12);
    w->confirm = confirm;
    w->choice = choice;
    JObj_SetFrameAndRate(gobj->hsd_obj, choice + confirm * 2, 0.0f);
    d->mainmenu.opdelwin.gobj[0] = gobj;
}

void mnDestroyOpdelwin(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->mainmenu.opdelwin.gobj[0] != NULL) {
        HSD_GObjFree(d->mainmenu.opdelwin.gobj[0]);
        d->mainmenu.opdelwin.gobj[0] = NULL;
    }
}
