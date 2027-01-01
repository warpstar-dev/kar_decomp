#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnpanel.h"
#include "game/mnlib.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"
#include "game/lbairride.h"
#include "game/mnmenu.h"

s8 mnSelplyHandiCtFrameTable[2][3] = { { 0, 1, 2 }, { 0, 1, 3 } };

void mnSetSelplyHandiCtLevel(s8 a, s8 b, s8 level)
{
    MnGlobal* m;
    HSD_GObj* g;
    MnSelplyCtHandiPanel* d;
    s32 i;
    int c;
    m = (MnGlobal*)mnGetGlobal();
    g = m->selplyct.handi.gobj[a][b];
    if (g != NULL) {
        d = g->user_data;
        d->level = level;
        c = mnSelplyHandiCtFrameTable[b][2];
        for (i = 0; i <= level; i++) {
            JObj_SetFrameAndRate(d->jobjs[i], c, 0.0f);
        }
        for (; i <= 8; i++) {
            JObj_SetFrameAndRate(d->jobjs[i], 0, 0.0f);
        }
        mnShowElement(g);
    }
}

void mnRaiseSelplyHandiCtLevel(s8 a, s8 b, s8 level)
{
    MnGlobal* m;
    HSD_GObj* g;
    MnSelplyCtHandiPanel* d;
    u16 mask;
    s32 i;
    m = (MnGlobal*)mnGetGlobal();
    mask = 0;
    g = m->selplyct.handi.gobj[a][b];
    if (g != NULL) {
        d = g->user_data;
        if (d->level >= level) {
            d->level = level;
        } else {
            if (d->level < 8) {
                i = d->level + 1;
            }
            for (i = i; i <= level; i++) {
                mask |= 1 << i;
                JObj_SetFrameAndRate(d->jobjs[i], 0, 0.0f);
            }
            d->level = level;
            d->mask = mask;
            d->flip_timer = 2;
        }
        mnShowElement(g);
    }
}

void mnHideSelplyHandiCt(s8 a, s8 b) {
    MnGlobal* d = (MnGlobal*)mnGetGlobal();
    HSD_GObj* g = d->selplyct.handi.gobj[a][b];

    if (g != NULL) {
        mnHideElement(g);
    }
}

void mnSelplyHandiCtThink(HSD_GObj* g) {
    MnSelplyCtHandiPanel* mn = g->user_data;
    s8 val;
    s32 i;

    if (mn->flip_timer != 0) {
        mn->flip_timer--;
        val = mnSelplyHandiCtFrameTable[mn->mode][2 - mn->flip_timer];
        for (i = 0; i < 9; i++) {
            if (mn->mask & (1 << i)) {
                JObj_SetFrameAndRate(mn->jobjs[i], val, 0.0f);
            }
        }
    }
}

void mnLoadSelplyHandiCtSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplyCtArchive(), &d->selplyct.handi, "ScMenSelplyHandiCt_scene_models", 0);
}

void mnCreateSelplyHandiCt(s8 idx, s8 mode) {
    MnGlobal* d = mnGetGlobal();
    MnPlyDigitSet* s = &d->selplyct.handi;
    HSD_GObj* g;
    HSD_JObj* jobj;
    MnSelplyCtHandiPanel* mn;
    Vec3 pos;

    g = mnCreateElementGObj((*s->scene_models)->joint);
    jobj = g->hsd_obj;
    HSD_GObj_SetupProc(g, mnSelplyHandiCtThink, 1);
    mnAddAnim(jobj, *s->scene_models, 0.0f, 0.0f);
    mn = mnAddElementData(g, 0x57);
    mn->jobjs[0] = GObj_GetJObjAtIndex(g, 1);
    mn->jobjs[1] = GObj_GetJObjAtIndex(g, 2);
    mn->jobjs[2] = GObj_GetJObjAtIndex(g, 3);
    mn->jobjs[3] = GObj_GetJObjAtIndex(g, 4);
    mn->jobjs[4] = GObj_GetJObjAtIndex(g, 5);
    mn->jobjs[5] = GObj_GetJObjAtIndex(g, 6);
    mn->jobjs[6] = GObj_GetJObjAtIndex(g, 7);
    mn->jobjs[7] = GObj_GetJObjAtIndex(g, 8);
    mn->jobjs[8] = GObj_GetJObjAtIndex(g, 9);
    mn->mode = mode;
    mn->idx = idx;
    mn->mask = 0;
    mn->flip_timer = 0;
    if (mode == 0) {
        mnGetSelplyBoardCtHandicapPos(mn->idx, &pos);
    } else {
        fn_mnGetSelplyBoardCtCpuLevelPos(mn->idx, &pos);
    }
    HSD_JObjSetTranslate(jobj, &pos);
    s->gobj[idx][mode] = g;
}

static inline void destroy(s8 i, s8 j) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* (*g)[2] = d->selplyct.handi.gobj;
    if (g[i][j] != NULL) {
        HSD_GObjFree(g[i][j]);
        g[i][j] = NULL;
    }
}

void mnDestroySelplyHandiCt(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        destroy(i, 0);
        destroy(i, 1);
    }
}
