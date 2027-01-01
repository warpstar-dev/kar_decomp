#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/iflib.h"
#include "game/ifwork.h"
#include "game/lbarchive.h"
#include "game/plclearchecker.h"

void ifResultTimeNewThink(HSD_GObj* gobj) {
    HSD_JObjAnimAll(gobj->hsd_obj);
}

void ifLoadResultTimeNewSceneModels(void) {
    IfWork* w = ifGetWork();
    lbArchive_LoadSections(*ifGetScreenArchive(), &w->resulttimenew.scene_models, "ScInfResulttimenew_scene_models", 0);
}

void ifCreateResultTimeNew(s32 player) {
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    DynamicModelDesc** desc;
    IfWork* w = ifGetWork();
    if (gmGetPlyViewNum() == 1) {
        desc = w->resulttimenew.scene_models;
    } else {
        return;
    }
    gobj = ifCreateGObjEx((*desc)->joint, 0x1B, 0x15, 1);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, ifResultTimeNewThink, 0x14);
    JObj_ReplaceMatAnimAll(jobj, *desc, 0.0f, 1.0f);
    ifAddData(gobj, 0x47, player, 0);
    w->resulttimenew.gobj = gobj;
}
