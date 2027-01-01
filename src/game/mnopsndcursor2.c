#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnpanel.h"
#include "game/lbairride.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"
#include "game/mnlib.h"
#include "game/mnmenu.h"

void mnSetOpsndcursor2Selected(s8 selected) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->mainmenu.opsndcursor2.gobj[0];
    if (g != NULL) {
        MnMainMenuOpsndcursor2Panel* m = g->user_data;
        s8 b;
        m->selected = selected;
        if (selected != 0) b = 1; else b = 0;
        JObj_SetFrameAndRate(m->jobj[0], b, 0.0f);
    }
}

void mnSetOpsndcursor2Balance(f32 balance) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->mainmenu.opsndcursor2.gobj[0];
    if (g != NULL) {
        MnMainMenuOpsndcursor2Panel* m = g->user_data;
        m->balance = balance;
        HSD_JObjSetTranslateX(m->jobj[1], m->balance);
        m->timer = 2;
        JObj_SetFrameAndRate(m->jobj[1], 0, 1.0f);
    }
}

void mnShowOpsndcursor2(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->mainmenu.opsndcursor2.gobj[0] != NULL) {
        mnShowElement(d->mainmenu.opsndcursor2.gobj[0]);
    }
}

void mnHideOpsndcursor2(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->mainmenu.opsndcursor2.gobj[0] != NULL) {
        mnHideElement(d->mainmenu.opsndcursor2.gobj[0]);
    }
}

static void mnOpsndcursor2Think(HSD_GObj* g) {
    MnMainMenuOpsndcursor2Panel* m;
    mnGetGlobal();
    m = g->user_data;
    HSD_JObjAnimAll(g->hsd_obj);
    if (m->timer > 0) {
        if (--m->timer <= 0) {
            m->timer = 0;
            JObj_SetFrameAndRate(m->jobj[1], 0, 0.0f);
        }
    }
}

void mnLoadOpsndcursor2SceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetMainMenuArchive(), &d->mainmenu.opsndcursor2, "ScMenOpsndcursor2_scene_models", 0);
}

void mnCreateOpsndcursor2(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g;
    HSD_JObj* j;
    MnMainMenuOpsndcursor2Panel* m;

    if (d->mainmenu.opsndcursor2.gobj[0] != NULL) {
        HSD_GObjFree(d->mainmenu.opsndcursor2.gobj[0]);
        d->mainmenu.opsndcursor2.gobj[0] = NULL;
    }
    g = mnCreateGObj((*d->mainmenu.opsndcursor2.scene_models)->joint, 2, 0x50);
    j = g->hsd_obj;
    HSD_GObj_SetupProc(g, mnOpsndcursor2Think, 1);
    mnAddAnim(j, *d->mainmenu.opsndcursor2.scene_models, 0.0f, 0.0f);
    m = mnAddElementData(g, 0x15);
    m->jobj[0] = GObj_GetJObjAtIndex(g, 1);
    m->jobj[1] = GObj_GetJObjAtIndex(g, 4);
    m->selected = 0;
    m->timer = 0;
    m->balance = 0;
    HSD_JObjSetTranslateX(m->jobj[1], m->balance);
    JObj_SetFrameAndRate(m->jobj[0], (s8)(m->selected != 0), 0.0f);
    JObj_SetFrameAndRate(m->jobj[1], 0, 0.0f);
    d->mainmenu.opsndcursor2.gobj[0] = g;
}

void mnDestroyOpsndcursor2(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->mainmenu.opsndcursor2.gobj[0] != NULL) {
        HSD_GObjFree(d->mainmenu.opsndcursor2.gobj[0]);
        d->mainmenu.opsndcursor2.gobj[0] = NULL;
    }
}
