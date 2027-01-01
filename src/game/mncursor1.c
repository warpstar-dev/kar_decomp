#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnlib.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/lbarchive.h"
#include "game/lbairride.h"
#include "game/mnmenu.h"

void mnSetOptionNameFrame(s8 a, s8 b, s8 name, s8 kind) {
    MnGlobal* g = mnGetGlobal();
    HSD_GObj* gobj = g->mainmenu.cursor1.gobj[a][b];
    if (gobj != NULL) {
        MnMainMenuCursor1Panel* u = gobj->user_data;
        u->name = name;
        u->kind = kind;
        JObj_SetFrameAndRateTOBJ(u->name_jobj, name, 0.0f);
        JObj_SetFrameAndRate(u->state_jobj, u->state + u->kind * 3, 0.0f);
    }
}

void mnRestoreCursor1Selection(s8 idx) {
    MnGlobal* d;
    MnMainMenuCursor1Set* c;
    s32 i;
    d = mnGetGlobal();
    c = &d->mainmenu.cursor1;
    for (i = 0; i < 6; i++) {
        HSD_GObj* o = c->gobj[idx][i];
        if (o != NULL) {
            MnMainMenuCursor1Panel* s = o->user_data;
            if (s->state != 0) {
                s->state = 2;
                JObj_SetFrameAndRate(s->state_jobj, s->state + s->kind * 3, 0.0f);
            }
        }
    }
}

void mnSuspendCursor1Selection(s8 idx) {
    MnGlobal* d;
    MnMainMenuCursor1Set* c;
    s32 i;
    d = mnGetGlobal();
    c = &d->mainmenu.cursor1;
    for (i = 0; i < 6; i++) {
        HSD_GObj* o = c->gobj[idx][i];
        MnMainMenuCursor1Panel* s;
        if (o == NULL) {
            break;
        }
        s = o->user_data;
        if (s->state != 0) {
            s->state = 1;
            JObj_SetFrameAndRate(s->state_jobj, s->state + s->kind * 3, 0.0f);
        }
    }
}

void mnSelectCursor1(s8 a, s8 b) {
    MnGlobal* g = mnGetGlobal();
    HSD_GObj* gobj = g->mainmenu.cursor1.gobj[a][b];
    if (gobj != NULL) {
        MnMainMenuCursor1Panel* u = gobj->user_data;
        u->state = 2;
        JObj_SetFrameAndRate(u->state_jobj, u->state + u->kind * 3, 0.0f);
        JObj_SetFrameAndRateMOBJ(u->name_jobj, 1, 0.0f);
        if (!u->kind) {
            u->timer = 9;
            JObj_SetFrameAndRate(u->var_select_jobj, 0, 1.0f);
        } else {
            u->timer = 0;
            JObj_SetFrameAndRate(u->var_select_jobj, 0, 0.0f);
        }
    }
}

void mnDeselectCursor1(s8 a, s8 b) {
    MnGlobal* g = mnGetGlobal();
    HSD_GObj* gobj = g->mainmenu.cursor1.gobj[a][b];
    if (gobj != NULL) {
        MnMainMenuCursor1Panel* u = gobj->user_data;
        u->state = 0;
        JObj_SetFrameAndRate(u->state_jobj, u->state + u->kind * 3, 0.0f);
        JObj_SetFrameAndRateMOBJ(u->name_jobj, 1, 0.0f);
        u->timer = 0;
        JObj_SetFrameAndRate(u->var_select_jobj, 0, 0.0f);
    }
}

void mnShowCursor1(s8 a, s8 b) {
    MnGlobal* g = mnGetGlobal();
    HSD_GObj* gobj = g->mainmenu.cursor1.gobj[a][b];
    if (gobj != NULL) {
        mnShowElement(gobj);
    }
}

void mnHideCursor1(s8 a, s8 b) {
    MnGlobal* g = mnGetGlobal();
    HSD_GObj* gobj = g->mainmenu.cursor1.gobj[a][b];
    if (gobj != NULL) {
        mnHideElement(gobj);
    }
}

void mnCursor1Think(HSD_GObj* gobj) {
    MnMainMenuCursor1Panel* w;
    HSD_JObj* jobj;
    Vec3 pos;
    Vec3 scale;
    jobj = gobj->hsd_obj;
    w = gobj->user_data;

    HSD_JObjAnimAll(jobj);
    mnGetCursorposPos(w->idx, w->slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    mnGetCursorposScale(w->idx, w->slot, &scale);
    HSD_JObjSetScale(jobj, &scale);
    if (w->state != 0 && w->kind == 0) {
        if (--w->timer <= 0) {
            w->timer = 9;
            JObj_SetFrameAndRate(w->var_select_jobj, 10, 1.0f);
        }
    }
}

void mnLoadCursor1SceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetMainMenuArchive(), &d->mainmenu.cursor1, "ScMenCursor1_scene_models", 0);
}

void mnCreateCursor1(s8 idx, s8 slot) {
    MnMainMenuCursor1Set* s = &mnGetGlobal()->mainmenu.cursor1;
    HSD_GObj* gobj = mnCreateElementGObj((*s->scene_models)->joint);
    HSD_JObj* jobj = gobj->hsd_obj;
    MnMainMenuCursor1Panel* mn;
    Vec3 pos;
    Vec3 scale;

    HSD_GObj_SetupProc(gobj, mnCursor1Think, 1);
    mnAddAnim(jobj, *s->scene_models, 0.0f, 0.0f);
    mn = mnAddElementData(gobj, 4);
    mn->idx = idx;
    mn->slot = slot;
    mn->state = 0;
    mn->kind = 0;
    mn->timer = 0;
    mn->name = 0;
    mn->state_jobj = GObj_GetJObjAtIndex(gobj, 1);
    mn->name_jobj = GObj_GetJObjAtIndex(gobj, 7);
    mn->var_select_jobj = GObj_GetJObjAtIndex(gobj, 6);
    JObj_SetFrameAndRate(mn->state_jobj, mn->state + mn->kind * 3, 0.0f);
    JObj_SetFrameAndRateMOBJ(mn->name_jobj, mn->name, 0.0f);
    JObj_SetFrameAndRateTOBJ(mn->name_jobj, 0, 0.0f);
    JObj_SetFrameAndRate(mn->var_select_jobj, 0, 0.0f);
    mnGetCursorposPos(mn->idx, mn->slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    mnGetCursorposScale(mn->idx, mn->slot, &scale);
    HSD_JObjSetScale(jobj, &scale);
    s->gobj[idx][slot] = gobj;
}

static inline void destroyCursor(s8 idx, s8 slot)
{
    MnGlobal* g = mnGetGlobal();
    MnMainMenuCursor1Set* s = &g->mainmenu.cursor1;

    if (s->gobj[idx][slot] != NULL) {
        HSD_GObjFree(s->gobj[idx][slot]);
        s->gobj[idx][slot] = NULL;
    }
}

void mnDestroyCursor1(void)
{
    s32 i;

    for (i = 0; i < 6; i++) {
        destroyCursor(0, i);
        destroyCursor(1, i);
    }
}
