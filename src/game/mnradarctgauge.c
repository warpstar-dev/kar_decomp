#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"
#include "game/lbairride.h"
#include "game/mnlib.h"
#include "game/mnpanel.h"
#include "game/mnmenu.h"
#include "game/gmglobal.h"

static inline void setDigits(HSD_GObj* gobj, s32 n) {
    MnRadarctGaugePanel* d = gobj->user_data;

    if (n > -10) {
        HSD_JObjSetFlagsAll(d->minus, 0x10);
    } else {
        HSD_JObjClearFlagsAll(d->minus, 0x10);
        JObj_SetFrameAndRate(d->minus, 0, 0.0f);
    }
    if (n >= 10 || n <= -10) {
        HSD_JObjClearFlagsAll(d->tens, 0x10);
        JObj_SetFrameAndRate(d->tens, n / 10 < 0 ? -(n / 10) : n / 10, 0.0f);
    } else if (n < 0 && n > -10) {
        HSD_JObjClearFlagsAll(d->tens, 0x10);
        JObj_SetFrameAndRate(d->tens, 10, 0.0f);
    } else {
        HSD_JObjSetFlagsAll(d->tens, 0x10);
    }
    JObj_SetFrameAndRate(d->ones, n % 10 < 0 ? -(n % 10) : n % 10, 0.0f);
}

static void MnRadar_StatThink(HSD_GObj* gobj) {
    MnRadarctGaugePanel* d = gobj->user_data;
    HSD_JObj* jobj = gobj->hsd_obj;
    s32 n;
    Vec3 pos;
    f32 f;

    if (d->count >= d->max) {
        JObj_SetAllAOBJRateByFlags(jobj, 0xFFFF, 0.0f);
        return;
    }
    d->count++;
    HSD_JObjAnimAll(jobj);
    n = 0.5f * d->count;
    setDigits(gobj, n);
    mnGetRadarctIconPos(d->ply, d->stat, &pos, &f);
    if (f >= 50.0f) {
        d->count = d->max;
        n = 0.5f * d->count;
        JObj_SetFrameAndRate(jobj, n, 0.0f);
        setDigits(gobj, n);
    }
}

void mnLoadRadarctGaugeSceneModels(void) {
    MnGlobal* p = mnGetGlobal();
    lbArchive_LoadSections(*mnGetRadarctArchive(), &p->radarct.gauge.scene_models, "ScMenRadarctGauge_scene_models", 0);
}

void MnRadar_CreateStat(s32 id, s32 ply, s32 stat) {
    MnGlobal* g;
    HSD_GObj* (*rows)[9];
    DynamicModelDesc** desc;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnRadarctGaugePanel* d;
    s32 n;
    Vec3 v;

    g = mnGetGlobal();
    /* the target keeps &gauge and indexes it as rows of 9 words: rows[0][0] is scene_models,
     * rows[ply][stat + 1] is gauge.gobj[ply][stat] (gauge.gobj[ply][stat] itself holds g instead) */
    rows = (HSD_GObj* (*)[9])&g->radarct.gauge;
    desc = *(DynamicModelDesc***)rows;
    gobj = mnCreateElementGObj((*desc)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, MnRadar_StatThink, 1);
    mnAddAnim(jobj, *desc, 0.0f, 0.5f);
    d = mnAddElementData(gobj, 0xAF);
    d->count = 0;
    d->ply = ply;
    d->stat = stat;
    n = plGetCityStatNum(id, stat, 1);
    if (stat != 8) {
        n += 2;
    }
    d->max = 2.0f * n;
    d->minus = GObj_GetJObjAtIndex(gobj, 6);
    d->tens = GObj_GetJObjAtIndex(gobj, 5);
    d->ones = GObj_GetJObjAtIndex(gobj, 4);
    if (n <= 0) {
        setDigits(gobj, n);
    }
    mnGetRadarctIconPos(ply, stat, &v, NULL);
    HSD_JObjSetTranslate(jobj, &v);
    rows[ply][stat + 1] = gobj;
}

static inline void freeOne(s32 i, s32 j) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* (*g)[9] = d->radarct.gauge.gobj;
    HSD_GObj** p = &g[i][j];
    if (*p != NULL) {
        HSD_GObjFree(*p);
        *p = NULL;
    }
}

void mnDestroyRadarctGauge(void) {
    s32 i;
    s32 j;

    (u8*)mnGetGlobal();
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 9; j++) {
            freeOne(i, j);
        }
    }
}
