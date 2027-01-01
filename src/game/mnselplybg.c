#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnmenu.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"
#include "game/mnlib.h"
#include "game/lbairride.h"

void mnSelplyBgThink(HSD_GObj* gobj) {
    HSD_JObjAnimAll(gobj->hsd_obj);
}

void mnLoadSelplyBgSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplyArchive(), &d->selply.bg, "ScMenSelplyBg_scene_models", 0);
}

void mnCreateSelplyBg(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = mnCreateGObj((*d->selply.bg.scene_models)->joint, 1, 0);
    HSD_JObj* jobj = gobj->hsd_obj;

    HSD_GObj_SetupProc(gobj, mnSelplyBgThink, 1);
    mnAddAnim(jobj, *d->selply.bg.scene_models, 0.0f, 1.0f);
    JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
    mnAddElementData(gobj, 0x3E);
    d->selply.bg.gobj[0] = gobj;
}

void mnDestroySelplyBg(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selply.bg.gobj[0] != NULL) {
        HSD_GObjFree(d->selply.bg.gobj[0]);
        d->selply.bg.gobj[0] = NULL;
    }
}
