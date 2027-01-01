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

void ifShowScorePs(s32 i) {
    IfWork* w = ifGetWork();
    if (w->scoreps.gobj[i] != NULL) {
        ifSetVisible(w->scoreps.gobj[i]);
    }
}

void ifHideScorePs(s32 i) {
    IfWork* w = ifGetWork();
    if (w->scoreps.gobj[i] != NULL) {
        ifSetHidden(w->scoreps.gobj[i]);
    }
}

void ifScorePsThink(HSD_GObj* gobj) {
    HSD_JObj* jobj;
    IfData* d;
    s32 v;
    GmGlobal* g = gmGetGlobalP();
    d = gobj->user_data;
    jobj = gobj->hsd_obj;
    v = g->race.score[d->player];
    if (d->u.targetflight.shown_score != v) {
        d->u.targetflight.shown_score = v;
        JObj_PauseTOBJAnimOnFrame(d->u.targetflight.jobj[0], (v / 100) % 10);
        JObj_PauseTOBJAnimOnFrame(d->u.targetflight.jobj[1], (v / 10) % 10);
        JObj_PauseTOBJAnimOnFrame(d->u.targetflight.jobj[2], v % 10);
    }
    HSD_JObjAnimAll(jobj);
}

void ifLoadScorePsSceneModels(void)
{
    IfPlySceneSet* a = &ifGetWork()->scoreps;
    struct HSD_Archive** b = ifGetStadiumScreenArchive();
    switch (gmGetPlyViewNum()) {
    case 1:
        lbArchive_LoadSections(*b, a, "ScInfScorePs1_scene_models", 0);
        break;
    case 2:
        lbArchive_LoadSections(*b, a, "ScInfScorePs2_scene_models", 0);
        break;
    default:
        lbArchive_LoadSections(*b, a, "ScInfScorePs4_scene_models", 0);
        break;
    }
}

void ifCreateTargetFlightPointsElement(s32 player, s32 idx) {
    IfPlySceneSet* s;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    IfData* d;

    s = &(ifGetWork())->scoreps;
    if (player >= 4 || idx >= 4) {
        return;
    }
    {
        gobj = ifCreatePlayerElement(idx, (*s->scene_models)->joint);
        jobj = gobj->hsd_obj;
        HSD_GObj_SetupProc(gobj, ifScorePsThink, 0x14);
        JObj_ReplaceMatAnimAll(jobj, *s->scene_models, 0.0f, 0.0f);
        d = ifAddData(gobj, 0x34, player, idx);
        s->gobj[idx] = gobj;
        d->u.targetflight.shown_score = -1;
        d->u.targetflight.jobj[0] = GObj_GetJObjAtIndex(gobj, 4);
        d->u.targetflight.jobj[1] = GObj_GetJObjAtIndex(gobj, 3);
        d->u.targetflight.jobj[2] = GObj_GetJObjAtIndex(gobj, 2);
        HSD_AObjSetRate(GObj_GetJObjAtIndex(gobj, 1)->aobj, 1.0f);
        lbaudio_PlaySFXFullVolume(SFX_city_point_get);
    }
}

void ifDestroyAllScorePs(void) {
    s32 i;
    IfPlySceneSet* s;
    IfWork* w = ifGetWork();
    s = &w->scoreps;
    for (i = 0; i < 4; i++) {
        if (s->gobj[i] != NULL) {
            ifDestroyGObj(s->gobj[i]);
            s->gobj[i] = NULL;
        }
    }
}
