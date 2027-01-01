#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnmenu.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"
#include "game/mnlib.h"
#include "game/lbairride.h"

void mnSelplyBgCtThink(HSD_GObj* gobj) {
    HSD_JObjAnimAll(gobj->hsd_obj);
}

void mnLoadSelplyBgCtSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplyCtArchive(), &d->selplyct.bg, "ScMenSelplyBgCt_scene_models", 0);
}

void mnCreateSelplyBgCt(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = mnCreateGObj((*d->selplyct.bg.scene_models)->joint, 1, 0);
    HSD_JObj* jobj = g->hsd_obj;
    HSD_GObj_SetupProc(g, mnSelplyBgCtThink, 1);
    mnAddAnim(jobj, *d->selplyct.bg.scene_models, 0.0f, 1.0f);
    JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
    mnAddElementData(g, 0x52);
    d->selplyct.bg.gobj[0] = g;
}

void mnDestroySelplyBgCt(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selplyct.bg.gobj[0] != NULL) {
        HSD_GObjFree(d->selplyct.bg.gobj[0]);
        d->selplyct.bg.gobj[0] = NULL;
    }
}
