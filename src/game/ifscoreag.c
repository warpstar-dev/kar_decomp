#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/ifwork.h"
#include "game/gmglobal.h"
#include "game/lbarchive.h"
#include "game/plclearchecker.h"
#include "game/lbairride.h"
#include "game/lbaudio.h"

void ifShowScoreAg(s32 i) {
    IfWork* w = ifGetWork();
    if (w->scoreag.gobj[i] != NULL) {
        ifSetVisible(w->scoreag.gobj[i]);
    }
}

void ifHideScoreAg(s32 i) {
    IfWork* w = ifGetWork();
    if (w->scoreag.gobj[i] != NULL) {
        ifSetHidden(w->scoreag.gobj[i]);
    }
}

void ifScoreAgThink(HSD_GObj* gobj) {
    f32 val;
    s32 n;
    HSD_JObj* jobj;
    IfData* data;
    GmGlobal* g = gmGetGlobalP();
    data = gobj->user_data;
    jobj = gobj->hsd_obj;
    val = g->race.dist[data->player] / 0.304788f;
    if (data->u.scoreag.shown_dist != val && val >= 0.0f) {
        data->u.scoreag.shown_dist = val;
        n = val;
        JObj_PauseTOBJAnimOnFrame(data->u.scoreag.jobj[0], (n / 1000) % 10);
        JObj_PauseTOBJAnimOnFrame(data->u.scoreag.jobj[1], (n / 100) % 10);
        JObj_PauseTOBJAnimOnFrame(data->u.scoreag.jobj[2], (n / 10) % 10);
        JObj_PauseTOBJAnimOnFrame(data->u.scoreag.jobj[3], n % 10);
        JObj_PauseTOBJAnimOnFrame(data->u.scoreag.jobj[4], (s32)(10.0f * val) % 10);
        JObj_PauseTOBJAnimOnFrame(data->u.scoreag.jobj[5], (s32)(100.0f * val) % 10);
    }
    HSD_JObjAnimAll(jobj);
}

void ifLoadScoreAgSceneModels(void) {
    void* s;
    struct HSD_Archive** arch;
    IfWork* w;
    w = ifGetWork();
    s = &w->scoreag;
    arch = ifGetStadiumScreenArchive();

    switch (gmGetPlyViewNum()) {
    case 1:
        lbArchive_LoadSections(*arch, s, "ScInfScoreAg1_scene_models", 0);
        break;
    case 2:
        lbArchive_LoadSections(*arch, s, "ScInfScoreAg2_scene_models", 0);
        break;
    default:
        lbArchive_LoadSections(*arch, s, "ScInfScoreAg4_scene_models", 0);
        break;
    }
}

void ifCreateScoreAg(s32 player, s32 idx) {
    IfPlySceneSet* s;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    IfData* data;
    IfWork* w = ifGetWork();
    s = &w->scoreag;

    if (player >= 4 || idx >= 4) {
        return;
    }
    gobj = ifCreatePlayerElement(idx, (*s->scene_models)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, ifScoreAgThink, 0x14);
    JObj_ReplaceMatAnimAll(jobj, *s->scene_models, 0.0f, 0.0f);
    data = ifAddData(gobj, 0x36, player, idx);
    s->gobj[idx] = gobj;
    data->u.scoreag.shown_dist = 0.0f;
    data->u.scoreag.jobj[0] = GObj_GetJObjAtIndex(gobj, 7);
    data->u.scoreag.jobj[1] = GObj_GetJObjAtIndex(gobj, 6);
    data->u.scoreag.jobj[2] = GObj_GetJObjAtIndex(gobj, 5);
    data->u.scoreag.jobj[3] = GObj_GetJObjAtIndex(gobj, 4);
    data->u.scoreag.jobj[4] = GObj_GetJObjAtIndex(gobj, 3);
    data->u.scoreag.jobj[5] = GObj_GetJObjAtIndex(gobj, 2);
    HSD_AObjSetRate(GObj_GetJObjAtIndex(gobj, 1)->aobj, 1.0f);
    lbaudio_PlaySFXFullVolume(SFX_city_point_get);
}

void ifDestroyAllScoreAg(void) {
    s32 i;
    IfPlySceneSet* s;
    IfWork* w = ifGetWork();
    s = &w->scoreag;
    for (i = 0; i < 4; i++) {
        if (s->gobj[i] != NULL) {
            ifDestroyGObj(s->gobj[i]);
            s->gobj[i] = NULL;
        }
    }
}
