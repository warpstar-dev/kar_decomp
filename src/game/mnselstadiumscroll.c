#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/mnmenu.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/lbarchive.h"

void fn_mnShowSelstadiumScrollAfterDelay(void) {
    mnShowSelstadiumScroll();
}

void mnInitSelstadiumScrollPos(f32 y) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->selstadium.scroll.gobj[0];
    if (gobj != NULL) {
        HSD_JObjSetTranslateY(((MnSelstadiumScrollPanel*)gobj->user_data)->scroll_jobj, (-10.0f) * y);
        mnHideElement(gobj);
    }
}

void mnSetSelstadiumScrollPos(f32 y) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->selstadium.scroll.gobj[0];
    if (gobj != NULL) {
        HSD_JObjSetTranslateY(((MnSelstadiumScrollPanel*)gobj->user_data)->scroll_jobj, (-10.0f) * y);
    }
}

void mnShowSelstadiumScroll(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selstadium.scroll.gobj[0] != NULL) {
        mnShowElement(d->selstadium.scroll.gobj[0]);
    }
}

static void mnSelstadiumScrollThink(HSD_GObj* gobj) {
    HSD_JObjAnimAll(gobj->hsd_obj);
}

void mnLoadSelstadiumScrollSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelstadiumArchive(), &d->selstadium.scroll, "ScMenSelstadiumScroll_scene_models", 0);
}

void mnCreateSelstadiumScroll(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnSelstadiumScrollPanel* u;
    gobj = mnCreateElementGObj((*d->selstadium.scroll.scene_models)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnSelstadiumScrollThink, 1);
    mnAddAnim(jobj, *d->selstadium.scroll.scene_models, 0.0f, 1.0f);
    u = mnAddElementData(gobj, 0x1E);
    u->scroll_jobj = GObj_GetJObjAtIndex(gobj, 1);
    d->selstadium.scroll.gobj[0] = gobj;
}

void mnDestroySelstadiumScroll(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selstadium.scroll.gobj[0] != NULL) {
        HSD_GObjFree(d->selstadium.scroll.gobj[0]);
        d->selstadium.scroll.gobj[0] = NULL;
    }
}
