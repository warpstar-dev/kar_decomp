#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/mnmenu.h"
#include "game/lbairride.h"
#include "game/lbarchive.h"
#include "game/mnlib.h"

void mnGetCursorposScale(s8 a, s8 b, Vec3* out) {
    MnGlobal* g = mnGetGlobal();
    HSD_GObj* gobj = g->mainmenu.cursorpos.gobj[a];
    if (gobj != NULL) {
        MnMainMenuCursorposPanel* mn = gobj->user_data;
        *out = mn->scale[b];
    }
}

void mnGetCursorposPos(s8 a, s8 b, Vec3* out) {
    MnGlobal* g = mnGetGlobal();
    HSD_GObj* gobj = g->mainmenu.cursorpos.gobj[a];
    if (gobj != NULL) {
        MnMainMenuCursorposPanel* mn = gobj->user_data;
        *out = mn->pos[b];
    }
}

void mnInitOptionVisibility(s8 a, s8 option_num) {
    MnGlobal* g = mnGetGlobal();
    HSD_GObj* gobj = g->mainmenu.cursorpos.gobj[a];
    if (gobj != NULL) {
        s32 i;
        ((MnMainMenuCursorposPanel*)gobj->user_data)->option_num = option_num;
        for (i = 0; i < 6; i++) {
            if (i >= option_num) {
                mnHideCursor1(a, i);
            } else {
                mnShowCursor1(a, i);
            }
        }
    }
}

s8 var_mnOptionsBackFrames[8] = { 0, 10, 20, 30, 40, 50, 0, 0 };
s8 var_mnOptionsEnterFrames[8] = { 5, 15, 25, 35, 45, 55, 0, 0 };
s8 var_mnOptionsReturnFrames[7] = { 60, 70, 80, 90, 100, 110, 0 };
s8 var_mnOptionsLeaveFrames[7] = { 65, 75, 85, 95, 105, 115, 0 };

void mnAnimateOptionsReturn(s8 a) {
    MnSceneSet2* base = &mnGetGlobal()->mainmenu.cursorpos;
    HSD_GObj* gobj = base->gobj[a];
    if (gobj != NULL) {
        MnMainMenuCursorposPanel* u = gobj->user_data;
        u->state = 1;
        u->timer = 4;
        mnAddAnim(gobj->hsd_obj, *base->scene_models, var_mnOptionsReturnFrames[u->option_num - 1], 1.0f);
        mnSuspendCursor1Selection(a);
    }
}

void mnAnimateOptionsBack(s8 a) {
    MnSceneSet2* base = &mnGetGlobal()->mainmenu.cursorpos;
    HSD_GObj* gobj = base->gobj[a];
    if (gobj != NULL) {
        MnMainMenuCursorposPanel* u = gobj->user_data;
        u->state = 2;
        u->timer = 4;
        mnAddAnim(gobj->hsd_obj, *base->scene_models, var_mnOptionsBackFrames[u->option_num - 1], 1.0f);
        mnSuspendCursor1Selection(a);
    }
}

void mnAnimateOptionsEnter(s8 a) {
    MnSceneSet2* base = &mnGetGlobal()->mainmenu.cursorpos;
    HSD_GObj* gobj = base->gobj[a];
    if (gobj != NULL) {
        MnMainMenuCursorposPanel* u = gobj->user_data;
        u->state = 1;
        u->timer = 4;
        mnAddAnim(gobj->hsd_obj, *base->scene_models, var_mnOptionsEnterFrames[u->option_num - 1], 1.0f);
        mnSuspendCursor1Selection(a);
    }
}

void mnAnimateOptionsLeave(s8 a) {
    MnSceneSet2* base = &mnGetGlobal()->mainmenu.cursorpos;
    HSD_GObj* gobj = base->gobj[a];
    if (gobj != NULL) {
        MnMainMenuCursorposPanel* u = gobj->user_data;
        u->state = 2;
        u->timer = 4;
        mnAddAnim(gobj->hsd_obj, *base->scene_models, var_mnOptionsLeaveFrames[u->option_num - 1], 1.0f);
        mnSuspendCursor1Selection(a);
    }
}

static inline void updateWorld(HSD_GObj* gobj) {
    MnMainMenuCursorposPanel* u;
    s32 i;
    u = gobj->user_data;
    for (i = 0; i < 6; i++) {
        JObj_GetWorldPosition(u->jobj[i], NULL, &u->pos[i]);
    }
}

static inline void updatePositions(HSD_GObj* gobj) {
    MnMainMenuCursorposPanel* u;
    s32 i;
    u = gobj->user_data;
    for (i = 0; i < 6; i++) {
        HSD_JObjGetScale(u->jobj[i], &u->scale[i]);
    }
}

static void mnCursorposThink(HSD_GObj* gobj) {
    HSD_JObj* jobj;
    MnMainMenuCursorposPanel* u;
    mnGetGlobal();
    jobj = gobj->hsd_obj;
    u = gobj->user_data;
    HSD_JObjAnimAll(jobj);
    if (u->state && u->timer > 0) {
        if (--u->timer <= 0) {
            JObj_SetAllAOBJRateByFlags(jobj, 0xFFFF, 0.0f);
            u->timer = 0;
            if (u->state == 1) {
                mnRestoreCursor1Selection(u->idx);
            }
            u->state = 0;
        }
    }
    updatePositions(gobj);
    updateWorld(gobj);
}

void mnLoadCursorposSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetMainMenuArchive(), &d->mainmenu.cursorpos.scene_models, "ScMenCursorpos_scene_models", 0);
}

void mnCreateCursorpos(s8 idx) {
    MnSceneSet2* base = &mnGetGlobal()->mainmenu.cursorpos;
    HSD_GObj* gobj = mnCreateElementGObj((*base->scene_models)->joint);
    HSD_JObj* jobj = gobj->hsd_obj;
    MnMainMenuCursorposPanel* u;
    HSD_GObj_SetupProc(gobj, mnCursorposThink, 0);
    mnAddAnim(jobj, *base->scene_models, var_mnOptionsEnterFrames[0], 0.0f);
    u = mnAddElementData(gobj, 5);
    u->idx = idx;
    u->option_num = 0;
    u->state = 0;
    u->timer = 0;
    u->jobj[0] = GObj_GetJObjAtIndex(gobj, 1);
    u->jobj[1] = GObj_GetJObjAtIndex(gobj, 2);
    u->jobj[2] = GObj_GetJObjAtIndex(gobj, 3);
    u->jobj[3] = GObj_GetJObjAtIndex(gobj, 4);
    u->jobj[4] = GObj_GetJObjAtIndex(gobj, 5);
    u->jobj[5] = GObj_GetJObjAtIndex(gobj, 6);
    updatePositions(gobj);
    updateWorld(gobj);
    base->gobj[idx] = gobj;
}

void mnDestroyCursorpos(void) {
    MnGlobal* g;
    s32 i;
    for (i = 0; i < 2; i++) {
        g = (MnGlobal*)((u8*)mnGetGlobal() + (s8)i * 4);
        if (g->mainmenu.cursorpos.gobj[0] != NULL) {
            HSD_GObjFree(g->mainmenu.cursorpos.gobj[0]);
            g->mainmenu.cursorpos.gobj[0] = NULL;
        }
    }
}
