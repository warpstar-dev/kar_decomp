#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/gmglobal.h"
#include "game/greventlighthouse.h"
#include "game/iflib.h"
#include "game/ifwork.h"
#include "game/lbarchive.h"
#include "game/plclearchecker.h"
#include "game/gmmain.h"
#include "game/lbairride.h"

void ifPauseThink(HSD_GObj* gobj) {
    IfData* d;
    s8 v;
    ifGetWork();
    d = gobj->user_data;
    v = gmGetPauseCursor();
    if (v == -1) {
        ifDestroyPause();
    } else if (d->u.pause.cursor != v) {
        d->u.pause.cursor = v;
        if (d->u.pause.cursor_jobj != NULL) {
            ifUpdateElement(d->u.pause.cursor_jobj, d->u.pause.cursor);
        }
    }
}

void ifLoadPauseSceneModels(void) {
    IfSceneSet3* out = &ifGetWork()->pause;
    struct HSD_Archive** arch = ifGetScreenArchive();
    if (DbIsExpoBuild != 0) {
        lbArchive_LoadSections(*arch, &out->scene_models[0], "ScInfPause_scene_models", 0);
        return;
    }
    switch (gmGetPlyViewNum()) {
    case 1:
        lbArchive_LoadSections(*arch, &out->scene_models[0], "ScInfPause_scene_models", 0);
        break;
    case 2:
        lbArchive_LoadSections(*arch, &out->scene_models[1], "ScInfPause2_scene_models", 0);
        break;
    default:
        lbArchive_LoadSections(*arch, &out->scene_models[2], "ScInfPause4_scene_models", 0);
        break;
    }
}

void ifCreatePause(s32 kind) {
    IfWork* w = ifGetWork();
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    DynamicModelDesc** arch;
    IfData* ud;

    if (DbIsExpoBuild != 0) {
        arch = w->pause.scene_models[0];
    } else if (gmGetPlyViewNum() == 1) {
        arch = w->pause.scene_models[0];
    } else if (gmGetPlyViewNum() == 2) {
        arch = w->pause.scene_models[1];
    } else {
        arch = w->pause.scene_models[2];
    }
    gobj = ifCreateGObjEx((*arch)->joint, 0x1B, 0x15, 1);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, ifPauseThink, 0x14);
    JObj_ReplaceMatAnimAll(jobj, *arch, 0.0f, 1.0f);
    ud = ifAddData(gobj, 0x2A, kind, 0);
    ud->u.pause.cursor = 0;
    ud->u.pause.kind_jobj = GObj_GetJObjAtIndex(gobj, 3);
    ud->u.pause.cursor_jobj = GObj_GetJObjAtIndex(gobj, 2);
    ifUpdateElement(ud->u.pause.kind_jobj, kind + 1);
    ifUpdateElement(ud->u.pause.cursor_jobj, ud->u.pause.cursor);
    w->pause.gobj = gobj;
}

void ifDestroyPause(void) {
    IfWork* w = ifGetWork();
    if (w->pause.gobj != NULL) {
        ifDestroyGObj(w->pause.gobj);
        w->pause.gobj = NULL;
    }
}
