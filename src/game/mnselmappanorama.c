#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnpanel.h"
#include "game/lbairride.h"
#include "game/mnglobal.h"
#include "game/mnlib.h"
#include "game/mnmenu.h"
#include "game/lbarchive.h"

void mnInitSelmapPanoramaCourse(s8 course) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->selmap.panorama.gobj[0];
    if (g != NULL) {
        HSD_JObj* j = g->hsd_obj;
        MnSelmapPanoramaPanel* m = g->user_data;
        m->course = course;
        mnAddAnim(j, *d->selmap.panorama.scene_models, course, 0.0f);
        mnHideElement(g);
    }
}

void mnSetSelmapPanoramaCourse(s8 course) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->selmap.panorama.gobj[0];
    if (g != NULL) {
        HSD_JObj* j = g->hsd_obj;
        MnSelmapPanoramaPanel* m = g->user_data;
        m->course = course;
        mnAddAnim(j, *d->selmap.panorama.scene_models, course, 0.0f);
    }
}

void fn_mnShowSelmapPanoramaAfterIntro(void) {
    mnShowSelmapPanorama();
}

void mnShowSelmapPanorama(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selmap.panorama.gobj[0] != NULL) {
        mnShowElement(d->selmap.panorama.gobj[0]);
    }
}

void mnSelmapPanoramaThink(HSD_GObj* gobj) {
}

void mnLoadSelmapPanoramaSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelmapArchive(), &d->selmap.panorama, "ScMenSelmapPanorama_scene_models", 0);
}

void mnCreateSelmapPanorama(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g;
    HSD_JObj* j;

    g = mnCreateElementGObj((*d->selmap.panorama.scene_models)->joint);
    j = g->hsd_obj;
    HSD_GObj_SetupProc(g, mnSelmapPanoramaThink, 1);
    mnAddAnim(j, *d->selmap.panorama.scene_models, 0.0f, 0.0f);
    mnAddElementData(g, 0x21);
    d->selmap.panorama.gobj[0] = g;
}

void mnDestroySelmapPanorama(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selmap.panorama.gobj[0] != NULL) {
        HSD_GObjFree(d->selmap.panorama.gobj[0]);
        d->selmap.panorama.gobj[0] = NULL;
    }
}
