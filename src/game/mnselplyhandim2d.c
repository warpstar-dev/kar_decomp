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

s8 mnSelplyHandim2dFrameTable[8] = { 0, 1, 2, 0, 1, 3, 0, 0 };

void mnSetSelplyHandim2dLevel(s8 i, s8 level, s8 mode) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj;
    d = (MnGlobal*)((u8*)d + i * 4);
    gobj = d->selplym2d.handi.gobj[0];
    if (gobj != NULL) {
        MnSelplyM2dHandiPanel* it = gobj->user_data;
        it->mode = mode;
        if (mode == -1) {
            it->level = 0;
            it->timer = 0;
            it->mask = 0;
        } else {
            s32 j;
            int val;
            it->level = level;
            val = mnSelplyHandim2dFrameTable[mode * 3 + 2];
            for (j = 0; j <= level; j++) {
                JObj_SetFrameAndRate(it->jobjs[j], val, 0.0f);
            }
            for (; j <= 4; j++) {
                JObj_SetFrameAndRate(it->jobjs[j], 0, 0.0f);
            }
        }
    }
}

void mnRaiseSelplyHandim2dLevel(s8 i, s8 level, s8 mode) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj;
    u16 mask = 0;
    d = (MnGlobal*)((u8*)d + i * 4);
    gobj = d->selplym2d.handi.gobj[0];
    if (gobj != NULL) {
        MnSelplyM2dHandiPanel* it = gobj->user_data;
        s32 j;
        if (mode == -1) {
            it->mode = mode;
            return;
        }
        if (it->mode != mode) {
            j = 0;
        } else if (it->level >= level) {
            it->level = level;
            it->mode = mode;
            return;
        } else if (it->level < 4) {
            j = it->level + 1;
        }
        for (j = j; j <= level; j++) {
            mask |= 1 << j;
            JObj_SetFrameAndRate(it->jobjs[j], 0, 0.0f);
        }
        it->level = level;
        it->mode = mode;
        it->mask = mask;
        it->timer = 2;
    }
}

void mnShowSelplyHandim2d(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj;
    d = (MnGlobal*)((u8*)d + i * 4);
    gobj = d->selplym2d.handi.gobj[0];
    if (gobj != NULL) {
        if (((MnSelplyM2dHandiPanel*) gobj->user_data)->mode == -1) {
            mnHideElement(gobj);
        } else {
            mnShowElement(gobj);
        }
    }
}

void mnHideSelplyHandim2d(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj;
    d = (MnGlobal*)((u8*)d + i * 4);
    gobj = d->selplym2d.handi.gobj[0];
    if (gobj != NULL) {
        mnHideElement(gobj);
    }
}

static void mnSelplyHandim2dThink(HSD_GObj* gobj) {
    Vec3 pos;
    MnSelplyM2dHandiPanel* it;
    s32 val;
    HSD_JObj* jobj;
    s32 j;

    (void*)mnGetGlobal();
    it = gobj->user_data;
    jobj = gobj->hsd_obj;
    mnGetSelplyPosm2dPos(it->idx, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    if (it->timer != 0) {
        it->timer--;
        val = (mnSelplyHandim2dFrameTable + it->mode * 3)[2 - it->timer];
        for (j = 0; j < 5; j++) {
            if (it->mask & (1 << j)) {
                JObj_SetFrameAndRate(it->jobjs[j], val, 0.0f);
            }
        }
    }
}

void mnLoadSelplyHandim2dSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplym2dArchive(), &d->selplym2d.handi, "ScMenSelplyHandim2d_scene_models", 0);
}

void mnCreateSelplyHandim2d(s8 idx) {
    MnPlySceneSet* s;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnSelplyM2dHandiPanel* it;
    s = &mnGetGlobal()->selplym2d.handi;
    gobj = mnCreateGObj((*s->scene_models)->joint, 4, 0);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnSelplyHandim2dThink, 1);
    mnAddAnim(jobj, *s->scene_models, 0.0f, 0.0f);
    it = mnAddElementData(gobj, 0x39);
    it->idx = idx;
    it->jobjs[0] = GObj_GetJObjAtIndex(gobj, 1);
    it->jobjs[1] = GObj_GetJObjAtIndex(gobj, 2);
    it->jobjs[2] = GObj_GetJObjAtIndex(gobj, 3);
    it->jobjs[3] = GObj_GetJObjAtIndex(gobj, 4);
    it->jobjs[4] = GObj_GetJObjAtIndex(gobj, 5);
    it->level = 0;
    it->mode = 0;
    it->mask = 0;
    it->timer = 0;
    mnHideElement(gobj);
    s->gobj[idx] = gobj;
}

static inline void destroy(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selplym2d.handi.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}
void mnDestroySelplyHandim2d(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        destroy(i);
    }
}
