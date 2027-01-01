#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/ifwork.h"
#include "game/gmglobal.h"
#include "game/lbarchive.h"
#include "game/iflib.h"

void ifReplayThink(HSD_GObj* gobj) {
    (u8*)ifGetWork();
    HSD_JObjAnimAll(gobj->hsd_obj);
    if (gmIsReplay() == -1) {
        ifDestroyReplay();
    }
}

void ifLoadReplaySceneModels(void) {
    IfWork* w = ifGetWork();
    lbArchive_LoadSections(*ifGetCommonArchive(), &w->replay.scene_models, "ScInfReplay_scene_models", 0);
}

void ifCreateReplay(void) {
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    DynamicModelDesc** desc;
    IfWork* w = ifGetWork();
    desc = w->replay.scene_models;
    gobj = ifCreateGObjEx((*desc)->joint, 0x1B, 0x15, 1);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, ifReplayThink, 0x14);
    JObj_ReplaceMatAnimAll(jobj, *desc, 0.0f, 1.0f);
    ifAddData(gobj, 0x4A, 0, 0);
    w->replay.gobj = gobj;
}

void ifDestroyReplay(void) {
    IfWork* w = ifGetWork();
    if (w->replay.gobj != NULL) {
        ifDestroyGObj(w->replay.gobj);
        w->replay.gobj = NULL;
    }
}
