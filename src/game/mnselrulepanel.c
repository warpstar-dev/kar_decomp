#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnpanel.h"
#include "game/mnlib.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"
#include "game/lbairride.h"

void mnStartSelrulePanelSecondPage(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->selrule.panel.gobj[0];
    if (g != NULL) {
        void* p = d->selrule.panel.scene_models;
        JObj_AddAnimSetFrameAndRate(g->hsd_obj, 1, *(void**)p, 0.0f,
                    1.0f);
    }
}

void mnStartSelrulePanelFirstPage(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->selrule.panel.gobj[0];
    if (g != NULL) {
        void* p = d->selrule.panel.scene_models;
        JObj_AddAnimSetFrameAndRate(g->hsd_obj, 2, *(void**)p, 0.0f,
                    1.0f);
    }
}

static void mnSelrulePanelThink(HSD_GObj* gobj) {
    MnSelrulePanel* w;

    w = gobj->user_data;
    HSD_JObjAnimAll(gobj->hsd_obj);
    if (w->timer > 0) {
        if (--w->timer <= 0) {
            mnShowSisFirstText();
        }
    }
}

void mnLoadSelrulePanelSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelruleArchive(), &d->selrule.panel, "ScMenSelrulePanel_scene_models", 0);
}

void mnCreateSelrulePanel(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = mnCreateGObj((*d->selrule.panel.scene_models)->joint, 1, 0);
    HSD_JObj* jobj = g->hsd_obj;
    MnSelrulePanel* w;

    HSD_GObj_SetupProc(g, mnSelrulePanelThink, 1);
    JObj_AddAnimSetFrameAndRate(jobj, 0, *d->selrule.panel.scene_models,
                0.0f, 1.0f);
    w = mnAddElementData(g, 0xA3);
    w->timer = 5;
    d->selrule.panel.gobj[0] = g;
}

void mnDestroySelrulePanel(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selrule.panel.gobj[0] != NULL) {
        HSD_GObjFree(d->selrule.panel.gobj[0]);
        d->selrule.panel.gobj[0] = NULL;
    }
}
