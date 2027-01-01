#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnlib.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/lbairride.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

void mnSkipResultBgm2dIntro(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->resultm2d.bg.gobj[0];
    if (g != NULL) {
        MnResultM2dBgPanel* w = g->user_data;
        HSD_JObj* jobj = g->hsd_obj;
        if (w->intro_done == 0) {
            w->intro_done = 1;
            JObj_AddAnimSetFrameAndRate(jobj, 1, *d->resultm2d.bg.scene_models, 0.0f, 1.0f);
            JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
        }
    }
}

static void mnResultBgm2dThink(HSD_GObj* g) {
    MnGlobal* d = mnGetGlobal();
    HSD_JObj* jobj = g->hsd_obj;
    MnResultM2dBgPanel* w = g->user_data;
    HSD_JObjAnimAll(jobj);
    if (w->intro_done == 0 && JObj_IsAnimPlaying(jobj) == 0) {
        w->intro_done = 1;
        JObj_AddAnimSetFrameAndRate(jobj, 1, *d->resultm2d.bg.scene_models, 0.0f, 1.0f);
        JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
    }
}

void mnLoadResultBgm2dSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResultm2dArchive(), &d->resultm2d.bg, "ScMenResultBgm2d_scene_models", 0);
}

void mnCreateResultBgm2d(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = mnCreateGObj((*d->resultm2d.bg.scene_models)->joint, 1, 0);
    HSD_JObj* jobj = g->hsd_obj;
    MnResultM2dBgPanel* w;
    HSD_GObj_SetupProc(g, mnResultBgm2dThink, 1);
    JObj_AddAnimSetFrameAndRate(jobj, 0, *d->resultm2d.bg.scene_models, 0.0f, 1.0f);
    w = mnAddElementData(g, 0x9B);
    w->intro_done = 0;
    d->resultm2d.bg.gobj[0] = g;
}

void mnDestroyResultBgm2d(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->resultm2d.bg.gobj[0] != NULL) {
        HSD_GObjFree(d->resultm2d.bg.gobj[0]);
        d->resultm2d.bg.gobj[0] = NULL;
    }
}
