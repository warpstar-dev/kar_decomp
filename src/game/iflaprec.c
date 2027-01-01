#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/ifwork.h"
#include "game/gmglobal.h"
#include "game/lbarchive.h"
#include "game/lbairride.h"

void ifShowLapRec(s32 i) {
    IfWork* w = ifGetWork();
    if (w->laprec.gobj[i] != NULL) {
        ifSetVisible(w->laprec.gobj[i]);
    }
}

void ifHideLapRec(s32 i) {
    IfWork* w = ifGetWork();
    if (w->laprec.gobj[i] != NULL) {
        ifSetHidden(w->laprec.gobj[i]);
    }
}

static inline void setDigit(HSD_GObj* gobj, s32 i, s32 v) {
    IfData* d = gobj->user_data;
    if (d->u.laprec.digit[i] != v) {
        d->u.laprec.digit[i] = v;
        JObj_PauseTOBJAnimOnFrame(d->u.laprec.jobj[i], v);
    }
}

void ifLapRecThink(HSD_GObj* gobj) {
    GmRaceState* g;
    HSD_JObj* jobj;
    IfData* d;
    s32 a, b, c;
    s32 i;

    g = &gmGetGlobalP()->race;
    ifGetWork();
    jobj = gobj->hsd_obj;
    d = gobj->user_data;
    HSD_JObjAnimAll(jobj);
    if (g->best_lap[d->player] != 0) {
        HSD_JObjClearFlagsAll(jobj, 0x10);
        gmGetRaceBestLapMinSecMs(d->player, &a, &b, &c);
        setDigit(gobj, 5, (a / 10) % 10);
        setDigit(gobj, 4, a % 10);
        setDigit(gobj, 3, (b / 10) % 10);
        setDigit(gobj, 2, b % 10);
        setDigit(gobj, 1, (c / 10) % 10);
        setDigit(gobj, 0, c % 10);
        if (g->best_lap[d->player] != d->u.laprec.best_lap) {
            d->u.laprec.best_lap = g->best_lap[d->player];
            for (i = 0; i < 6; i++) {
                JObj_SetMObjAnimFrameAndRate(((IfData*) gobj->user_data)->u.laprec.jobj[i], 0, 1.0f);
            }
        }
    }
}

void ifLoadLapRecSceneModels(void) {
    IfWork* w;
    ifGetWork();
    w = ifGetWork();
    lbArchive_LoadSections(*ifGetCommonArchive(), &w->laprec.scene_models, "ScInfLaprec_scene_models", 0);
}

void ifCreateLapRec(s32 player, s32 idx) {
    IfWork* w;
    IfPlySceneSet* s;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    IfData* d;

    w = ifGetWork();
    s = &w->laprec;
    gobj = ifCreatePlayerGObj(idx, (*s->scene_models)->joint);
    jobj = gobj->hsd_obj;
    HSD_JObjSetFlagsAll(jobj, 0x10);
    HSD_GObj_SetupProc(gobj, ifLapRecThink, 0x14);
    JObj_ReplaceMatAnimAll(jobj, *s->scene_models, 0.0f, 0.0f);
    d = ifAddData(gobj, 0xB, player, idx);
    d->u.laprec.digit[0] = 0;
    d->u.laprec.digit[1] = 0;
    d->u.laprec.digit[2] = 0;
    d->u.laprec.digit[3] = 0;
    d->u.laprec.digit[4] = 0;
    d->u.laprec.digit[5] = 0;
    d->u.laprec.jobj[5] = GObj_GetJObjAtIndex(gobj, 7);
    d->u.laprec.jobj[4] = GObj_GetJObjAtIndex(gobj, 6);
    d->u.laprec.jobj[3] = GObj_GetJObjAtIndex(gobj, 5);
    d->u.laprec.jobj[2] = GObj_GetJObjAtIndex(gobj, 4);
    d->u.laprec.jobj[1] = GObj_GetJObjAtIndex(gobj, 3);
    d->u.laprec.jobj[0] = GObj_GetJObjAtIndex(gobj, 2);
    d->u.laprec.best_lap = 0;
    s->gobj[idx] = gobj;
}

void ifDestroyAllLapRec(void) {
    IfWork* w = ifGetWork();
    IfPlySceneSet* s = &w->laprec;
    s32 i;
    for (i = 0; i < 4; i++) {
        if (s->gobj[i] != NULL) {
            ifDestroyGObj(s->gobj[i]);
            s->gobj[i] = NULL;
        }
    }
}
