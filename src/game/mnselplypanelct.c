#include "types.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/lbairride.h"
#include "game/mnglobal.h"
#include "game/mnlib.h"
#include "game/mnpanel.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

void fn_mnHideSelplyPanelCtChildJobj(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selplyct.panel.gobj[0] != NULL) {
        HSD_JObjSetFlagsAll(GObj_GetJObjAtIndex(d->selplyct.panel.gobj[0], 7), 0x10);
    }
}

static void mnSelplyPanelCtThink(HSD_GObj* gobj) {
    MnGlobal* data;
    HSD_JObj* jobj;
    MnSelplyCtPanel* d;
    data = mnGetGlobal();
    d = gobj->user_data;
    jobj = gobj->hsd_obj;
    if (d->intro_done == 0 && JObj_IsAnimPlaying(jobj) == 0) {
        d->intro_done = 1;
        JObj_AddAnimSetFrameAndRate(jobj, 1, *data->selplyct.panel.scene_models, 0.0f, 1.0f);
        JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
    }
    HSD_JObjAnimAll(jobj);
}

void mnLoadSelplyPanelCtSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplyCtArchive(), &d->selplyct.panel, "ScMenSelplyPanelCt_scene_models", 0);
}

void mnCreateSelplyPanelCt(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = mnCreateGObj((*d->selplyct.panel.scene_models)->joint, 1, 0);
    HSD_JObj* jobj = g->hsd_obj;
    MnSelplyCtPanel* x;
    HSD_GObj_SetupProc(g, mnSelplyPanelCtThink, 1);
    JObj_AddAnimSetFrameAndRate(jobj, 0, *d->selplyct.panel.scene_models, 0.0f, 1.0f);
    x = mnAddElementData(g, 0x53);
    x->intro_done = 0;
    d->selplyct.panel.gobj[0] = g;
}

void mnDestroySelplyPanelCt(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selplyct.panel.gobj[0] != NULL) {
        HSD_GObjFree(d->selplyct.panel.gobj[0]);
        d->selplyct.panel.gobj[0] = NULL;
    }
}
