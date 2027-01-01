#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/ifwork.h"
#include "game/iflib.h"
#include "game/gmglobal.h"
#include "game/lbarchive.h"
#include "game/lbairride.h"
#include "game/gmmain.h"

void ifPauseGaugeCtThink(HSD_GObj* gobj) {
    IfData* d;
    s32 a;
    ifGetWork();
    d = gobj->user_data;
    a = d->view_player;
    if (gmGetPauseCursor() == -1) {
        ifDestroyPauseGaugeCt(a, d->u.pausegaugect.stat);
    }
}

void ifLoadPauseGaugeCtSceneModels(void) {
    IfWork* w = ifGetWork();
    lbArchive_LoadSections(*ifGetCommonArchive(), &w->pausegaugect.scene_models, "ScInfPausegaugect_scene_models", 0);
}

#define ABS(x) ((x) < 0 ? -(x) : (x))

/* ScInfPausegaugect: player a's bar for stat `stat` of the pause stat chart, placed on the ScInfPausepmct element of port b */
void ifCreatePauseGaugeCt(s32 a, s32 b, int stat)
{
    DynamicModelDesc** arch;
    IfWork* w = ifGetWork();
    IfPlySceneSet9* slots = &w->pausegaugect;
    HSD_GObj* gobj;
    
    HSD_JObj* jobj;
    IfData* ud;
    IfData* src;
    s32 n;

    if (DbIsExpoBuild != 0) {
        return;
    }
    arch = slots->scene_models;
    gobj = ifCreateGObjEx((*arch)->joint, 0x1B, 0x15, 1);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, ifPauseGaugeCtThink, 0x14);
    JObj_ReplaceMatAnimAll(jobj, *arch, 0.0f, 1.0f);
    ud = ifAddData(gobj, 0x43, a, b);
    ud->u.pausegaugect.stat = stat;
    src = w->pausepmct.gobj[b]->user_data;
    HSD_JObjSetTranslate(jobj, &src->u.pausepmct.pos[stat]);
    ud->u.pausegaugect.gauge = GObj_GetJObjAtIndex(gobj, 1);
    ud->u.pausegaugect.minus = GObj_GetJObjAtIndex(gobj, 6);
    ud->u.pausegaugect.tens = GObj_GetJObjAtIndex(gobj, 5);
    ud->u.pausegaugect.ones = GObj_GetJObjAtIndex(gobj, 4);
    n = plGetCityStatNum(a, stat, 0);
    if (stat != 8) {
        n += 2;
    }
    if (n > 0) {
        ifUpdateElement(ud->u.pausegaugect.gauge, n);
    }
    if (n > -10) {
        HSD_JObjSetFlagsAll(ud->u.pausegaugect.minus, 0x10);
    }
    if (n >= 10 || n <= -10) {
        ifUpdateElement(ud->u.pausegaugect.tens, ABS(n / 10));
    } else if (n < 0 && n > -10) {
        ifUpdateElement(ud->u.pausegaugect.tens, 10);
    } else {
        HSD_JObjSetFlagsAll(ud->u.pausegaugect.tens, 0x10);
    }
    ifUpdateElement(ud->u.pausegaugect.ones, ABS(n % 10));
    slots->gobj[b][stat] = gobj;
}

void ifDestroyPauseGaugeCt(s32 a, s32 b) {
    IfWork* w = ifGetWork();
    HSD_GObj* (*g)[9] = w->pausegaugect.gobj;
    HSD_GObj** p = &g[a][b];
    if (*p != NULL) {
        ifDestroyGObj(*p);
        *p = NULL;
    }
}

void ifDestroyAllStatCharts(void) {
    s32 i;
    s32 j;
    ifGetWork();
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 9; j++) {
            ifDestroyPauseGaugeCt(i, j);
        }
    }
}
