#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/mnmenu.h"
#include "game/mnlib.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/lbarchive.h"

void mnSetSelmapScorem2dMode(s8 mode) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->selmapm2d.score.gobj[0];
    if (gobj != NULL) {
        ((MnSelmapM2dScorePanel*)gobj->user_data)->mode = mode;
        if (mode == 0) {
            mnAddAnim(gobj->hsd_obj, *d->selmapm2d.score.scene_models, 0.0f, 0.0f);
        } else {
            mnAddAnim(gobj->hsd_obj, *d->selmapm2d.score.scene_models, 1.0f, 0.0f);
        }
        mnHideElement(gobj);
        mnHideSelmap2dTexts();
    }
}

void mnShowSelmapScorem2d(void);

void mnShowSelmapScorem2dAndTexts(void) {
    mnShowSelmapScorem2d();
    mnShowSelmap2dTexts();
}

void mnShowSelmapScorem2d(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selmapm2d.score.gobj[0] != NULL) {
        mnShowElement(d->selmapm2d.score.gobj[0]);
    }
}

static void mnSelmapScorem2dThink(HSD_GObj* gobj) {
}

void mnLoadSelmapScorem2dSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelmapm2dArchive(), &d->selmapm2d.score, "ScMenSelmapScorem2d_scene_models", 0);
}

void mnCreateSelmapScorem2d(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = mnCreateElementGObj((*d->selmapm2d.score.scene_models)->joint);
    HSD_JObj* jobj = gobj->hsd_obj;
    MnSelmapM2dScorePanel* user;

    HSD_GObj_SetupProc(gobj, mnSelmapScorem2dThink, 1);
    user = mnAddElementData(gobj, 0x2C);
    user->mode = 0;
    mnAddAnim(jobj, *d->selmapm2d.score.scene_models, user->mode, 0.0f);
    d->selmapm2d.score.gobj[0] = gobj;
}

void mnDestroySelmapScorem2d(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selmapm2d.score.gobj[0] != NULL) {
        HSD_GObjFree(d->selmapm2d.score.gobj[0]);
        d->selmapm2d.score.gobj[0] = NULL;
    }
}
