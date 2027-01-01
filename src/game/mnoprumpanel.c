#include "types.h"
#include "dolphin/mtxtypes.h"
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

void mnGetOprumpanelPos(s8 i, Vec3* out) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->mainmenu.oprumpanel.gobj[0];
    if (gobj != NULL) {
        MnMainMenuOprumPanel* w = gobj->user_data;
        *out = w->pos[i];
    }
}

void mnCloseOprumpanel(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->mainmenu.oprumpanel.gobj[0];
    if (gobj != NULL) {
        MnMainMenuOprumPanel* w = gobj->user_data;
        JObj_AddAnimSetFrameAndRate(gobj->hsd_obj, 1, *d->mainmenu.oprumpanel.scene_models, 0.0f, 1.0f);
        w->state = 2;
    }
}

static inline void updPos(HSD_GObj* gobj) {
    MnMainMenuOprumPanel* w = gobj->user_data;
    s32 i;
    for (i = 0; i < 4; i++) {
        JObj_GetWorldPosition(w->jobjs[i], NULL, &w->pos[i]);
    }
}

static void mnOprumpanelThink(HSD_GObj* gobj) {
    HSD_JObj* jobj;
    MnGlobal* d;
    MnMainMenuOprumPanel* w;
    d = mnGetGlobal();
    jobj = gobj->hsd_obj;
    w = gobj->user_data;
    HSD_JObjAnimAll(jobj);
    updPos(gobj);
    if (w->state != 0 && JObj_IsAnimPlaying(jobj) == 0) {
        if (w->state == 2) {
            w->state = 0;
            mnDestroyAllOprumcont();
            mnDestroyAllOprumnocon();
            mnDestroyOprumonoff();
            HSD_GObjFree(d->mainmenu.oprumpanel.gobj[0]);
            d->mainmenu.oprumpanel.gobj[0] = NULL;
        } else {
            w->state = 0;
        }
    }
}

void mnLoadOprumpanelSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetMainMenuArchive(), &d->mainmenu.oprumpanel, "ScMenOprumpanel_scene_models", 0);
}

void mnCreateOprumpanel(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnMainMenuOprumPanel* w;
    if (d->mainmenu.oprumpanel.gobj[0] != NULL) {
        HSD_GObjFree(d->mainmenu.oprumpanel.gobj[0]);
        d->mainmenu.oprumpanel.gobj[0] = NULL;
    }
    gobj = mnCreateElementGObj((*d->mainmenu.oprumpanel.scene_models)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnOprumpanelThink, 1);
    w = mnAddElementData(gobj, 13);
    w->jobjs[0] = GObj_GetJObjAtIndex(gobj, 3);
    w->jobjs[1] = GObj_GetJObjAtIndex(gobj, 4);
    w->jobjs[2] = GObj_GetJObjAtIndex(gobj, 5);
    w->jobjs[3] = GObj_GetJObjAtIndex(gobj, 6);
    JObj_AddAnimSetFrameAndRate(jobj, 0, *d->mainmenu.oprumpanel.scene_models, 0.0f, 1.0f);
    w->state = 1;
    d->mainmenu.oprumpanel.gobj[0] = gobj;
}

void mnDestroyOprumpanel(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->mainmenu.oprumpanel.gobj[0] != NULL) {
        HSD_GObjFree(d->mainmenu.oprumpanel.gobj[0]);
        d->mainmenu.oprumpanel.gobj[0] = NULL;
    }
}
