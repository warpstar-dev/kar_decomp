#include "types.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

static void mnSelplyPanelm2dThink(HSD_GObj* e) {
    HSD_JObj* jobj;
    MnSelplyM2dPanel* d;
    MnGlobal* g;
    g = mnGetGlobal();
    d = e->user_data;
    jobj = e->hsd_obj;
    if (d->intro_done == 0 && JObj_IsAnimPlaying(jobj) == 0) {
        d->intro_done = 1;
        JObj_AddAnimSetFrameAndRate(jobj, 1, *g->selplym2d.panel.scene_models, 0.0f, 1.0f);
        JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
    }
    HSD_JObjAnimAll(jobj);
}

void mnLoadSelplyPanelm2dSceneModels(void) {
    MnGlobal* g = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplym2dArchive(), &g->selplym2d.panel, "ScMenSelplyPanelm2d_scene_models", 0);
}

void mnCreateSelplyPanelm2d(void) {
    HSD_GObj* e;
    HSD_JObj* jobj;
    MnGlobal* g;
    MnSelplyM2dPanel* d;
    g = mnGetGlobal();
    e = mnCreateGObj((*g->selplym2d.panel.scene_models)->joint, 1, 0);
    jobj = e->hsd_obj;
    HSD_GObj_SetupProc(e, mnSelplyPanelm2dThink, 1);
    JObj_AddAnimSetFrameAndRate(jobj, 0, *g->selplym2d.panel.scene_models, 0.0f, 1.0f);
    d = mnAddElementData(e, 0x2E);
    d->intro_done = 0;
    g->selplym2d.panel.gobj[0] = e;
}

void mnDestroySelplyPanelm2d(void) {
    MnGlobal* g = mnGetGlobal();
    if (g->selplym2d.panel.gobj[0] != NULL) {
        HSD_GObjFree(g->selplym2d.panel.gobj[0]);
        g->selplym2d.panel.gobj[0] = NULL;
    }
}
