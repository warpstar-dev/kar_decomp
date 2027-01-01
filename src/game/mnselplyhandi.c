#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnlib.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/mnmenu.h"
#include "game/lbarchive.h"
#include "game/lbairride.h"

s8 mnSelplyHandiFrameTable[2][3] = { { 0, 1, 2 }, { 0, 1, 3 } };

void mnSetSelplyHandiLevel(s8 a, s8 b, s8 level)
{
    MnGlobal* m;
    HSD_GObj* g;
    MnSelplyHandiPanel* d;
    s32 i;
    int c;
    m = (MnGlobal*)mnGetGlobal();
    g = m->selply.handi.gobj[a][b];
    if (g != NULL) {
        d = g->user_data;
        d->level = level;
        c = mnSelplyHandiFrameTable[b][2];
        for (i = 0; i <= level; i++) {
            JObj_SetFrameAndRate(d->jobjs[i], c, 0.0f);
        }
        for (; i <= 8; i++) {
            JObj_SetFrameAndRate(d->jobjs[i], 0, 0.0f);
        }
        mnShowElement(g);
    }
}

void mnRaiseSelplyHandiLevel(s8 a, s8 b, s8 level)
{
    MnGlobal* m;
    HSD_GObj* g;
    MnSelplyHandiPanel* d;
    u16 mask;
    s32 i;
    m = (MnGlobal*)mnGetGlobal();
    mask = 0;
    g = m->selply.handi.gobj[a][b];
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
            d->timer = 2;
        }
        mnShowElement(g);
    }
}

void mnHideSelplyHandi(s8 a, s8 b)
{
    MnGlobal* m = (MnGlobal*)mnGetGlobal();
    HSD_GObj* g = m->selply.handi.gobj[a][b];
    if (g != NULL) {
        mnHideElement(g);
    }
}

extern char String__jobj_flags_JOBJ_USE_QUATERNION__24[];

void mnSelplyHandiThink(HSD_GObj* g)
{
    HSD_JObj* jobj;
    MnSelplyHandiPanel* d;
    s32 c;
    s32 i;
    Vec3 pos;
    d = g->user_data;
    jobj = g->hsd_obj;
    if (d->timer != 0) {
        d->timer--;
        c = mnSelplyHandiFrameTable[d->mode][2 - d->timer];
        for (i = 0; i < 9; i++) {
            if (d->mask & (1 << i)) {
                JObj_SetFrameAndRate(d->jobjs[i], c, 0.0f);
            }
        }
    }
    if (d->mode == 0) {
        mnGetSelplyBoardHandicapPos(d->idx, &pos);
    } else {
        mnGetSelplyBoardCpuLevelPos(d->idx, &pos);
    }
    HSD_JObjSetTranslate(jobj, &pos);
}

void mnLoadSelplyHandiSceneModels(void)
{
    MnGlobal* m = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplyArchive(), &m->selply.handi, "ScMenSelplyHandi_scene_models", 0);
}

void mnCreateSelplyHandi(s8 idx, s8 mode)
{
    MnGlobal* m = mnGetGlobal();
    MnPlyDigitSet* s = &m->selply.handi;
    HSD_GObj* g = mnCreateElementGObj((*s->scene_models)->joint);
    HSD_JObj* jobj = g->hsd_obj;
    MnSelplyHandiPanel* d;
    Vec3 pos;
    HSD_GObj_SetupProc(g, mnSelplyHandiThink, 1);
    mnAddAnim(jobj, *s->scene_models, 0.0f, 0.0f);
    d = mnAddElementData(g, 0x43);
    d->jobjs[0] = GObj_GetJObjAtIndex(g, 1);
    d->jobjs[1] = GObj_GetJObjAtIndex(g, 2);
    d->jobjs[2] = GObj_GetJObjAtIndex(g, 3);
    d->jobjs[3] = GObj_GetJObjAtIndex(g, 4);
    d->jobjs[4] = GObj_GetJObjAtIndex(g, 5);
    d->jobjs[5] = GObj_GetJObjAtIndex(g, 6);
    d->jobjs[6] = GObj_GetJObjAtIndex(g, 7);
    d->jobjs[7] = GObj_GetJObjAtIndex(g, 8);
    d->jobjs[8] = GObj_GetJObjAtIndex(g, 9);
    d->mode = mode;
    d->idx = idx;
    d->mask = 0;
    d->timer = 0;
    if (mode == 0) {
        mnGetSelplyBoardHandicapPos(d->idx, &pos);
    } else {
        mnGetSelplyBoardCpuLevelPos(d->idx, &pos);
    }
    HSD_JObjSetTranslate(jobj, &pos);
    s->gobj[idx][mode] = g;
}

static inline void destroy(s8 i, s8 j) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* (*g)[2] = d->selply.handi.gobj;
    if (g[i][j] != NULL) {
        HSD_GObjFree(g[i][j]);
        g[i][j] = NULL;
    }
}

void mnDestroySelplyHandi(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        destroy(i, 0);
        destroy(i, 1);
    }
}
