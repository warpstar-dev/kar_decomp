#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnpanel.h"
#include "game/lbairride.h"
#include "game/mnglobal.h"
#include "game/mnmenu.h"
#include "game/mnlib.h"
#include "game/lbarchive.h"

/* USE6718 */

void mnMoveSelmapSelcursor(s8 slot) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->selmap.selcursor.gobj[0];
    if (g != NULL) {
        HSD_JObj* j = g->hsd_obj;
        Vec3 v;
        MnSelmapSelcursorPanel* m = g->user_data;
        m->slot = slot;
        mnGetSelmapPosPos(m->slot, &v);
        HSD_JObjSetTranslate(j, &v);
    }
}

void mnSetSelmapSelcursorPort(s8 ctrl_port) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->selmap.selcursor.gobj[0];
    if (g != NULL) {
        ((MnSelmapSelcursorPanel*) g->user_data)->ctrl_port = ctrl_port;
        JObj_AddAnimSetFrameAndRate(g->hsd_obj, ctrl_port, *d->selmap.selcursor.scene_models, 0.0f, 1.0f);
    }
}

/* USE6718 */

static void mnSelmapSelcursorThink(HSD_GObj* g) {
    MnSelmapSelcursorPanel* m;
    HSD_JObj* j;
    Vec3 v;
    (void*)mnGetGlobal();
    j = g->hsd_obj;
    m = g->user_data;
    HSD_JObjAnimAll(j);
    mnGetSelmapPosPos(m->slot, &v);
    HSD_JObjSetTranslate(j, &v);
}

void mnLoadSelmapSelcursorSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelmapArchive(), &d->selmap.selcursor, "ScMenSelmapSelcursor_scene_models", 0);
}

void mnCreateSelmapSelcursor(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g;
    HSD_JObj* j;
    MnSelmapSelcursorPanel* m;
    Vec3 v;

    g = mnCreateGObj((*d->selmap.selcursor.scene_models)->joint, 2, 0x28);
    j = g->hsd_obj;
    HSD_GObj_SetupProc(g, mnSelmapSelcursorThink, 1);
    JObj_AddAnimSetFrameAndRate(j, 0, *d->selmap.selcursor.scene_models, 0.0f, 1.0f);
    m = mnAddElementData(g, 0x24);
    m->slot = 0;
    m->ctrl_port = 0;
    mnGetSelmapPosPos(m->slot, &v);
    HSD_JObjSetTranslate(j, &v);
    d->selmap.selcursor.gobj[0] = g;
}

void mnDestroySelmapSelcursor(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selmap.selcursor.gobj[0] != NULL) {
        HSD_GObjFree(d->selmap.selcursor.gobj[0]);
        d->selmap.selcursor.gobj[0] = NULL;
    }
}
