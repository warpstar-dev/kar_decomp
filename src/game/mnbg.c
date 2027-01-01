#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnpanel.h"
#include "game/mnglobal.h"
#include "game/mnmenu.h"
#include "game/lbarchive.h"
#include "game/lbairride.h"
#include "game/mnlib.h"

#define ABS(x) ((x) < 0 ? -(x) : (x))

void mnBackgroundThink(HSD_GObj* gobj) {
    MnMainMenuBgPanel* f = gobj->user_data;
    HSD_JObj* jobj = gobj->hsd_obj;
    if (f->timer > 0) {
        HSD_MObj* mobj;
        f->timer--;
        f->col.r += (mnBackgroundColors[f->idx].r - f->col.r) / f->timer;
        f->col.g += (mnBackgroundColors[f->idx].g - f->col.g) / f->timer;
        f->col.b += (mnBackgroundColors[f->idx].b - f->col.b) / f->timer;
        if (f->timer <= 0) {
            f->col = mnBackgroundColors[f->idx];
        }
        if (ABS(f->col.r - mnBackgroundColors[f->idx].r) <= 1 &&
            ABS(f->col.g - mnBackgroundColors[f->idx].g) <= 1 &&
            ABS(f->col.b - mnBackgroundColors[f->idx].b) <= 1) {
            f->col = mnBackgroundColors[f->idx];
        }
        mobj = f->color_jobj->u.dobj->mobj;
        mobj->mat->diffuse.r = f->col.r;
        mobj->mat->diffuse.g = f->col.g;
        mobj->mat->diffuse.b = f->col.b;
    }
    HSD_JObjAnimAll(jobj);
}

void mnLoadBgSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetMainMenuArchive(), &d->mainmenu.bg, "ScMenBg_scene_models", 0);
}

void mnCreateBackground(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = mnCreateElementGObj((*d->mainmenu.bg.scene_models)->joint);
    HSD_JObj* jobj = gobj->hsd_obj;
    MnMainMenuBgPanel* f;
    HSD_GObj_SetupProc(gobj, mnBackgroundThink, 1);
    mnAddAnim(jobj, *d->mainmenu.bg.scene_models, 0.0f, 1.0f);
    f = mnAddElementData(gobj, 0);
    f->idx = 1;
    f->timer = 0;
    f->col = mnBackgroundColors[f->idx];
    f->color_jobj = GObj_GetJObjAtIndex(gobj, 1);
    d->mainmenu.bg.gobj[0] = gobj;
}

void mnFadeBackgroundColor(s8 idx) {
    HSD_GObj* gobj = mnGetGlobal()->mainmenu.bg.gobj[0];
    if (gobj != NULL) {
        MnMainMenuBgPanel* f = gobj->user_data;
        f->idx = idx;
        f->timer = 8;
    }
}

void mnSetBackgroundColor(s8 idx) {
    HSD_GObj* gobj = mnGetGlobal()->mainmenu.bg.gobj[0];
    if (gobj != NULL) {
        MnMainMenuBgPanel* f = gobj->user_data;
        HSD_MObj* mobj;
        f->idx = idx;
        f->timer = 0;
        f->col = mnBackgroundColors[f->idx];
        mobj = f->color_jobj->u.dobj->mobj;
        mobj->mat->diffuse.r = f->col.r;
        mobj->mat->diffuse.g = f->col.g;
        mobj->mat->diffuse.b = f->col.b;
    }
}

void mnDestroyBackground(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->mainmenu.bg.gobj[0] != NULL) {
        HSD_GObjFree(d->mainmenu.bg.gobj[0]);
        d->mainmenu.bg.gobj[0] = NULL;
    }
}
