#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/ifwork.h"
#include "game/gmglobal.h"
#include "game/lbarchive.h"
#include "game/plclearchecker.h"
#include "game/lbairride.h"

void ifShowRanking(s32 i) {
    IfWork* w = ifGetWork();
    if (w->ranking.gobj[i] != NULL) {
        ifSetVisible(w->ranking.gobj[i]);
    }
}

void ifHideRanking(s32 i) {
    IfWork* w = ifGetWork();
    if (w->ranking.gobj[i] != NULL) {
        ifSetHidden(w->ranking.gobj[i]);
    }
}

static inline void setDigit(HSD_GObj* gobj, s32 idx, s32 v) {
    IfData* ud = gobj->user_data;
    s32 val = v;
    if (ud->u.ranking.digits[idx] != val) {
        ud->u.ranking.digits[idx] = val;
        if (ud->u.ranking.jobjs[idx] != NULL) {
            ifUpdateElement(ud->u.ranking.jobjs[idx], val);
        }
    }
}

static inline void setNumber(HSD_GObj* gobj, s32 idx, s32 v, s8 max)
{
    if (max >= 10) {
        setDigit(gobj, idx + 1, (v / 10) % 10);
    }
    setDigit(gobj, idx, v % 10);
}

void ifRankingThink(HSD_GObj* gobj) {
    IfData* ud = gobj->user_data;
    s8 max = gmGetPlayerNum();
    s32 cur = gmGetRaceRank(ud->player) + 1;
    if (cur >= max) {
        cur = max;
    }
    setNumber(gobj, 2, cur, max);
    setNumber(gobj, 0, max, max);
}

void ifLoadRankingSceneModels(void) {
    IfPlySceneSet3* p;
    struct HSD_Archive** arch;
    ifGetWork();
    p = &ifGetWork()->ranking;
    arch = ifGetScreenArchive();
    switch (gmGetPlyViewNum()) {
    case 1:
        lbArchive_LoadSections(*arch, &p->scene_models[0], "ScInfRanking_scene_models", 0);
        break;
    case 2:
        lbArchive_LoadSections(*arch, &p->scene_models[1], "ScInfRanking2_scene_models", 0);
        break;
    default:
        lbArchive_LoadSections(*arch, &p->scene_models[2], "ScInfRanking4_scene_models", 0);
        break;
    }
}

void ifCreatePlacementNumberElement(s32 player, s32 view_player) {
    IfWork* w = ifGetWork();
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    DynamicModelDesc** desc;
    s8 max;
    IfData* ud;
    IfPlySceneSet3* s = &w->ranking;

    if (gmGetPlyViewNum() == 1) {
        desc = s->scene_models[0];
    } else if (gmGetPlyViewNum() == 2) {
        desc = s->scene_models[1];
    } else {
        desc = s->scene_models[2];
    }
    gobj = ifCreatePlayerElement(view_player, (*desc)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, ifRankingThink, 0x14);
    JObj_ReplaceMatAnimAll(jobj, *desc, 0.0f, 0.0f);
    ud = ifAddData(gobj, 8, player, view_player);
    max = gmGetPlayerNum();
    ud->u.ranking.digits[0] = 0;
    ud->u.ranking.digits[1] = 0;
    ud->u.ranking.digits[2] = 0;
    ud->u.ranking.digits[3] = 0;
    if (max >= 10) {
        ud->u.ranking.jobjs[3] = GObj_GetJObjAtIndex(gobj, 6);
        ud->u.ranking.jobjs[2] = GObj_GetJObjAtIndex(gobj, 5);
        ud->u.ranking.jobjs[1] = GObj_GetJObjAtIndex(gobj, 4);
        ud->u.ranking.jobjs[0] = GObj_GetJObjAtIndex(gobj, 3);
    } else if (gmGetPlyViewNum() == 1) {
        ud->u.ranking.jobjs[3] = NULL;
        ud->u.ranking.jobjs[2] = GObj_GetJObjAtIndex(gobj, 5);
        ud->u.ranking.jobjs[1] = NULL;
        ud->u.ranking.jobjs[0] = GObj_GetJObjAtIndex(gobj, 4);
    } else if (gmGetPlyViewNum() == 2) {
        ud->u.ranking.jobjs[3] = NULL;
        ud->u.ranking.jobjs[2] = GObj_GetJObjAtIndex(gobj, 2);
        ud->u.ranking.jobjs[1] = NULL;
        ud->u.ranking.jobjs[0] = NULL;
    } else {
        ud->u.ranking.jobjs[3] = NULL;
        ud->u.ranking.jobjs[2] = GObj_GetJObjAtIndex(gobj, 1);
        ud->u.ranking.jobjs[1] = NULL;
        ud->u.ranking.jobjs[0] = NULL;
    }
    s->gobj[view_player] = gobj;
}

void ifDestroyAllRanking(void) {
    IfWork* w = ifGetWork();
    IfPlySceneSet3* s = &w->ranking;
    s32 i;
    for (i = 0; i < 4; i++) {
        if (s->gobj[i] != NULL) {
            ifDestroyGObj(s->gobj[i]);
            s->gobj[i] = NULL;
        }
    }
}
