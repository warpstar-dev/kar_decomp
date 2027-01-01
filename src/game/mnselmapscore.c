#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnmenu.h"
#include "game/mnpanel.h"
#include "game/lbairride.h"
#include "game/mnglobal.h"
#include "game/mnlib.h"
#include "game/lbarchive.h"

void mnSetSelmapScoreMode(s8 mode) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->selmap.score.gobj[0];
    if (g != NULL) {
        ((MnSelmapScorePanel*) g->user_data)->mode = mode;
        if (mode == 0) {
            mnAddAnim(g->hsd_obj, *d->selmap.score.scene_models, 0.0f, 0.0f);
        } else {
            mnAddAnim(g->hsd_obj, *d->selmap.score.scene_models, 1.0f, 0.0f);
        }
        mnHideElement(g);
        mnHideSelmapTexts();
    }
}

void mnShowSelmapScore(void);

void mnShowSelmapScoreAndTexts(void) {
    mnShowSelmapScore();
    mnShowSelmapTexts();
}

void mnShowSelmapScore(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selmap.score.gobj[0] != NULL) {
        mnShowElement(d->selmap.score.gobj[0]);
    }
}

static void mnSelmapScoreThink(HSD_GObj* gobj) {
}

void mnLoadSelmapScoreSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelmapArchive(), &d->selmap.score, "ScMenSelmapScore_scene_models", 0);
}

void mnCreateSelmapScore(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g;
    HSD_JObj* j;
    MnSelmapScorePanel* m;

    g = mnCreateElementGObj((*d->selmap.score.scene_models)->joint);
    j = g->hsd_obj;
    HSD_GObj_SetupProc(g, mnSelmapScoreThink, 1);
    m = mnAddElementData(g, 0x25);
    m->mode = 0;
    mnAddAnim(j, *d->selmap.score.scene_models, m->mode, 0.0f);
    d->selmap.score.gobj[0] = g;
}

void mnDestroySelmapScore(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selmap.score.gobj[0] != NULL) {
        HSD_GObjFree(d->selmap.score.gobj[0]);
        d->selmap.score.gobj[0] = NULL;
    }
}
