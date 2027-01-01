#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnglobal.h"
#include "game/lbairride.h"
#include "game/mnlib.h"
#include "game/mnpanel.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

void mnSelplyPstartThink(HSD_GObj* gobj) {
    MnGlobal* g = mnGetGlobal();
    HSD_JObj* jobj = gobj->hsd_obj;
    MnSelplyPstartPanel* d = gobj->user_data;
    HSD_JObjAnimAll(jobj);
    if (d->intro_done == 0 && JObj_IsAnimPlaying(jobj) == 0) {
        d->intro_done = 1;
        JObj_AddAnimSetFrameAndRate(jobj, 1, *g->selply.pstart.scene_models, 0.0f, 1.0f);
        JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
    }
}

void mnLoadSelplyPstartSceneModels(void) {
    MnGlobal* g = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplyArchive(), &g->selply.pstart, "ScMenSelplyPstart_scene_models", 0);
}

void mnCreateSelplyPstart(s8 a) {
    HSD_GObj* e;
    HSD_JObj* jobj;
    MnGlobal* g;
    MnSelplyPstartPanel* d;
    g = mnGetGlobal();
    e = mnCreateGObj((*g->selply.pstart.scene_models)->joint, 4, 0x50);
    jobj = e->hsd_obj;
    HSD_GObj_SetupProc(e, mnSelplyPstartThink, 1);
    JObj_AddAnimSetFrameAndRate(jobj, 0, *g->selply.pstart.scene_models, 0.0f, 1.0f);
    d = mnAddElementData(e, 0x4D);
    d->intro_done = 0;
    if (a == 0) {
        HSD_JObjClearFlagsAll(GObj_GetJObjAtIndex(e, 2), 0x10);
        HSD_JObjSetFlagsAll(GObj_GetJObjAtIndex(e, 3), 0x10);
    } else {
        HSD_JObjSetFlagsAll(GObj_GetJObjAtIndex(e, 2), 0x10);
        HSD_JObjClearFlagsAll(GObj_GetJObjAtIndex(e, 3), 0x10);
    }
    g->selply.pstart.gobj[0] = e;
}

void mnDestroySelplyPstart(void) {
    MnGlobal* g = mnGetGlobal();
    if (g->selply.pstart.gobj[0] != NULL) {
        HSD_GObjFree(g->selply.pstart.gobj[0]);
        g->selply.pstart.gobj[0] = NULL;
    }
}
