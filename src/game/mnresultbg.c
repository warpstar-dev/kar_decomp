#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/lbairride.h"
#include "game/mnglobal.h"
#include "game/mnlib.h"
#include "game/mnpanel.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

void mnSkipResultBgIntro(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->result.bg.gobj[0];
    if (gobj != NULL) {
        MnResultBgPanel* u = gobj->user_data;
        HSD_JObj* jobj = gobj->hsd_obj;
        if (u->intro_done == 0) {
            u->intro_done = 1;
            JObj_AddAnimSetFrameAndRate(jobj, 1, *d->result.bg.scene_models, 0.0f, 1.0f);
            JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
        }
    }
}

static void mnResultBgThink(HSD_GObj* gobj) {
    MnGlobal* d = mnGetGlobal();
    HSD_JObj* jobj = gobj->hsd_obj;
    MnResultBgPanel* u = gobj->user_data;
    HSD_JObjAnimAll(jobj);
    if (u->intro_done == 0 && !(BOOL)JObj_IsAnimPlaying(jobj)) {
        u->intro_done = 1;
        JObj_AddAnimSetFrameAndRate(jobj, 1, *d->result.bg.scene_models, 0.0f, 1.0f);
        JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
    }
}

void mnLoadResultBgSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResultArchive(), &d->result.bg, "ScMenResultBg_scene_models", 0);
}

void mnCreateResultBg(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnResultBgPanel* u;
    gobj = mnCreateGObj((*d->result.bg.scene_models)->joint, 1, 0);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnResultBgThink, 1);
    JObj_AddAnimSetFrameAndRate(jobj, 0, *d->result.bg.scene_models, 0.0f, 1.0f);
    u = mnAddElementData(gobj, 0x66);
    u->intro_done = 0;
    d->result.bg.gobj[0] = gobj;
}

void mnDestroyResultBg(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->result.bg.gobj[0] != NULL) {
        HSD_GObjFree(d->result.bg.gobj[0]);
        d->result.bg.gobj[0] = NULL;
    }
}
