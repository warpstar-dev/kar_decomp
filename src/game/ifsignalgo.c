#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/ifwork.h"
#include "game/lbairride.h"
#include "game/lbarchive.h"
#include "game/plclearchecker.h"

void ifShowSignalGo(s32 i) {
    IfWork* w = ifGetWork();
    if (w->signalgo.gobj[i] != NULL) {
        ifSetVisible(w->signalgo.gobj[i]);
    }
}

void ifHideSignalGo(s32 i) {
    IfWork* w = ifGetWork();
    if (w->signalgo.gobj[i] != NULL) {
        ifSetHidden(w->signalgo.gobj[i]);
    }
}

void ifSignalGoThink(HSD_GObj* gobj) {
    IfPlySceneSet* s;
    HSD_JObj* jobj;
    IfData* data;
    s32 i;
    IfWork* w = ifGetWork();
    jobj = gobj->hsd_obj;
    s = &w->signalgo;
    data = gobj->user_data;

    HSD_JObjAnimAll(jobj);
    i = data->player;
    if (JObj_IsAnimPlaying(jobj) == 0) {
        ifDestroyGObj(gobj);
        if (s->gobj[i] != NULL) {
            s->gobj[i] = NULL;
        }
    }
}

void ifLoadSignalGoSceneModels(void) {
    IfPlySceneSet* p = &ifGetWork()->signalgo;
    struct HSD_Archive** arch = ifGetStadiumScreenArchive();
    switch (gmGetPlyViewNum()) {
    case 1:
        lbArchive_LoadSections(*arch, p, "ScInfSignalGo1_scene_models", 0);
        break;
    case 2:
        lbArchive_LoadSections(*arch, p, "ScInfSignalGo2_scene_models", 0);
        break;
    default:
        lbArchive_LoadSections(*arch, p, "ScInfSignalGo4_scene_models", 0);
        break;
    }
}

void ifCreateSignalGoElement(s32 idx, s32 sub) {
    IfPlySceneSet* s;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    IfWork* w = ifGetWork();
    s = &w->signalgo;

    if (idx >= 4 || sub >= 4) {
        return;
    }
    gobj = ifCreatePlayerElement(sub, (*s->scene_models)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, ifSignalGoThink, 0x14);
    JObj_ReplaceMatAnimAll(jobj, *s->scene_models, 0.0f, 0.75f);
    ifAddData(gobj, 0x2E, idx, sub);
    s->gobj[sub] = gobj;

}

void ifDestroyAllSignalGo(void) {
    s32 i;
    IfWork* w = ifGetWork();
    IfPlySceneSet* s = &w->signalgo;
    for (i = 0; i < 4; i++) {
        if (s->gobj[i] != NULL) {
            ifDestroyGObj(s->gobj[i]);
            s->gobj[i] = NULL;
        }
    }
}
