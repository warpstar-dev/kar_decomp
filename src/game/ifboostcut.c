#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/ifwork.h"
#include "game/lbarchive.h"
#include "game/lbairride.h"
#include "game/plclearchecker.h"
#include "game/plwork.h"

void ifShowBoostCut(s32 idx) {
    IfWork* w = ifGetWork();
    if (w->boostcut.gobj[idx] != NULL) {
        ifSetVisible(w->boostcut.gobj[idx]);
    }
}

void ifHideBoostCut(s32 idx) {
    IfWork* w = ifGetWork();
    if (w->boostcut.gobj[idx] != NULL) {
        ifSetHidden(w->boostcut.gobj[idx]);
    }
}

void ifBoostCutThink(HSD_GObj* gobj) {
    HSD_JObj* jobj;
    IfData* ud;
    IfWork* w;
    s32 a;
    s32 b;
    DynamicModelDesc** d;

    w = ifGetWork();
    ud = gobj->user_data;
    jobj = gobj->hsd_obj;
    a = ud->player;
    b = ud->view_player;

    if (plIsChargeNone(a) == 0) {
        ifDestroyBoostCut(b);
        return;
    }
    HSD_JObjAnimAll(jobj);
    if (JObj_IsAnimPlaying(jobj) == 0) {
        if (gmGetPlyViewNum() == 1) {
            d = w->boostcut.scene_models[0];
        } else if (gmGetPlyViewNum() == 2) {
            d = w->boostcut.scene_models[1];
        } else {
            d = w->boostcut.scene_models[2];
        }
        JObj_ReplaceAnimAll(jobj, 1, *d, 0.0f, 1.0f);
    }
}

void ifLoadBoostCutSceneModels(void) {
    DynamicModelDesc*** p;
    struct HSD_Archive** arc;

    ifGetWork();
    p = ifGetWork()->boostcut.scene_models;
    arc = ifGetScreenArchive();
    switch (gmGetPlyViewNum()) {
    case 1:
        lbArchive_LoadSections(*arc, p, "ScInfBoostcut_scene_models", 0);
        break;
    case 2:
        lbArchive_LoadSections(*arc, p + 1, "ScInfBoostcut2_scene_models", 0);
        break;
    default:
        lbArchive_LoadSections(*arc, p + 2, "ScInfBoostcut4_scene_models", 0);
        break;
    }
}

void ifCreateBoostCut(s32 player, s32 idx) {
    IfWork* w;
    HSD_GObj** slot;
    IfPlySceneSet3* s;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    DynamicModelDesc** d;

    w = ifGetWork();
    s = &w->boostcut;
    slot = (HSD_GObj**)s + idx;

    if (slot[3] == NULL) {
        if (gmGetPlyViewNum() == 1) {
            d = s->scene_models[0];
        } else if (gmGetPlyViewNum() == 2) {
            d = s->scene_models[1];
        } else {
            d = s->scene_models[2];
        }
        gobj = ifCreatePlayerElementAtPos(idx, (*d)->joint, ifRender, 2);
        jobj = gobj->hsd_obj;
        HSD_GObj_SetupProc((HSD_GObj*)gobj, ifBoostCutThink, 0x14);
        JObj_ReplaceMatAnimAll(jobj, *d, 0.0f, 1.0f);
        ifAddData(gobj, 0x3E, player, idx);
        slot[3] = gobj;
    }
}

void ifDestroyBoostCut(s32 idx) {
    IfWork* w = (IfWork*)((u8*)ifGetWork() + idx * 4);
    if (w->boostcut.gobj[0] != NULL) {
        ifDestroyGObj(w->boostcut.gobj[0]);
        w->boostcut.gobj[0] = NULL;
    }
}

void ifDestroyAllBoostCut(void) {
    s32 i;
    ifGetWork();
    for (i = 0; i < 4; i++) {
        ifDestroyBoostCut(i);
    }
}
