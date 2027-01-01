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

void mnSetOpsndcursor0SubCursor(s8 sub_cursor) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->mainmenu.opsndcursor0.gobj[0];
    if (g != NULL) {
        ((MnMainMenuOpsndcursor0Panel*) g->user_data)->sub_cursor = sub_cursor;
        JObj_AddAnimSetFrameAndRate(g->hsd_obj, sub_cursor, *d->mainmenu.opsndcursor0.scene_models, 0.0f, 1.0f);
    }
}

void mnShowOpsndcursor0(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->mainmenu.opsndcursor0.gobj[0] != NULL) {
        mnShowElement(d->mainmenu.opsndcursor0.gobj[0]);
    }
}

void mnHideOpsndcursor0(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->mainmenu.opsndcursor0.gobj[0] != NULL) {
        mnHideElement(d->mainmenu.opsndcursor0.gobj[0]);
    }
}

static void mnSoundCursorThink(HSD_GObj* g) {
    (void*)mnGetGlobal();
    HSD_JObjAnimAll(g->hsd_obj);
}

void mnLoadOpsndcursor0SceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetMainMenuArchive(), &d->mainmenu.opsndcursor0, "ScMenOpsndcursor0_scene_models", 0);
}

void mnCreateSoundCursor(s8 sub_cursor) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g;
    HSD_JObj* j;
    MnMainMenuOpsndcursor0Panel* m;

    if (d->mainmenu.opsndcursor0.gobj[0] != NULL) {
        HSD_GObjFree(d->mainmenu.opsndcursor0.gobj[0]);
        d->mainmenu.opsndcursor0.gobj[0] = NULL;
    }
    g = mnCreateGObj((*d->mainmenu.opsndcursor0.scene_models)->joint, 2, 0x50);
    j = g->hsd_obj;
    HSD_GObj_SetupProc(g, mnSoundCursorThink, 1);
    mnAddAnim(j, *d->mainmenu.opsndcursor0.scene_models, 0.0f, 0.0f);
    m = mnAddElementData(g, 0x12);
    m->sub_cursor = sub_cursor;
    JObj_AddAnimSetFrameAndRate(j, m->sub_cursor, *d->mainmenu.opsndcursor0.scene_models, 0.0f, 1.0f);
    d->mainmenu.opsndcursor0.gobj[0] = g;
}

void mnDestroySoundCursor(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->mainmenu.opsndcursor0.gobj[0] != NULL) {
        HSD_GObjFree(d->mainmenu.opsndcursor0.gobj[0]);
        d->mainmenu.opsndcursor0.gobj[0] = NULL;
    }
}
