#include "types.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

static void mnSelplyPstartm2dThink(HSD_GObj* e) {
    MnGlobal* g = mnGetGlobal();
    HSD_JObj* jobj = e->hsd_obj;
    MnSelplyM2dPstartPanel* d = e->user_data;
    HSD_JObjAnimAll(jobj);
    if (d->intro_done == 0 && JObj_IsAnimPlaying(jobj) == 0) {
        d->intro_done = 1;
        JObj_AddAnimSetFrameAndRate(jobj, 1, *g->selplym2d.pstart.scene_models, 0.0f, 1.0f);
        JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
    }
}

void mnLoadSelplyPstartm2dSceneModels(void) {
    MnGlobal* g = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplym2dArchive(), &g->selplym2d.pstart, "ScMenSelplyPstartm2d_scene_models", 0);
}

void mnCreateSelplyPstartm2d(void) {
    HSD_GObj* e;
    HSD_JObj* jobj;
    MnGlobal* g;
    MnSelplyM2dPstartPanel* d;
    g = mnGetGlobal();
    e = mnCreateGObj((*g->selplym2d.pstart.scene_models)->joint, 4, 0);
    jobj = e->hsd_obj;
    HSD_GObj_SetupProc(e, mnSelplyPstartm2dThink, 1);
    JObj_AddAnimSetFrameAndRate(jobj, 0, *g->selplym2d.pstart.scene_models, 0.0f, 1.0f);
    d = mnAddElementData(e, 0x2F);
    d->intro_done = 0;
    g->selplym2d.pstart.gobj[0] = e;
}

void mnDestroySelplyPstartm2d(void) {
    MnGlobal* g = mnGetGlobal();
    if (g->selplym2d.pstart.gobj[0] != NULL) {
        HSD_GObjFree(g->selplym2d.pstart.gobj[0]);
        g->selplym2d.pstart.gobj[0] = NULL;
    }
}
