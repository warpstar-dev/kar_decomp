#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnpanel.h"
#include "game/lbairride.h"
#include "game/mnglobal.h"
#include "game/mnlib.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

void mnSetOpsndcursor3Selected(s8 a) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->mainmenu.opsndcursor3.gobj[0];
    if (g != NULL) {
        MnMainMenuOpsndcursor3Panel* m = g->user_data;
        if (a) {
            m->selected = 1;
        } else {
            m->selected = 0;
        }
        JObj_SetFrameAndRate(m->jobj[0], m->selected, 0.0f);
        JObj_SetFrameAndRateMOBJ(m->jobj[1], m->selected, 0.0f);
        JObj_SetFrameAndRateMOBJ(m->jobj[2], m->selected, 0.0f);
    }
}

void mnSetOpsndcursor3Value(s16 a) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->mainmenu.opsndcursor3.gobj[0];
    if (g != NULL) {
        MnMainMenuOpsndcursor3Panel* m = g->user_data;
        m->value = a;
        JObj_SetFrameAndRateTOBJ(m->jobj[1], (a % 100) / 10, 0.0f);
        JObj_SetFrameAndRateTOBJ(m->jobj[2], a % 10, 0.0f);
    }
}

void mnShowOpsndcursor3(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->mainmenu.opsndcursor3.gobj[0] != NULL) {
        mnShowElement(d->mainmenu.opsndcursor3.gobj[0]);
    }
}

void mnHideOpsndcursor3(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->mainmenu.opsndcursor3.gobj[0] != NULL) {
        mnHideElement(d->mainmenu.opsndcursor3.gobj[0]);
    }
}

static void mnOpsndcursor3Think(HSD_GObj* g) {
    (void*)mnGetGlobal();
    HSD_JObjAnimAll(g->hsd_obj);
}

void mnLoadOpsndcursor3SceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetMainMenuArchive(), &d->mainmenu.opsndcursor3, "ScMenOpsndcursor3_scene_models", 0);
}

void mnCreateOpsndcursor3(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g;
    HSD_JObj* j;
    MnMainMenuOpsndcursor3Panel* m;

    if (d->mainmenu.opsndcursor3.gobj[0] != NULL) {
        HSD_GObjFree(d->mainmenu.opsndcursor3.gobj[0]);
        d->mainmenu.opsndcursor3.gobj[0] = NULL;
    }
    g = mnCreateGObj((*d->mainmenu.opsndcursor3.scene_models)->joint, 2, 0x50);
    j = g->hsd_obj;
    HSD_GObj_SetupProc(g, mnOpsndcursor3Think, 1);
    mnAddAnim(j, *d->mainmenu.opsndcursor3.scene_models, 0.0f, 0.0f);
    m = mnAddElementData(g, 0x16);
    m->jobj[0] = GObj_GetJObjAtIndex(g, 1);
    m->jobj[1] = GObj_GetJObjAtIndex(g, 3);
    m->jobj[2] = GObj_GetJObjAtIndex(g, 2);
    m->value = 0;
    m->selected = 0;
    JObj_SetFrameAndRate(m->jobj[0], m->selected, 0.0f);
    JObj_SetFrameAndRateMOBJ(m->jobj[1], m->selected, 0.0f);
    JObj_SetFrameAndRateMOBJ(m->jobj[2], m->selected, 0.0f);
    JObj_SetFrameAndRateTOBJ(m->jobj[1], (m->value % 100) / 10, 0.0f);
    JObj_SetFrameAndRateTOBJ(m->jobj[2], m->value % 10, 0.0f);
    d->mainmenu.opsndcursor3.gobj[0] = g;
}

void mnDestroyOpsndcursor3(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->mainmenu.opsndcursor3.gobj[0] != NULL) {
        HSD_GObjFree(d->mainmenu.opsndcursor3.gobj[0]);
        d->mainmenu.opsndcursor3.gobj[0] = NULL;
    }
}
