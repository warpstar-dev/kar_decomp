#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/ifwork.h"
#include "game/lbarchive.h"
#include "game/lbairride.h"
#include "game/plclearchecker.h"
#include "game/plwork.h"
#include "game/gmglobal.h"
#include "game/mnmenu.h"
#include "game/iflib.h"

void ifShowBoostBreak(s32 idx) {
    IfWork* w = (IfWork*)((u8*)ifGetWork() + idx * 4);
    if (w->boostbreak.gobj[0] != NULL) {
        ifSetVisible(w->boostbreak.gobj[0]);
    }
}

void ifHideBoostBreak(s32 idx) {
    IfWork* w = (IfWork*)((u8*)ifGetWork() + idx * 4);
    if (w->boostbreak.gobj[0] != NULL) {
        ifSetHidden(w->boostbreak.gobj[0]);
    }
}

void ifBoostBreakThink(HSD_GObj* gobj) {
    IfData* ud = gobj->user_data;
    HSD_JObj* jobj = gobj->hsd_obj;
    s32 a = ud->player;
    s32 b = ud->view_player;
    if (plIsKO(a) == 0) {
        ifDestroyBoostBreak(b);
        return;
    }
    HSD_JObjAnimAll(jobj);
}

void ifLoadBoostBreakSceneModels(void) {
    IfPlyCharSceneSet* p;
    struct HSD_Archive** arc;

    ifGetWork();
    p = &ifGetWork()->boostbreak;
    arc = ifGetScreenArchive();
    switch (gmGetPlyViewNum()) {
    case 1:
        lbArchive_LoadSections(*arc, &p->scene_models[0][0], "ScInfBoostbreak_scene_models", 0);
        break;
    case 2:
        lbArchive_LoadSections(*arc, &p->scene_models[0][1], "ScInfBoostbreak2_scene_models", 0);
        break;
    default:
        lbArchive_LoadSections(*arc, &p->scene_models[0][2], "ScInfBoostbreak4_scene_models", 0);
        break;
    }
    if (gmGetCurrentMajor() != 6 || CityTrial_GetCityMode() != 0 || gmIsInCity() != 1) {
        switch (gmGetPlyViewNum()) {
        case 1:
            lbArchive_LoadSections(*arc, &p->scene_models[1][0], "ScInfBoostbreakd_scene_models", 0);
            lbArchive_LoadSections(*arc, &p->scene_models[2][0], "ScInfBoostbreakm_scene_models", 0);
            break;
        case 2:
            lbArchive_LoadSections(*arc, &p->scene_models[1][1], "ScInfBoostbreakd2_scene_models", 0);
            lbArchive_LoadSections(*arc, &p->scene_models[2][1], "ScInfBoostbreakm2_scene_models", 0);
            break;
        default:
            lbArchive_LoadSections(*arc, &p->scene_models[1][2], "ScInfBoostbreakd4_scene_models", 0);
            lbArchive_LoadSections(*arc, &p->scene_models[2][2], "ScInfBoostbreakm4_scene_models", 0);
            break;
        }
    }
}

void ifCreateBoostBreak(s32 player, s32 idx) {
    IfWork* w;
    IfPlyCharSceneSet* s;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    DynamicModelDesc** d;

    w = ifGetWork();
    s = &w->boostbreak;
    if (s->gobj[idx] == NULL) {
        if (gmGetPlyRiderKind(player) == 1) {
            if (gmGetPlyViewNum() == 1) {
                d = s->scene_models[1][0];
            } else if (gmGetPlyViewNum() == 2) {
                d = s->scene_models[1][1];
            } else {
                d = s->scene_models[1][2];
            }
        } else if (gmGetPlyRiderKind(player) == 2) {
            if (gmGetPlyViewNum() == 1) {
                d = s->scene_models[2][0];
            } else if (gmGetPlyViewNum() == 2) {
                d = s->scene_models[2][1];
            } else {
                d = s->scene_models[2][2];
            }
        } else if (gmGetPlyViewNum() == 1) {
            d = s->scene_models[0][0];
        } else if (gmGetPlyViewNum() == 2) {
            d = s->scene_models[0][1];
        } else {
            d = s->scene_models[0][2];
        }
        gobj = ifCreatePlayerElementAtPos(idx, (*d)->joint, ifRender, 2);
        jobj = gobj->hsd_obj;
        HSD_GObj_SetupProc(gobj, ifBoostBreakThink, 0x14);
        JObj_ReplaceMatAnimAll(jobj, *d, 0.0f, 1.0f);
        ifAddData(gobj, 0x3F, player, idx);
        s->gobj[idx] = gobj;
    }
}

void ifDestroyBoostBreak(s32 idx) {
    IfWork* w = ifGetWork();
    if (w->boostbreak.gobj[idx] != NULL) {
        ifDestroyGObj(w->boostbreak.gobj[idx]);
        w->boostbreak.gobj[idx] = NULL;
    }
}

static inline void inl(s32 idx) {
    IfWork* w = (IfWork*)((u8*)ifGetWork() + idx * 4);
    if (w->boostbreak.gobj[0] != NULL) {
        ifDestroyGObj(w->boostbreak.gobj[0]);
        w->boostbreak.gobj[0] = NULL;
    }
}

void ifDestroyAllBoostBreak(void) {
    s32 i;
    ifGetWork();
    for (i = 0; i < 4; i++) {
        inl(i);
    }
}
