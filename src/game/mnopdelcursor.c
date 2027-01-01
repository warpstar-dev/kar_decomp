#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnpanel.h"
#include "game/lbairride.h"
#include "game/mnglobal.h"
#include "game/mnlib.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

void mnSetOpdelcursorSubCursor(s8 sub_cursor) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->mainmenu.opdelcursor.gobj[0];
    if (gobj != NULL) {
        ((MnMainMenuOpdelcursorPanel*)gobj->user_data)->sub_cursor = sub_cursor;
        JObj_SetFrameAndRate(gobj->hsd_obj, sub_cursor, 0.0f);
    }
}

void mnShowOpdelcursor(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->mainmenu.opdelcursor.gobj[0] != NULL) {
        mnShowElement(d->mainmenu.opdelcursor.gobj[0]);
    }
}

void mnHideOpdelcursor(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->mainmenu.opdelcursor.gobj[0] != NULL) {
        mnHideElement(d->mainmenu.opdelcursor.gobj[0]);
    }
}

static void mnOpdelcursorThink(HSD_GObj* gobj) {
    (void*)mnGetGlobal();
    HSD_JObjAnimAll(gobj->hsd_obj);
}

void mnLoadOpdelcursorSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetMainMenuArchive(), &d->mainmenu.opdelcursor, "ScMenOpdelcursor_scene_models", 0);
}

void mnCreateOpdelcursor(s8 sub_cursor) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    if (d->mainmenu.opdelcursor.gobj[0] != NULL) {
        HSD_GObjFree(d->mainmenu.opdelcursor.gobj[0]);
        d->mainmenu.opdelcursor.gobj[0] = NULL;
    }
    gobj = mnCreateGObj((*d->mainmenu.opdelcursor.scene_models)->joint, 2, 0x50);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnOpdelcursorThink, 1);
    mnAddAnim(jobj, *d->mainmenu.opdelcursor.scene_models, sub_cursor, 0.0f);
    ((MnMainMenuOpdelcursorPanel*)mnAddElementData(gobj, 11))->sub_cursor = sub_cursor;
    d->mainmenu.opdelcursor.gobj[0] = gobj;
}

void mnDestroyOpdelcursor(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->mainmenu.opdelcursor.gobj[0] != NULL) {
        HSD_GObjFree(d->mainmenu.opdelcursor.gobj[0]);
        d->mainmenu.opdelcursor.gobj[0] = NULL;
    }
}
