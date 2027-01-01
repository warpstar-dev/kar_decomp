#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/mnmenu.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"

void mnResultReadyThink(HSD_GObj* gobj) {
    HSD_JObjAnimAll(gobj->hsd_obj);
}

void mnLoadResultReadySceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResultArchive(), &d->result.ready, "ScMenResultReady_scene_models", 0);
}

void mnCreateResultReady(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    gobj = mnCreateGObj((*d->result.ready.scene_models)->joint, 4, 0x50);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnResultReadyThink, 1);
    mnAddAnim(jobj, *d->result.ready.scene_models, 0.0f, 1.0f);
    mnAddElementData(gobj, 0x6B);
    d->result.ready.gobj[0] = gobj;
}

void mnDestroyResultReady(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->result.ready.gobj[0] != NULL) {
        HSD_GObjFree(d->result.ready.gobj[0]);
        d->result.ready.gobj[0] = NULL;
    }
}
