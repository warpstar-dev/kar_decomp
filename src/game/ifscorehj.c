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

void ifShowScoreHj(s32 i) {
    IfWork* w = ifGetWork();
    if (w->scorehj.gobj[i] != NULL) {
        ifSetVisible(w->scorehj.gobj[i]);
    }
}

void ifHideScoreHj(s32 i) {
    IfWork* w = ifGetWork();
    if (w->scorehj.gobj[i] != NULL) {
        ifSetHidden(w->scorehj.gobj[i]);
    }
}

void ifScoreHjThink(HSD_GObj* gobj) {
    s32 v;
    HSD_JObj* jobj;
    IfData* d;
    f32 f;
    GmGlobal* g;
    g = gmGetGlobalP();
    d = gobj->user_data;
    jobj = gobj->hsd_obj;
    f = g->race.dist[d->player] / 0.304788f;
    if (d->u.scorehj.shown_dist != f && f >= 0.0f) {
        d->u.scorehj.shown_dist = f;
        v = f;
        JObj_PauseTOBJAnimOnFrame(d->u.scorehj.jobj[0], (v / 1000) % 10);
        JObj_PauseTOBJAnimOnFrame(d->u.scorehj.jobj[1], (v / 100) % 10);
        JObj_PauseTOBJAnimOnFrame(d->u.scorehj.jobj[2], (v / 10) % 10);
        JObj_PauseTOBJAnimOnFrame(d->u.scorehj.jobj[3], v % 10);
    }
    HSD_JObjAnimAll(jobj);
}

void ifLoadScoreHjSceneModels(void)
{
    IfPlySceneSet* out = &ifGetWork()->scorehj;
    struct HSD_Archive** arch = ifGetStadiumScreenArchive();

    switch (gmGetPlyViewNum()) {
    case 1:
        lbArchive_LoadSections(*arch, out, "ScInfScoreHj1_scene_models", 0);
        break;
    case 2:
        lbArchive_LoadSections(*arch, out, "ScInfScoreHj2_scene_models", 0);
        break;
    default:
        lbArchive_LoadSections(*arch, out, "ScInfScoreHj4_scene_models", 0);
        break;
    }
}

void ifCreateScoreHj(s32 player, s32 idx) {
    IfPlySceneSet* s;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    IfData* d;

    s = &(ifGetWork())->scorehj;
    if (player >= 4 || idx >= 4) {
        return;
    }
    {
        gobj = ifCreatePlayerElement(idx, (*s->scene_models)->joint);
        jobj = gobj->hsd_obj;
        HSD_GObj_SetupProc(gobj, ifScoreHjThink, 0x14);
        JObj_ReplaceMatAnimAll(jobj, *s->scene_models, 0.0f, 0.0f);
        d = ifAddData(gobj, 0x35, player, idx);
        s->gobj[idx] = gobj;
        d->u.scorehj.shown_dist = 0.0f;
        d->u.scorehj.jobj[0] = GObj_GetJObjAtIndex(gobj, 5);
        d->u.scorehj.jobj[1] = GObj_GetJObjAtIndex(gobj, 4);
        d->u.scorehj.jobj[2] = GObj_GetJObjAtIndex(gobj, 3);
        d->u.scorehj.jobj[3] = GObj_GetJObjAtIndex(gobj, 2);
        HSD_AObjSetRate(GObj_GetJObjAtIndex(gobj, 1)->aobj, 1.0f);
        lbaudio_PlaySFXFullVolume(SFX_city_point_get);
    }
}

void ifDestroyAllScoreHj(void) {
    s32 i;
    IfPlySceneSet* s;
    IfWork* w = ifGetWork();
    s = &w->scorehj;
    for (i = 0; i < 4; i++) {
        if (s->gobj[i] != NULL) {
            ifDestroyGObj(s->gobj[i]);
            s->gobj[i] = NULL;
        }
    }
}
