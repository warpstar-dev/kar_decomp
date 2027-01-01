#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/ifwork.h"
#include "game/gmglobal.h"
#include "game/lbarchive.h"
#include "game/lbairride.h"
#include "game/plclearchecker.h"

static inline void setDigit(HSD_GObj* gobj, s32 i, s32 v) {
    s32 val = v;
    IfData* d = gobj->user_data;
    if (d->u.resulttimescore.digit[i] != val) {
        d->u.resulttimescore.digit[i] = val;
        JObj_PauseTOBJAnimOnFrame(d->u.resulttimescore.jobj[i], val);
    }
}

void ifResultTimeScoreThink(HSD_GObj* gobj) {
    IfData* d;
    s32 t;
    s32 h;
    s32 m;
    s32 cs;

    ifGetWork();
    d = gobj->user_data;
    HSD_JObjAnimAll(gobj->hsd_obj);
    t = gmGetRaceTime(d->player);
    m = t / 60 % 60;
    cs = 99.0f * (f32)(t % 60) / 59.0f;
    h = t / 3600;
    setDigit(gobj, 5, (h / 10) % 10);
    setDigit(gobj, 4, h % 10);
    setDigit(gobj, 3, (m / 10) % 10);
    setDigit(gobj, 2, m % 10);
    setDigit(gobj, 1, (cs / 10) % 10);
    setDigit(gobj, 0, cs % 10);
}

void ifLoadResultTimeScoreSceneModels(void) {
    IfWork* w = ifGetWork();
    lbArchive_LoadSections(*ifGetScreenArchive(), &w->resulttimescore.scene_models, "ScInfResulttimescore_scene_models", 0);
}

void ifCreateResultTimeScore(s32 player) {
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    DynamicModelDesc** desc;
    IfData* ud;
    IfWork* w = ifGetWork();
    if (gmGetPlyViewNum() == 1) {
        desc = w->resulttimescore.scene_models;
    } else {
        return;
    }
    gobj = ifCreateGObjEx((*desc)->joint, 0x1B, 0x15, 1);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, ifResultTimeScoreThink, 0x14);
    JObj_ReplaceMatAnimAll(jobj, *desc, 0.0f, 1.0f);
    ud = ifAddData(gobj, 0x46, player, 0);
    ud->u.resulttimescore.digit[0] = -1;
    ud->u.resulttimescore.digit[1] = -1;
    ud->u.resulttimescore.digit[2] = -1;
    ud->u.resulttimescore.digit[3] = -1;
    ud->u.resulttimescore.digit[4] = -1;
    ud->u.resulttimescore.digit[5] = -1;
    ud->u.resulttimescore.jobj[5] = GObj_GetJObjAtIndex(gobj, 8);
    ud->u.resulttimescore.jobj[4] = GObj_GetJObjAtIndex(gobj, 7);
    ud->u.resulttimescore.jobj[3] = GObj_GetJObjAtIndex(gobj, 6);
    ud->u.resulttimescore.jobj[2] = GObj_GetJObjAtIndex(gobj, 5);
    ud->u.resulttimescore.jobj[1] = GObj_GetJObjAtIndex(gobj, 4);
    ud->u.resulttimescore.jobj[0] = GObj_GetJObjAtIndex(gobj, 3);
    w->resulttimescore.gobj = gobj;
}
