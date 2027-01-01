#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/tobj.h"
#include "sysdolphin/baselib/mobj.h"
#include "sysdolphin/baselib/synth.h"
#include "game/mnlib.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/lbairride.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"
#include "game/lbdvd.h"

static struct HSD_MObj* mnMovieMObj; /* the material mnMovieThink puts the movie texture into */
static s32 mnMovieOpened;
static s32 var_mnMovieModeSet;

void mnSetMovieMode(s8 mode) {
    HSD_GObj* gobj = mnGetGlobal()->mainmenu.movie.gobj[0];
    if (gobj != NULL) {
        MnMainMenuMoviePanel* p = gobj->user_data;
        p->mode = mode;
        JObj_SetFrameAndRate(p->movie_jobj, p->mode, 0.0f);
        MainMenu_ResumeMovie();
        var_mnMovieModeSet = 1;
    }
}

s8 var_mnMoviePanelFrames[8] = { 0, 0, 20, 30, 0, 0, 0, 0 };

void mnOpenMoviePanel(void) {
    HSD_GObj* gobj = mnGetGlobal()->mainmenu.movie.gobj[0];
    if (gobj != NULL) {
        HSD_JObj* jobj = gobj->hsd_obj;
        MnMainMenuMoviePanel* p = gobj->user_data;
        p->state = 1;
        p->timer = 20;
        JObj_SetFrameAndRate(jobj, var_mnMoviePanelFrames[p->state], 1.0f);
        JObj_SetFrameAndRate(p->movie_jobj, p->mode, 0.0f);
        MainMenu_ResumeMovie();
    }
}

void mnCloseMoviePanel(void) {
    HSD_GObj* gobj = mnGetGlobal()->mainmenu.movie.gobj[0];
    if (gobj != NULL) {
        HSD_JObj* jobj = gobj->hsd_obj;
        MnMainMenuMoviePanel* p = gobj->user_data;
        p->state = 2;
        p->timer = 10;
        JObj_SetFrameAndRate(jobj, var_mnMoviePanelFrames[p->state], 1.0f);
        JObj_SetFrameAndRate(p->movie_jobj, p->mode, 0.0f);
        MainMenu_PauseMovie();
    }
}

void mnReopenMoviePanel(void) {
    HSD_GObj* gobj = mnGetGlobal()->mainmenu.movie.gobj[0];
    if (gobj != NULL) {
        HSD_JObj* jobj = gobj->hsd_obj;
        MnMainMenuMoviePanel* p = gobj->user_data;
        p->state = 3;
        p->timer = 10;
        JObj_SetFrameAndRate(jobj, var_mnMoviePanelFrames[p->state], 1.0f);
        JObj_SetFrameAndRate(p->movie_jobj, p->mode, 0.0f);
        MainMenu_ResumeMovie();
    }
}

static inline BOOL isBusy(void) {
    return HSD_SynthSFXGetPendingLoadCount() ? TRUE : FALSE;
}

static void mnMovieThink(HSD_GObj* gobj) {
    HSD_JObj* jobj;
    MnMainMenuMoviePanel* p;
    mnGetGlobal();
    jobj = gobj->hsd_obj;
    p = gobj->user_data;
    HSD_JObjAnimAll(jobj);
    if (p->state) {
        if (--p->timer <= 0) {
            JObj_SetAllAOBJRateByFlags(jobj, 0xFFFF, 0.0f);
            p->state = 0;
            p->timer = 0;
        }
    }
    if (mnMovieOpened) {
        if (fn_MainMenu_SetMovieRect(p->mode)) {
            HSD_MObjCompileTev(mnMovieMObj);
        }
        MainMenu_RenderMovieToTexture();
    } else if (!isBusy()) {
        if (lbDvd_PollPreload(0xFF) != 1) {
            HSD_TObj* tex;
            HSD_DObj* dobj;
            mnMovieMObj = NULL;
            tex = MainMenu_OpenMovie(8);
            jobj = GObj_GetJObjAtIndex(gobj, 5);
            if (tex != NULL) {
                for (dobj = HSD_JObjGetDObj(jobj); dobj != NULL; dobj = dobj->next) {
                    if (dobj->mobj != NULL && dobj->mobj->tobj != NULL) {
                        HSD_TObjInsertNext(dobj->mobj->tobj, tex);
                    }
                    HSD_MObjCompileTev(dobj->mobj);
                    mnMovieMObj = dobj->mobj;
                    mnMovieOpened = 1;
                    if (var_mnMovieModeSet == 0) {
                        MainMenu_PauseMovie();
                    }
                }
            }
        }
    }
}

void mnLoadMovieSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetMainMenuArchive(), &d->mainmenu.movie, "ScMenMovie_scene_models", 0);
}

void mnCreateMovie(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnMainMenuMoviePanel* p;
    MainMenu_ClearMovie();
    gobj = mnCreateElementGObj((*d->mainmenu.movie.scene_models)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnMovieThink, 1);
    mnAddAnim(jobj, *d->mainmenu.movie.scene_models, 0.0f, 0.0f);
    p = mnAddElementData(gobj, 7);
    p->state = 0;
    p->timer = 0;
    p->mode = 0;
    p->x10 = GObj_GetJObjAtIndex(gobj, 4);
    p->movie_jobj = GObj_GetJObjAtIndex(gobj, 5);
    d->mainmenu.movie.gobj[0] = gobj;
    mnMovieOpened = 0;
    var_mnMovieModeSet = 0;
}

void mnDestroyMovie(void) {
    MnGlobal* d = mnGetGlobal();
    MainMenu_CloseMovie();
    mnMovieMObj = NULL;
    if (d->mainmenu.movie.gobj[0] != NULL) {
        HSD_GObjFree(d->mainmenu.movie.gobj[0]);
        d->mainmenu.movie.gobj[0] = NULL;
    }
}
