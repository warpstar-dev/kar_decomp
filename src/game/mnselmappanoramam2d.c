#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/mnlib.h"
#include "game/mnglobal.h"
#include "game/mnmenu.h"
#include "game/lbarchive.h"

void mnInitSelmapPanoramam2dCourse(s8 n) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->selmapm2d.panorama.gobj[0];
    if (gobj != NULL) {
        HSD_JObj* jobj = gobj->hsd_obj;
        u8* user = gobj->user_data;
        user[0xC] = n;
        mnAddAnim(jobj, *d->selmapm2d.panorama.scene_models, n, 0.0f);
        mnHideElement(gobj);
    }
}

void mnSetSelmapPanoramam2dCourse(s8 n) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->selmapm2d.panorama.gobj[0];
    if (gobj != NULL) {
        HSD_JObj* jobj = gobj->hsd_obj;
        u8* user = gobj->user_data;
        user[0xC] = n;
        mnAddAnim(jobj, *d->selmapm2d.panorama.scene_models, n, 0.0f);
    }
}

void fn_mnShowSelmapPanoramam2dAfterIntro(void) {
    mnShowSelmapPanoramam2d();
}

void mnShowSelmapPanoramam2d(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selmapm2d.panorama.gobj[0] != NULL) {
        mnShowElement(d->selmapm2d.panorama.gobj[0]);
    }
}

void mnSelmapPanoramam2dThink(HSD_GObj* gobj) {
}

void mnLoadSelmapPanoramam2dSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelmapm2dArchive(), &d->selmapm2d.panorama, "ScMenSelmapPanoramam2d_scene_models", 0);
}

void mnCreateSelmapPanoramam2d(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = mnCreateElementGObj((*d->selmapm2d.panorama.scene_models)->joint);
    HSD_JObj* jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnSelmapPanoramam2dThink, 1);
    mnAddAnim(jobj, *d->selmapm2d.panorama.scene_models, 0.0f, 0.0f);
    mnAddElementData(gobj, 0x28);
    d->selmapm2d.panorama.gobj[0] = gobj;
}

void mnDestroySelmapPanoramam2d(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selmapm2d.panorama.gobj[0] != NULL) {
        HSD_GObjFree(d->selmapm2d.panorama.gobj[0]);
        d->selmapm2d.panorama.gobj[0] = NULL;
    }
}
