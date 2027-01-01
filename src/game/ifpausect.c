#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/gmglobal.h"
#include "game/greventlighthouse.h"
#include "game/iflib.h"
#include "game/ifwork.h"
#include "game/lbarchive.h"
#include "game/plclearchecker.h"
#include "game/lbairride.h"
#include "game/mnmenu.h"
#include "game/gmmain.h"

void ifPauseCtThink(HSD_GObj* gobj) {
    IfData* d;
    s8 v;
    ifGetWork();
    d = gobj->user_data;
    v = gmGetPauseCursor();
    if (v == -1) {
        ifDestroyPauseCt();
    } else if (d->u.pausect.cursor != v) {
        d->u.pausect.cursor = v;
        if (d->u.pausect.cursor_jobj != NULL) {
            ifUpdateElement(d->u.pausect.cursor_jobj, d->u.pausect.cursor);
        }
    }
}

void ifLoadPauseCtSceneModels(void) {
    IfSceneSet3* out = &ifGetWork()->pausect;
    struct HSD_Archive** arch = ifGetScreenArchive();
    if (DbIsExpoBuild != 0) {
        lbArchive_LoadSections(*arch, &out->scene_models[0], "ScInfPausect_scene_models", 0);
        return;
    }
    switch (gmGetPlyViewNum()) {
    case 1:
        lbArchive_LoadSections(*arch, &out->scene_models[0], "ScInfPausect_scene_models", 0);
        break;
    case 2:
        lbArchive_LoadSections(*arch, &out->scene_models[1], "ScInfPausect2_scene_models", 0);
        break;
    default:
        lbArchive_LoadSections(*arch, &out->scene_models[2], "ScInfPausect4_scene_models", 0);
        break;
    }
}

/* jobj.h's HSD_JObjGetTranslation, kept as a copy */

void ifCreatePauseCt(s32 kind) {
    IfWork* w = ifGetWork();
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    DynamicModelDesc** arch;
    IfData* ud;

    if (DbIsExpoBuild != 0) {
        arch = w->pausect.scene_models[0];
    } else if (gmGetPlyViewNum() == 1) {
        arch = w->pausect.scene_models[0];
    } else if (gmGetPlyViewNum() == 2) {
        arch = w->pausect.scene_models[1];
    } else {
        arch = w->pausect.scene_models[2];
    }
    gobj = ifCreateGObjEx((*arch)->joint, 0x1B, 0x15, 1);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, ifPauseCtThink, 0x14);
    JObj_ReplaceMatAnimAll(jobj, *arch, 0.0f, 1.0f);
    ud = ifAddData(gobj, 0x41, kind, 0);
    ud->u.pausect.cursor = 0;
    ud->u.pausect.kind_jobj = GObj_GetJObjAtIndex(gobj, 6);
    ud->u.pausect.cursor_jobj = GObj_GetJObjAtIndex(gobj, 2);
    ud->u.pausect.var_middle_choice_jobj = GObj_GetJObjAtIndex(gobj, 5);
    ifUpdateElement(ud->u.pausect.kind_jobj, kind + 1);
    ifUpdateElement(ud->u.pausect.cursor_jobj, ud->u.pausect.cursor);
    if (gmGetPlyViewNum() == 2) {
        ud->u.pausect.jobjs[0] = GObj_GetJObjAtIndex(gobj, 7);
        ud->u.pausect.jobjs[1] = GObj_GetJObjAtIndex(gobj, 8);
        ud->u.pausect.jobjs[2] = GObj_GetJObjAtIndex(gobj, 8);
        ud->u.pausect.jobjs[3] = GObj_GetJObjAtIndex(gobj, 8);
        HSD_JObjGetTranslation(ud->u.pausect.jobjs[0], &ud->u.pausect.pos[0]);
        HSD_JObjGetTranslation(ud->u.pausect.jobjs[1], &ud->u.pausect.pos[1]);
        HSD_JObjGetTranslation(ud->u.pausect.jobjs[2], &ud->u.pausect.pos[2]);
        HSD_JObjGetTranslation(ud->u.pausect.jobjs[3], &ud->u.pausect.pos[3]);
    } else if (gmGetPlyViewNum() >= 3) {
        ud->u.pausect.jobjs[0] = GObj_GetJObjAtIndex(gobj, 7);
        ud->u.pausect.jobjs[1] = GObj_GetJObjAtIndex(gobj, 8);
        ud->u.pausect.jobjs[2] = GObj_GetJObjAtIndex(gobj, 9);
        ud->u.pausect.jobjs[3] = GObj_GetJObjAtIndex(gobj, 10);
        HSD_JObjGetTranslation(ud->u.pausect.jobjs[0], &ud->u.pausect.pos[0]);
        HSD_JObjGetTranslation(ud->u.pausect.jobjs[1], &ud->u.pausect.pos[1]);
        HSD_JObjGetTranslation(ud->u.pausect.jobjs[2], &ud->u.pausect.pos[2]);
        HSD_JObjGetTranslation(ud->u.pausect.jobjs[3], &ud->u.pausect.pos[3]);
    }
    if (gmGetCurrentMajor() == 6 &&
        (gmGetCityMode() == 0 || gmGetCityMode() == 2))
    {
        HSD_JObjSetFlagsAll(ud->u.pausect.var_middle_choice_jobj, 0x10);
    }
    w->pausect.gobj = gobj;
}

void ifDestroyPauseCt(void) {
    IfWork* w = ifGetWork();
    if (w->pausect.gobj != NULL) {
        ifDestroyGObj(w->pausect.gobj);
        w->pausect.gobj = NULL;
    }
}
