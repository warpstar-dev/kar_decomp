#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/ifwork.h"
#include "game/gmglobal.h"
#include "game/lbarchive.h"
#include "game/lbairride.h"

void ifRaceRecordShow(s32 i, s32 j) {
    IfWork* w = ifGetWork();
    if (w->laptime.gobj[i][j] != NULL) {
        ifSetVisible(w->laptime.gobj[i][j]);
    }
}

void ifRaceRecordHide(s32 i, s32 j) {
    IfWork* w = ifGetWork();
    if (w->laptime.gobj[i][j] != NULL) {
        ifSetHidden(w->laptime.gobj[i][j]);
    }
}

static inline void setDigit(HSD_GObj* gobj, s32 i, s32 v) {
    IfData* d = gobj->user_data;
    if (d->u.laptime.digit[i] != v) {
        d->u.laptime.digit[i] = v;
        JObj_PauseTOBJAnimOnFrame(d->u.laptime.jobj[i], v);
    }
}

void ifRaceRecordThink(HSD_GObj* gobj) {
    IfData* d;
    HSD_JObj* jobj;
    s32 cur;
    s32 max;
    s32 a, b, c, e, f;
    s32 v;

    ifGetWork();
    jobj = gobj->hsd_obj;
    d = gobj->user_data;
    HSD_JObjAnimAll(jobj);
    cur = gmGetRaceLapTime(d->player, d->u.laptime.lap);
    max = gmGetRaceBestLap(d->player);
    if (cur != 0) {
        HSD_JObjClearFlagsAll(jobj, 0x10);
        gmGetRaceLapMinSecMs(d->player, d->u.laptime.lap, &a, &b, &c, &e, &f);
        v = (a / 10) % 10;
        setDigit(gobj, 7, v);
        if (v <= 0) {
            HSD_JObjSetFlagsAll(d->u.laptime.jobj[7], 0x10);
        } else {
            HSD_JObjClearFlagsAll(d->u.laptime.jobj[7], 0x10);
        }
        setDigit(gobj, 6, a % 10);
        setDigit(gobj, 5, (b / 10) % 10);
        setDigit(gobj, 4, b % 10);
        setDigit(gobj, 3, (c / 10) % 10);
        setDigit(gobj, 2, c % 10);
        setDigit(gobj, 1, (e / 10) % 10);
        setDigit(gobj, 0, e % 10);
        if (f != 0) {
            JObj_SetMObjAnimFrameAndRate(jobj, 0, 1.0f);
            d->u.laptime.var_is_record = 1;
            gmSetRaceLapRecord(d->player, d->u.laptime.lap, 0);
        }
        if (d->u.laptime.var_is_record == 0) {
            if (cur == max) {
                JObj_SetMObjAnimFrameAndRate(jobj, 0x3C, 0.0f);
                d->u.laptime.var_is_record = 1;
            }
        } else if (d->u.laptime.var_is_record == 1) {
            if (cur > max) {
                JObj_SetMObjAnimFrameAndRate(jobj, 0, 0.0f);
                d->u.laptime.var_is_record = 0;
            }
        }
    }
}

void ifLoadLapTimeSceneModels(void) {
    IfWork* w;
    ifGetWork();
    w = ifGetWork();
    lbArchive_LoadSections(*ifGetCommonArchive(), &w->laptime.scene_models, "ScInfLaptime_scene_models", 0);
}

void ifRaceRecordCreate(s32 player, s32 idx, s32 lap) {
    IfLapTimeSceneSet* s;
    s8 count;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    IfData* d;

    s = &ifGetWork()->laptime;
    count = gmGetLaps();
    if (gmGetRule() != 0 || lap < count) {
        gobj = ifCreatePlayerGObj(idx, (*s->scene_models)->joint);
        jobj = gobj->hsd_obj;
        HSD_JObjSetFlagsAll(jobj, 0x10);
        HSD_GObj_SetupProc(gobj, ifRaceRecordThink, 0x14);
        JObj_ReplaceMatAnimAll(jobj, *s->scene_models, 0.0f, 0.0f);
        d = ifAddData(gobj, 0xA, player, idx);
        d->u.laptime.var_is_record = 0;
        d->u.laptime.lap = lap;
        d->u.laptime.digit[0] = 0;
        d->u.laptime.digit[1] = 0;
        d->u.laptime.digit[2] = 0;
        d->u.laptime.digit[3] = 0;
        d->u.laptime.digit[4] = 0;
        d->u.laptime.digit[5] = 0;
        d->u.laptime.digit[6] = 0;
        d->u.laptime.digit[7] = 0;
        d->u.laptime.jobj[7] = GObj_GetJObjAtIndex(gobj, 2);
        d->u.laptime.jobj[6] = GObj_GetJObjAtIndex(gobj, 1);
        d->u.laptime.jobj[5] = GObj_GetJObjAtIndex(gobj, 8);
        d->u.laptime.jobj[4] = GObj_GetJObjAtIndex(gobj, 7);
        d->u.laptime.jobj[3] = GObj_GetJObjAtIndex(gobj, 6);
        d->u.laptime.jobj[2] = GObj_GetJObjAtIndex(gobj, 5);
        d->u.laptime.jobj[1] = GObj_GetJObjAtIndex(gobj, 4);
        d->u.laptime.jobj[0] = GObj_GetJObjAtIndex(gobj, 3);
        if (lap != 0) {
            f32 y = HSD_JObjGetTranslationY(jobj);
            HSD_JObjSetTranslateY(jobj, y - 2.2f * lap);
        }
        s->gobj[idx][lap] = gobj;
    }
}

void ifRaceRecordDestroyAll(void) {
    IfWork* w = ifGetWork();
    IfLapTimeSceneSet* s = &w->laptime;
    s32 i, j;
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 3; j++) {
            if (s->gobj[i][j] != NULL) {
                ifDestroyGObj(s->gobj[i][j]);
                s->gobj[i][j] = NULL;
            }
        }
    }
}
