#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnmenu.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"
#include "game/mnlib.h"

void mnRadarctLoadingThink(HSD_GObj* gobj) {
    HSD_JObjAnimAll(gobj->hsd_obj);
}

void mnLoadRadarctLoadingSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetRadarctArchive(), &d->radarct.loading, "ScMenRadarctLoading_scene_models", 0);
}

void mnCreateRadarctLoading(void) {
    MnGlobal* d;
    HSD_GObj* gobj;
    HSD_JObj* jobj;

    d = mnGetGlobal();
    gobj = mnCreateElementGObj((*d->radarct.loading.scene_models)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnRadarctLoadingThink, 1);
    mnAddAnim(jobj, *d->radarct.loading.scene_models, 0.0f, 1.0f);
    mnAddElementData(gobj, 0xB3);
    d->radarct.loading.gobj[0] = gobj;
}

void mnStartRadarctLoadingLeave(void) {
    MnGlobal* d = mnGetGlobal();
    JObj_AddAnimSetFrameAndRate((d->radarct.loading.gobj[0])->hsd_obj, 1, *d->radarct.loading.scene_models, 0.0f, 1.0f);
}

void mnDestroyRadarctLoading(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->radarct.loading.gobj[0] != NULL) {
        HSD_GObjFree(d->radarct.loading.gobj[0]);
        d->radarct.loading.gobj[0] = NULL;
    }
}
