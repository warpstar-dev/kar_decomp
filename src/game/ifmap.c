#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/ifwork.h"
#include "game/lbarchive.h"
#include "game/grlib.h"
#include "game/iflib.h"
#include "game/lbairride.h"
#include "game/plclearchecker.h"
#include "game/gmglobal.h"

void ifShowMap(void) {
    IfWork* w = ifGetWork();
    if (w->map.gobj != NULL) {
        ifSetVisible(w->map.gobj);
    }
}

void ifHideMap(void) {
    IfWork* w = ifGetWork();
    if (w->map.gobj != NULL) {
        ifSetHidden(w->map.gobj);
    }
}

void ifMapThink(HSD_GObj* gobj) {
}

void ifLoadMapSceneModels(void) {
    IfSceneSet2* p = &ifGetWork()->map;
    struct HSD_Archive** arc = ifGetScreenArchive();
    switch (gmGetPlyViewNum()) {
    case 1:
        lbArchive_LoadSections(*arc, &p->scene_models[0], (char*)"ScInfMap_scene_models", 0);
        break;
    case 2:
        break;
    case 3:
        lbArchive_LoadSections(*arc, &p->scene_models[1], (char*)"ScInfMap4_scene_models", 0);
        break;
    }
}

void ifCreateMap(void) {
    IfWork* w = ifGetWork();
    DynamicModelDesc** desc;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    s32 n;

    if (w->screen_split == 1) {
        desc = w->map.scene_models[0];
    } else {
        desc = w->map.scene_models[1];
    }
    switch (gmGetMap()) {
    case 0:
    case 24:
        n = 0;
        break;
    case 1:
    case 25:
        n = 4;
        break;
    case 2:
    case 26:
        n = 2;
        break;
    case 3:
    case 27:
        n = 3;
        break;
    case 4:
    case 28:
        n = 5;
        break;
    case 5:
    case 29:
        n = 1;
        break;
    case 6:
    case 30:
        n = 6;
        break;
    case 7:
    case 31:
        n = 7;
        break;
    case 8:
    case 32:
        n = 8;
        break;
    case -1:
    default:
        n = 9;
        break;
    }
    gobj = (void*)GObj_Create(0x1B, 0x1A, 0);
    jobj = HSD_JObjLoadJoint((*desc)->joint);
    GObj_AddObject(gobj, HSD_GObj_JObjKind, jobj);
    GObj_SetupGXLink(gobj, ifRenderIfVisible, 0x13, 1);
    JObj_SetAllMOBJFlags(jobj, 0x28000000);
    HSD_GObj_SetupProc(gobj, ifMapThink, 0x14);
    JObj_ReplaceMatAnimAll(jobj, *desc, n, 0.0f);
    ifAddData(gobj, 0x48, 0, 0);
    w->map.gobj = gobj;
}

void ifDestroyMap(void) {
    IfWork* w = ifGetWork();
    if (w->map.gobj != NULL) {
        ifDestroyGObj(w->map.gobj);
        w->map.gobj = NULL;
    }
}
