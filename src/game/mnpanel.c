#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnlib.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/lbairride.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

void mnStartMenuDescription(void) {
    HSD_GObj* gobj = mnGetGlobal()->mainmenu.panel.gobj[0];
    if (gobj != NULL) {
        MnMainMenuPanel* p = gobj->user_data;
        p->var_description_timer = 6;
        JObj_SetFrameAndRateTOBJ(p->var_description_jobj, 0, 1.0f);
    }
}

void mnAnimateMenuNameInitial(s8 name) {
    HSD_GObj* gobj = mnGetGlobal()->mainmenu.panel.gobj[0];
    if (gobj != NULL) {
        MnMainMenuPanel* p = gobj->user_data;
        p->name = name;
        p->animating = 1;
        p->timer = 10;
        JObj_SetFrameAndRate(p->var_change_jobj, 20, 1.0f);
        JObj_SetFrameAndRateMOBJ(p->name_jobj, 0, 0.0f);
        HSD_JObjSetFlagsAll(p->var_hidden_on_change, 0x10);
        mnHideSisFirstText();
    }
}

void mnAnimateMenuNameAdvance(s8 name) {
    HSD_GObj* gobj = mnGetGlobal()->mainmenu.panel.gobj[0];
    if (gobj != NULL) {
        MnMainMenuPanel* p = gobj->user_data;
        p->name = name;
        p->animating = 1;
        p->timer = 10;
        JObj_SetFrameAndRate(p->var_change_jobj, 0, 1.0f);
        JObj_SetFrameAndRateMOBJ(p->name_jobj, 5, 1.0f);
        HSD_JObjSetFlagsAll(p->var_hidden_on_change, 0x10);
        mnHideSisFirstText();
    }
}

void mnAnimateMenuNameRegress(s8 name) {
    HSD_GObj* gobj = mnGetGlobal()->mainmenu.panel.gobj[0];
    if (gobj != NULL) {
        MnMainMenuPanel* p = gobj->user_data;
        p->name = name;
        p->animating = 1;
        p->timer = 10;
        JObj_SetFrameAndRate(p->var_change_jobj, 10, 1.0f);
        JObj_SetFrameAndRateMOBJ(p->name_jobj, 5, 1.0f);
        HSD_JObjSetFlagsAll(p->var_hidden_on_change, 0x10);
        mnHideSisFirstText();
    }
}

static void mnPanelThink(HSD_GObj* gobj) {
    MnMainMenuPanel* p;
    mnGetGlobal();
    p = gobj->user_data;
    HSD_JObjAnimAll(gobj->hsd_obj);
    if (p->animating) {
        p->timer--;
        if (p->timer == 5) {
            JObj_SetFrameAndRateMOBJ(p->name_jobj, 0, 1.0f);
            JObj_SetFrameAndRateTOBJ(p->name_jobj, p->name, 0.0f);
        } else if (p->timer == 1) {
            HSD_AObjSetRate(p->var_change_jobj->aobj, 0.0f);
            JObj_SetAllAOBJRateByFlags(p->name_jobj, 0xFFFF, 0.0f);
        } else if (p->timer <= 0) {
            HSD_GObj* g;
            p->animating = 0;
            p->timer = 0;
            HSD_JObjClearFlagsAll(p->var_hidden_on_change, 0x10);
            g = mnGetGlobal()->mainmenu.panel.gobj[0];
            if (g != NULL) {
                MnMainMenuPanel* q = g->user_data;
                q->var_description_timer = 8;
                JObj_SetFrameAndRateTOBJ(q->var_description_jobj, 7, 1.0f);
            }
            mnShowSisFirstText();
        }
    }
    if (p->var_description_timer) {
        p->var_description_timer--;
        if (p->var_description_timer <= 0.0f) {
            JObj_SetFrameAndRateTOBJ(p->var_description_jobj, 0, 0.0f);
        }
    }
}

void mnLoadPanelSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetMainMenuArchive(), &d->mainmenu.panel, "ScMenPanel_scene_models", 0);
}

void mnCreatePanel(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = mnCreateGObj((*d->mainmenu.panel.scene_models)->joint, 2, 30);
    HSD_JObj* jobj = gobj->hsd_obj;
    MnMainMenuPanel* p;
    HSD_GObj_SetupProc(gobj, mnPanelThink, 1);
    mnAddAnim(jobj, *d->mainmenu.panel.scene_models, 0.0f, 0.0f);
    p = mnAddElementData(gobj, 3);
    p->var_description_jobj = GObj_GetJObjAtIndex(gobj, 3);
    p->var_change_jobj = GObj_GetJObjAtIndex(gobj, 6);
    p->name_jobj = GObj_GetJObjAtIndex(gobj, 9);
    p->var_hidden_on_change = GObj_GetJObjAtIndex(gobj, 1);
    p->animating = 0;
    p->timer = 0;
    p->var_description_timer = 0;
    d->mainmenu.panel.gobj[0] = gobj;
}

void mnDestroyPanel(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->mainmenu.panel.gobj[0] != NULL) {
        HSD_GObjFree(d->mainmenu.panel.gobj[0]);
        d->mainmenu.panel.gobj[0] = NULL;
    }
}
