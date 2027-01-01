#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnmenu.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"
#include "game/mnlib.h"

void mnRadarctBgThink(HSD_GObj* gobj) {
    HSD_JObjAnimAll(gobj->hsd_obj);
}

void mnLoadRadarctBgSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetRadarctArchive(), &d->radarct.bg, "ScMenRadarctBg_scene_models", 0);
}

void mnCreateRadarctBg(void) {
    MnGlobal* d;
    HSD_GObj* gobj;
    HSD_JObj* jobj;

    d = mnGetGlobal();
    gobj = mnCreateGObj((*d->radarct.bg.scene_models)->joint, 1, 0);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnRadarctBgThink, 1);
    mnAddAnim(jobj, *d->radarct.bg.scene_models, 0.0f, 1.0f);
    mnAddElementData(gobj, 0xAD);
    d->radarct.bg.gobj[0] = gobj;
}

void mnDestroyRadarctBg(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->radarct.bg.gobj[0] != NULL) {
        HSD_GObjFree(d->radarct.bg.gobj[0]);
        d->radarct.bg.gobj[0] = NULL;
    }
}
