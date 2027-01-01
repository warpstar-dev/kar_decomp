#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/ifwork.h"
#include "game/lbarchive.h"
#include "game/plclearchecker.h"
#include "game/lbairride.h"
#include "game/gmglobal.h"

void ifShowLapPt(s32 i) {
    IfWork* w = ifGetWork();
    if (w->lappt.gobj[i] != NULL) {
        ifSetVisible(w->lappt.gobj[i]);
    }
}

void ifHideLapPt(s32 i) {
    IfWork* w = ifGetWork();
    if (w->lappt.gobj[i] != NULL) {
        ifSetHidden(w->lappt.gobj[i]);
    }
}

void ifLoadLapPtSceneModels(void) {
    void* s;
    struct HSD_Archive** arch;
    IfWork* w;
    w = ifGetWork();
    s = &w->lappt;
    arch = ifGetStadiumScreenArchive();

    switch (gmGetPlyViewNum()) {
    case 1:
        lbArchive_LoadSections(*arch, s, "ScInfLapPt1_scene_models", 0);
        break;
    case 2:
        lbArchive_LoadSections(*arch, s, "ScInfLapPt2_scene_models", 0);
        break;
    default:
        lbArchive_LoadSections(*arch, s, "ScInfLapPt4_scene_models", 0);
        break;
    }
}

void ifCreateLapPt(s32 player, s32 idx) {
    s32 n;
    IfWork* w;
    GmStadiumState* g;
    HSD_GObj* gobj;
    IfPlySceneSet* s;
    g = &gmGetGlobalP()->stadium;
    w = ifGetWork();
    s = &w->lappt;

    if (player >= 4 || idx >= 4) {
        return;
    }
    gobj = ifCreatePlayerElement(idx, (*s->scene_models)->joint);
    JObj_ReplaceMatAnimAll(gobj->hsd_obj, *s->scene_models, 0.0f, 0.0f);
    ifAddData(gobj, 0x37, player, idx);
    s->gobj[idx] = gobj;
    HSD_JObjSetFlagsAll(GObj_GetJObjAtIndex(gobj, 1), 0x10);
    HSD_JObjSetFlagsAll(GObj_GetJObjAtIndex(gobj, 6), 0x10);
    if (g->round >= 2) {
        JObj_PauseTOBJAnimOnFrame(GObj_GetJObjAtIndex(gobj, 10), ((n = g->dist[player][1] / 0.304788f) / 1000) % 10);
        JObj_PauseTOBJAnimOnFrame(GObj_GetJObjAtIndex(gobj, 9), (n / 100) % 10);
        JObj_PauseTOBJAnimOnFrame(GObj_GetJObjAtIndex(gobj, 8), (n / 10) % 10);
        JObj_PauseTOBJAnimOnFrame(GObj_GetJObjAtIndex(gobj, 7), n % 10);
        HSD_JObjClearFlagsAll(GObj_GetJObjAtIndex(gobj, 6), 0x10);
    }
    if (g->round >= 1) {
        JObj_PauseTOBJAnimOnFrame(GObj_GetJObjAtIndex(gobj, 5), ((n = g->dist[player][0] / 0.304788f) / 1000) % 10);
        JObj_PauseTOBJAnimOnFrame(GObj_GetJObjAtIndex(gobj, 4), (n / 100) % 10);
        JObj_PauseTOBJAnimOnFrame(GObj_GetJObjAtIndex(gobj, 3), (n / 10) % 10);
        JObj_PauseTOBJAnimOnFrame(GObj_GetJObjAtIndex(gobj, 2), n % 10);
        HSD_JObjClearFlagsAll(GObj_GetJObjAtIndex(gobj, 1), 0x10);
    }
}

void ifDestroyAllLapPt(void) {
    s32 i;
    IfPlySceneSet* s;
    IfWork* w = ifGetWork();
    s = &w->lappt;
    for (i = 0; i < 4; i++) {
        if (s->gobj[i] != NULL) {
            ifDestroyGObj(s->gobj[i]);
            s->gobj[i] = NULL;
        }
    }
}
