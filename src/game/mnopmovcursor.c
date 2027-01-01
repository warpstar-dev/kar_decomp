#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

void mnSetOpmovcursorSubCursor(s8 sub_cursor) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->mainmenu.opmovcursor.gobj[0];
    if (gobj != NULL) {
        MnMainMenuOpmovcursorPanel* w = gobj->user_data;
        w->sub_cursor = sub_cursor;
        JObj_SetFrameAndRate(w->sub_cursor_jobj, sub_cursor, 0.0f);
    }
}

void mnCloseOpmovcursor(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->mainmenu.opmovcursor.gobj[0];
    if (gobj != NULL) {
        MnMainMenuOpmovcursorPanel* w = gobj->user_data;
        w->state = 2;
        w->timer = 4;
        HSD_AObjReqAnim(w->var_open_jobj->aobj, 5.0f);
        HSD_AObjSetRate(w->var_open_jobj->aobj, 1.0f);
        HSD_JObjAnim(w->var_open_jobj);
    }
}

static void mnOpmovcursorThink(HSD_GObj* gobj) {
    MnGlobal* d = mnGetGlobal();
    MnMainMenuOpmovcursorPanel* w = gobj->user_data;
    HSD_JObjAnimAll(gobj->hsd_obj);
    if (w->state == 1) {
        if (--w->timer <= 0) {
            HSD_AObjSetRate(w->var_open_jobj->aobj, 0.0f);
            w->state = 0;
            w->timer = 0;
        }
    } else if (w->state == 2) {
        if (--w->timer <= 0) {
            HSD_AObjSetRate(w->var_open_jobj->aobj, 0.0f);
            w->state = 0;
            w->timer = 0;
            HSD_GObjFree(d->mainmenu.opmovcursor.gobj[0]);
            d->mainmenu.opmovcursor.gobj[0] = NULL;
        }
    }
}

void mnLoadOpmovcursorSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetMainMenuArchive(), &d->mainmenu.opmovcursor, "ScMenOpmovcursor_scene_models", 0);
}

s8 var_mnOpmovCursorJoints[8] = { 3, 4, 5, 6, 7, 8, 9, 0 };

void mnCreateOpmovcursor(s8 sub_cursor, s8 b) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnMainMenuOpmovcursorPanel* w;
    if (d->mainmenu.opmovcursor.gobj[0] != NULL) {
        HSD_GObjFree(d->mainmenu.opmovcursor.gobj[0]);
        d->mainmenu.opmovcursor.gobj[0] = NULL;
    }
    gobj = mnCreateElementGObj((*d->mainmenu.opmovcursor.scene_models)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnOpmovcursorThink, 1);
    mnAddAnim(jobj, *d->mainmenu.opmovcursor.scene_models, 0.0f, 0.0f);
    w = mnAddElementData(gobj, 9);
    w->var_open_jobj = GObj_GetJObjAtIndex(gobj, 1);
    w->sub_cursor_jobj = GObj_GetJObjAtIndex(gobj, 2);
    if (b == 0) {
        HSD_JObjSetFlagsAll(GObj_GetJObjAtIndex(gobj, var_mnOpmovCursorJoints[6]), 0x10);
    }
    w->state = 1;
    w->timer = 4;
    HSD_AObjReqAnim(w->var_open_jobj->aobj, 0.0f);
    HSD_AObjSetRate(w->var_open_jobj->aobj, 1.0f);
    HSD_JObjAnim(w->var_open_jobj);
    w->sub_cursor = sub_cursor;
    JObj_SetFrameAndRate(w->sub_cursor_jobj, w->sub_cursor, 0.0f);
    d->mainmenu.opmovcursor.gobj[0] = gobj;
}

void mnDestroyOpmovcursor(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->mainmenu.opmovcursor.gobj[0] != NULL) {
        HSD_GObjFree(d->mainmenu.opmovcursor.gobj[0]);
        d->mainmenu.opmovcursor.gobj[0] = NULL;
    }
}
