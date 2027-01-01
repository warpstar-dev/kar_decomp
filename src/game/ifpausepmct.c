#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/greventlighthouse.h"
#include "game/iflib.h"
#include "game/ifwork.h"
#include "game/gmglobal.h"
#include "game/lbarchive.h"
#include "game/plclearchecker.h"
#include "game/lbairride.h"
#include "game/gmmain.h"

void ifPausePmCtThink(HSD_GObj* gobj) {
    s32 idx;
    ifGetWork();
    idx = ((IfData*) gobj->user_data)->view_player;
    if (gmGetPauseCursor() == -1) {
        ifDestroyPausePmCt(idx);
    }
}

void ifLoadPausePmCtSceneModels(void) {
    IfPlySceneSet3* out = &ifGetWork()->pausepmct;
    struct HSD_Archive** arch = ifGetScreenArchive();
    switch (gmGetPlyViewNum()) {
    case 1:
        lbArchive_LoadSections(*arch, &out->scene_models[0], "ScInfPausepmct_scene_models", 0);
        break;
    case 2:
        lbArchive_LoadSections(*arch, &out->scene_models[1], "ScInfPausepmct2_scene_models", 0);
        break;
    default:
        lbArchive_LoadSections(*arch, &out->scene_models[2], "ScInfPausepmct4_scene_models", 0);
        break;
    }
}

void ifCreateStatChart(s32 a, s32 b) {
    IfPlySceneSet3* s;
    HSD_GObj* gobj;
    DynamicModelDesc** desc;
    IfData* ud;
    s32 i;
    IfData* data;
    HSD_JObj* jobj;
    IfWork* w;
    w = ifGetWork();
    s = &w->pausepmct;
    if (DbIsExpoBuild != 0) {
        return;
    }
    if (gmGetPlyViewNum() == 1) {
        desc = s->scene_models[0];
    } else if (gmGetPlyViewNum() == 2) {
        desc = s->scene_models[1];
    } else {
        desc = s->scene_models[2];
    }
    gobj = ifCreateGObjEx((*desc)->joint, 0x1B, 0x15, 1);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, ifPausePmCtThink, 0x14);
    JObj_ReplaceMatAnimAll(jobj, *desc, 0.0f, 1.0f);
    ud = ifAddData(gobj, 0x42, a, b);
    if (gmGetPlyViewNum() >= 2) {
        data = w->pausect.gobj->user_data;
        i = plGetViewIndex(b);
        HSD_JObjSetTranslate(jobj, &data->u.pausect.pos[i]);
    }
    if (gmGetPlyViewNum() == 1) {
        ud->u.pausepmct.jobj[0] = GObj_GetJObjAtIndex(gobj, 1);
        ud->u.pausepmct.jobj[1] = GObj_GetJObjAtIndex(gobj, 2);
        ud->u.pausepmct.jobj[2] = GObj_GetJObjAtIndex(gobj, 3);
        ud->u.pausepmct.jobj[3] = GObj_GetJObjAtIndex(gobj, 4);
        ud->u.pausepmct.jobj[4] = GObj_GetJObjAtIndex(gobj, 5);
        ud->u.pausepmct.jobj[5] = GObj_GetJObjAtIndex(gobj, 6);
        ud->u.pausepmct.jobj[6] = GObj_GetJObjAtIndex(gobj, 7);
        ud->u.pausepmct.jobj[7] = GObj_GetJObjAtIndex(gobj, 8);
        ud->u.pausepmct.jobj[8] = GObj_GetJObjAtIndex(gobj, 9);
    } else if (gmGetPlyViewNum() == 2) {
        ud->u.pausepmct.jobj[0] = GObj_GetJObjAtIndex(gobj, 1);
        ud->u.pausepmct.jobj[1] = GObj_GetJObjAtIndex(gobj, 2);
        ud->u.pausepmct.jobj[2] = GObj_GetJObjAtIndex(gobj, 3);
        ud->u.pausepmct.jobj[3] = GObj_GetJObjAtIndex(gobj, 4);
        ud->u.pausepmct.jobj[4] = GObj_GetJObjAtIndex(gobj, 5);
        ud->u.pausepmct.jobj[5] = GObj_GetJObjAtIndex(gobj, 6);
        ud->u.pausepmct.jobj[6] = GObj_GetJObjAtIndex(gobj, 7);
        ud->u.pausepmct.jobj[7] = GObj_GetJObjAtIndex(gobj, 8);
        ud->u.pausepmct.jobj[8] = GObj_GetJObjAtIndex(gobj, 9);
    } else if (gmGetPlyViewNum() >= 3) {
        ud->u.pausepmct.jobj[0] = GObj_GetJObjAtIndex(gobj, 1);
        ud->u.pausepmct.jobj[1] = GObj_GetJObjAtIndex(gobj, 2);
        ud->u.pausepmct.jobj[2] = GObj_GetJObjAtIndex(gobj, 3);
        ud->u.pausepmct.jobj[3] = GObj_GetJObjAtIndex(gobj, 4);
        ud->u.pausepmct.jobj[4] = GObj_GetJObjAtIndex(gobj, 5);
        ud->u.pausepmct.jobj[5] = GObj_GetJObjAtIndex(gobj, 6);
        ud->u.pausepmct.jobj[6] = GObj_GetJObjAtIndex(gobj, 7);
        ud->u.pausepmct.jobj[7] = GObj_GetJObjAtIndex(gobj, 8);
        ud->u.pausepmct.jobj[8] = GObj_GetJObjAtIndex(gobj, 9);
    }
    JObj_GetWorldPosition(ud->u.pausepmct.jobj[0], NULL, &ud->u.pausepmct.pos[0]);
    JObj_GetWorldPosition(ud->u.pausepmct.jobj[1], NULL, &ud->u.pausepmct.pos[1]);
    JObj_GetWorldPosition(ud->u.pausepmct.jobj[2], NULL, &ud->u.pausepmct.pos[2]);
    JObj_GetWorldPosition(ud->u.pausepmct.jobj[3], NULL, &ud->u.pausepmct.pos[3]);
    JObj_GetWorldPosition(ud->u.pausepmct.jobj[4], NULL, &ud->u.pausepmct.pos[4]);
    JObj_GetWorldPosition(ud->u.pausepmct.jobj[5], NULL, &ud->u.pausepmct.pos[5]);
    JObj_GetWorldPosition(ud->u.pausepmct.jobj[6], NULL, &ud->u.pausepmct.pos[6]);
    JObj_GetWorldPosition(ud->u.pausepmct.jobj[7], NULL, &ud->u.pausepmct.pos[7]);
    JObj_GetWorldPosition(ud->u.pausepmct.jobj[8], NULL, &ud->u.pausepmct.pos[8]);
    s->gobj[b] = gobj;
}

void ifDestroyPausePmCt(s32 idx) {
    IfWork* w = (IfWork*)((u8*)ifGetWork() + idx * 4);
    if (w->pausepmct.gobj[0] != NULL) {
        ifDestroyGObj(w->pausepmct.gobj[0]);
        w->pausepmct.gobj[0] = NULL;
    }
}

void ifRemovePauseHUD(void) {
    s32 i;
    (u8*)ifGetWork();
    for (i = 0; i < 4; i++) {
        ifDestroyPausePmCt(i);
    }
}
