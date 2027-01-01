#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/mnglobal.h"
#include "game/mnmenu.h"
#include "game/lbarchive.h"

void mnResultBgCtThink(HSD_GObj* g) {
    (void*)mnGetGlobal();
    HSD_JObjAnimAll(g->hsd_obj);
}

void mnLoadResultBgCtSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResultCtArchive(), &d->resultct.bg, "ScMenResultBgCt_scene_models", 0);
}

void mnCreateResultBgCt(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = mnCreateGObj((*d->resultct.bg.scene_models)->joint, 1, 0);
    HSD_JObj* jobj = g->hsd_obj;
    HSD_GObj_SetupProc(g, mnResultBgCtThink, 1);
    mnAddAnim(jobj, *d->resultct.bg.scene_models, 0.0f, 1.0f);
    mnAddElementData(g, 0x89);
    d->resultct.bg.gobj[0] = g;
}

void mnDestroyResultBgCt(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->resultct.bg.gobj[0] != NULL) {
        HSD_GObjFree(d->resultct.bg.gobj[0]);
        d->resultct.bg.gobj[0] = NULL;
    }
}
