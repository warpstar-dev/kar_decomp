#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/ifwork.h"
#include "game/greventlighthouse.h"
#include "game/lbarchive.h"
#include "game/plclearchecker.h"
#include "game/lbairride.h"

void ifShowMapbase4(void) {
    IfWork* w = ifGetWork();
    if (w->mapbase4.gobj != NULL) {
        ifSetVisible(w->mapbase4.gobj);
    }
}

void ifHideMapbase4(void) {
    IfWork* w = ifGetWork();
    if (w->mapbase4.gobj != NULL) {
        ifSetHidden(w->mapbase4.gobj);
    }
}

void fn_ifMapbase4Think(HSD_GObj* gobj) {
    ifGetWork();
}

/* The 4-player map base panel */
void ifLoadMapbase4SceneModels(void) {
    struct HSD_Archive** arch;
    IfSceneSet* out;
    ifGetWork();
    out = &ifGetWork()->mapbase4;
    arch = ifGetCommonArchive();
    switch (gmGetPlyViewNum()) {
    case 1:
        break;
    case 2:
    default:
        lbArchive_LoadSections(*arch, &out->scene_models, "ScInfMapbase4_scene_models", 0);
        break;
    }
}

void ifCreateMapbase4(void) {
    IfWork* w = ifGetWork();
    if (gmGetPlyViewNum() != 1) {
        HSD_JObj* jobj;
        HSD_GObj* gobj;
        IfData* ud;
        DynamicModelDesc** arch = w->mapbase4.scene_models;
        gobj = ifCreateGObj((*arch)->joint);
        jobj = gobj->hsd_obj;
        HSD_GObj_SetupProc(gobj, fn_ifMapbase4Think, 0x14);
        JObj_ReplaceMatAnimAll(jobj, *arch, 0.0f, 0.0f);
        ud = ifAddData(gobj, 0x24, 0, 0);
        ud->u.mapbase4.start_jobj = GObj_GetJObjAtIndex(gobj, 2);
        ud->u.mapbase4.end_jobj = GObj_GetJObjAtIndex(gobj, 1);
        HSD_JObjGetTranslation(ud->u.mapbase4.start_jobj, &ud->u.mapbase4.start_pos);
        HSD_JObjGetTranslation(ud->u.mapbase4.end_jobj, &ud->u.mapbase4.end_pos);
        w->mapbase4.gobj = gobj;
    }
}

void ifDestroyMapbase4(void) {
    IfWork* w = ifGetWork();
    if (w->mapbase4.gobj != NULL) {
        ifDestroyGObj(w->mapbase4.gobj);
        w->mapbase4.gobj = NULL;
    }
}
