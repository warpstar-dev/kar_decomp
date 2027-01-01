#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/ifwork.h"
#include "game/lbarchive.h"
#include "game/plclearchecker.h"
#include "game/lbairride.h"
#include "game/gmglobal.h"

void ifShowLapTen(s32 i) {
    IfWork* w = ifGetWork();
    if (w->lapten.gobj[i] != NULL) {
        ifSetVisible(w->lapten.gobj[i]);
    }
}

void ifHideLapTen(s32 i) {
    IfWork* w = ifGetWork();
    if (w->lapten.gobj[i] != NULL) {
        ifSetHidden(w->lapten.gobj[i]);
    }
}

void ifLoadLapTenSceneModels(void) {
    void* s;
    struct HSD_Archive** arch;
    IfWork* w;
    w = ifGetWork();
    s = &w->lapten;
    arch = ifGetStadiumScreenArchive();

    switch (gmGetPlyViewNum()) {
    case 1:
        lbArchive_LoadSections(*arch, s, "ScInfLapTen1_scene_models", 0);
        break;
    case 2:
        lbArchive_LoadSections(*arch, s, "ScInfLapTen2_scene_models", 0);
        break;
    default:
        lbArchive_LoadSections(*arch, s, "ScInfLapTen4_scene_models", 0);
        break;
    }
}

void ifCreateTargetFlightPointsTotalElement(s32 player, s32 idx) {
    s32 n;
    HSD_GObj* gobj;
    IfWork* w;
    GmStadiumState* g;
    IfPlySceneSet* s;
    g = &gmGetGlobalP()->stadium;
    w = ifGetWork();
    s = &w->lapten;

    if (player >= 4 || idx >= 4) {
        return;
    }
    if (g->round == 0) {
        return;
    }
    gobj = ifCreatePlayerElement(idx, (*s->scene_models)->joint);
    JObj_ReplaceMatAnimAll(gobj->hsd_obj, *s->scene_models, 0.0f, 0.0f);
    ifAddData(gobj, 0x38, player, idx);
    s->gobj[idx] = gobj;
    JObj_PauseTOBJAnimOnFrame(GObj_GetJObjAtIndex(gobj, 3), ((n = g->score[player][0]) / 100) % 10);
    JObj_PauseTOBJAnimOnFrame(GObj_GetJObjAtIndex(gobj, 2), (n / 10) % 10);
    JObj_PauseTOBJAnimOnFrame(GObj_GetJObjAtIndex(gobj, 1), n % 10);
}

void ifDestroyAllLapTen(void) {
    s32 i;
    IfPlySceneSet* s;
    IfWork* w = ifGetWork();
    s = &w->lapten;
    for (i = 0; i < 4; i++) {
        if (s->gobj[i] != NULL) {
            ifDestroyGObj(s->gobj[i]);
            s->gobj[i] = NULL;
        }
    }
}
