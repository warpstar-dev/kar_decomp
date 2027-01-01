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

static void mnSelruleBgThink(HSD_GObj* g) {
    MnGlobal* d = mnGetGlobal();
    HSD_JObj* jobj = g->hsd_obj;
    MnSelruleBgPanel* w = g->user_data;
    HSD_JObjAnimAll(jobj);
    if (w->intro_done == 0 && JObj_IsAnimPlaying(jobj) == 0) {
        w->intro_done = 1;
        JObj_AddAnimSetFrameAndRate(jobj, 1, *d->selrule.bg.scene_models, 0.0f, 1.0f);
        JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
    }
}

void mnLoadSelruleBgSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelruleArchive(), &d->selrule.bg, "ScMenSelruleBg_scene_models", 0);
}

void mnLoadSelruleBgm2dSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelruleArchive(), &d->selrule.bg, "ScMenSelruleBgm2d_scene_models", 0);
}

void mnLoadSelruleBgCtSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelruleArchive(), &d->selrule.bg, "ScMenSelruleBgCt_scene_models", 0);
}

void mnCreateSelruleBg(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnSelruleBgPanel* u;
    gobj = mnCreateGObj((*d->selrule.bg.scene_models)->joint, 1, 0);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnSelruleBgThink, 1);
    JObj_AddAnimSetFrameAndRate(jobj, 0, *d->selrule.bg.scene_models, 0.0f, 1.0f);
    u = mnAddElementData(gobj, 0xA2);
    u->intro_done = 0;
    d->selrule.bg.gobj[0] = gobj;
}

void mnDestroySelruleBg(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selrule.bg.gobj[0] != NULL) {
        HSD_GObjFree(d->selrule.bg.gobj[0]);
        d->selrule.bg.gobj[0] = NULL;
    }
}
