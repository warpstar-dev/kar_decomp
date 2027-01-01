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

void mnSkipResultFrameCtIntro(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->resultct.frame.gobj[0];
    if (g != NULL) {
        MnResultCtFramePanel* w = g->user_data;
        HSD_JObj* jobj = g->hsd_obj;
        w->intro_done = 1;
        JObj_AddAnimSetFrameAndRate(jobj, 1, *d->resultct.frame.scene_models, 0.0f, 1.0f);
        JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
    }
}

static void mnResultFrameCtThink(HSD_GObj* g) {
    MnGlobal* d = mnGetGlobal();
    HSD_JObj* jobj = g->hsd_obj;
    MnResultCtFramePanel* w = g->user_data;
    HSD_JObjAnimAll(jobj);
    if (w->intro_done == 0 && JObj_IsAnimPlaying(jobj) == 0) {
        w->intro_done = 1;
        JObj_AddAnimSetFrameAndRate(jobj, 1, *d->resultct.frame.scene_models, 0.0f, 1.0f);
        JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
    }
}

void mnLoadResultFrameCtSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResultCtArchive(), &d->resultct.frame, "ScMenResultFrameCt_scene_models", 0);
}

void mnCreateResultFrameCt(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = mnCreateGObj((*d->resultct.frame.scene_models)->joint, 1, 0);
    HSD_JObj* jobj = g->hsd_obj;
    MnResultCtFramePanel* w;
    HSD_GObj_SetupProc(g, mnResultFrameCtThink, 1);
    JObj_AddAnimSetFrameAndRate(jobj, 0, *d->resultct.frame.scene_models, 0.0f, 1.0f);
    w = mnAddElementData(g, 0x8A);
    w->intro_done = 0;
    d->resultct.frame.gobj[0] = g;
}

void mnDestroyResultFrameCt(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->resultct.frame.gobj[0] != NULL) {
        HSD_GObjFree(d->resultct.frame.gobj[0]);
        d->resultct.frame.gobj[0] = NULL;
    }
}
