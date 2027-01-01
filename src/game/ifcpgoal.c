#include "types.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/ifwork.h"
#include "game/lbairride.h"
#include "game/lbarchive.h"
#include "game/plclearchecker.h"
#include "game/gmglobal.h"

void ifShowCpGoal(void) {
    IfWork* w = ifGetWork();
    if (w->cpgoal.gobj != NULL) {
        ifSetVisible(w->cpgoal.gobj);
    }
}

void ifHideCpGoal(void) {
    IfWork* w = ifGetWork();
    if (w->cpgoal.gobj != NULL) {
        ifSetHidden(w->cpgoal.gobj);
    }
}

void ifCpGoalThink(HSD_GObj* gobj) {
    HSD_JObj* jobj;
    IfWork* w = ifGetWork();
    jobj = gobj->hsd_obj;
    HSD_JObjAnimAll(jobj);
    if (JObj_IsAnimPlaying(jobj) == 0) {
        ifDestroyGObj(gobj);
        if (w->cpgoal.gobj != NULL) {
            w->cpgoal.gobj = NULL;
        }
    }
}

void ifLoadCpGoalSceneModels(void) {
    IfSceneSet* a = &ifGetWork()->cpgoal;
    struct HSD_Archive** b = ifGetScreenArchive();
    switch (gmGetPlyViewNum()) {
    case 1:
        lbArchive_LoadSections(*b, a, "ScInfCPGoal_scene_models", 0);
        break;
    case 2:
        lbArchive_LoadSections(*b, a, "ScInfCPGoal2_scene_models", 0);
        break;
    default:
        lbArchive_LoadSections(*b, a, "ScInfCPGoal4_scene_models", 0);
        break;
    }
}

void ifCreateOpponentFinishElement(s32 idx) {
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    IfData* data;
    IfWork* w = ifGetWork();
    if (gmIsReplay() == 1) {
        return;
    }
    if (w->cpgoal.gobj != NULL) {
        ifDestroyGObj(w->cpgoal.gobj);
    }
    if (gmGetPlyViewNum() == 3) {
        data = w->gpos.gobj->user_data;
        gobj = ifCreateGObjEx((*w->cpgoal.scene_models)->joint, 0x1A, 0x15, 5);
        jobj = gobj->hsd_obj;
        HSD_JObjSetTranslate(jobj, &data->u.gpos.pos[idx]);
    } else {
        gobj = ifCreateGObjEx((*w->cpgoal.scene_models)->joint, 0x1A, 0x15, 5);
        jobj = gobj->hsd_obj;
    }
    HSD_GObj_SetupProc(gobj, ifCpGoalThink, 0x14);
    JObj_ReplaceMatAnimAll(jobj, *w->cpgoal.scene_models, 0.0f, 1.0f);
    ifAddData(gobj, 0x39, 0, 0);
    w->cpgoal.gobj = gobj;
}

void ifDestroyCpGoal(void) {
    IfWork* p = ifGetWork();
    if (p->cpgoal.gobj != NULL) {
        ifDestroyGObj(p->cpgoal.gobj);
        p->cpgoal.gobj = NULL;
    }
}
