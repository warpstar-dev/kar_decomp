#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnmenu.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"
#include "game/mnlib.h"

void mnSelmapFramem2dThink(HSD_GObj* gobj) {
    HSD_JObjAnimAll(gobj->hsd_obj);
}

void mnLoadSelmapFramem2dSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelmapm2dArchive(), &d->selmapm2d.frame, "ScMenSelmapFramem2d_scene_models", 0);
}

void mnCreateSelmapFramem2d(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = mnCreateElementGObj((*d->selmapm2d.frame.scene_models)->joint);
    HSD_JObj* jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnSelmapFramem2dThink, 1);
    mnAddAnim(jobj, *d->selmapm2d.frame.scene_models, 0.0f, 1.0f);
    mnAddElementData(gobj, 0x27);
    d->selmapm2d.frame.gobj[0] = gobj;
}

void mnDestroySelmapFramem2d(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selmapm2d.frame.gobj[0] != NULL) {
        HSD_GObjFree(d->selmapm2d.frame.gobj[0]);
        d->selmapm2d.frame.gobj[0] = NULL;
    }
}
