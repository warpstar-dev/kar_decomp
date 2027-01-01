#include "types.h"
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/ifwork.h"
#include "game/lbairride.h"
#include "game/lbarchive.h"

void ifShowRound(void) {
    IfWork* w = ifGetWork();
    if (w->round.gobj != NULL) {
        ifSetVisible(w->round.gobj);
    }
}

void ifHideRound(void) {
    IfWork* w = ifGetWork();
    if (w->round.gobj != NULL) {
        ifSetHidden(w->round.gobj);
    }
}

void ifRoundThink(HSD_GObj* gobj) {
    HSD_JObj* jobj;
    ifGetWork();
    jobj = gobj->hsd_obj;
    HSD_JObjAnimAll(jobj);
    if (JObj_IsAnimPlaying(jobj) == 0) {
        ifDestroyRound();
    }
}

void ifLoadRoundSceneModels(void) {
    IfSceneSet3* s = &ifGetWork()->round;
    lbArchive_LoadSections(*ifGetStadiumCommonArchive(), &s->scene_models[0], "ScInfRound1_scene_models", &s->scene_models[1], "ScInfRound2_scene_models", &s->scene_models[2], "ScInfRound3_scene_models", 0);
}

void ifCreateRound(s8 round) {
    IfSceneSet3* s;
    DynamicModelDesc** desc;
    HSD_GObj* gobj;
    HSD_JObj* jobj;

    s = &ifGetWork()->round;
    if (round > 2) {
        OSReport("Info Round number error! (%d)\n", round);
        __assert("ifround.c", 0x75, "round <= 2");
    }
    desc = s->scene_models[round];
    gobj = ifCreateGObjEx((*desc)->joint, 0x1A, 0x15, 2);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, ifRoundThink, 0x14);
    JObj_ReplaceMatAnimAll(jobj, *desc, 0.0f, 1.0f);
    ifAddData(gobj, 0x12, 0, 0);
    s->gobj = gobj;
}

void ifDestroyRound(void) {
    IfWork* w = ifGetWork();
    if (w->round.gobj != NULL) {
        ifDestroyGObj(w->round.gobj);
        w->round.gobj = NULL;
    }
}
