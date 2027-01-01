#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/ifwork.h"
#include "game/gmglobal.h"
#include "game/lbarchive.h"
#include "game/lbairride.h"
#include "game/plclearchecker.h"

static inline void setDigit(HSD_GObj* gobj, s32 i, s32 v) {
    IfData* d = gobj->user_data;
    if (d->u.resultfree.digit[i] != v) {
        d->u.resultfree.digit[i] = v;
        JObj_PauseTOBJAnimOnFrame(d->u.resultfree.jobj[i], v);
    }
}

void ifResultFreeThink(HSD_GObj* gobj) {
    IfData* d;
    s8 r;
    s32 a, b, c;

    ifGetWork();
    d = gobj->user_data;
    r = gmGetPauseCursor();
    if (r == -1) {
        ifDestroyResultFree();
        return;
    }
    if (d->u.resultfree.cursor != r) {
        d->u.resultfree.cursor = r;
        if (d->u.resultfree.cursor_jobj != NULL) {
            ifUpdateElement(d->u.resultfree.cursor_jobj, d->u.resultfree.cursor);
        }
    }
    gmGetRaceBestLapMinSecMs(d->player, &a, &b, &c);
    if (a == 0 && b == 0 && c == 0) {
        a = 99;
        b = 99;
        c = 99;
    }
    setDigit(gobj, 5, (a / 10) % 10);
    setDigit(gobj, 4, a % 10);
    setDigit(gobj, 3, (b / 10) % 10);
    setDigit(gobj, 2, b % 10);
    setDigit(gobj, 1, (c / 10) % 10);
    setDigit(gobj, 0, c % 10);
}

void ifLoadResultFreeSceneModels(void) {
    IfWork* w = ifGetWork();
    lbArchive_LoadSections(*ifGetScreenArchive(), &w->resultfree.scene_models, "ScInfResultfree_scene_models", 0);
}

void ifCreateResultFree(s32 player) {
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    DynamicModelDesc** desc;
    IfData* ud;
    IfWork* w = ifGetWork();
    if (gmGetPlyViewNum() == 1) {
        desc = w->resultfree.scene_models;
    } else {
        return;
    }
    gobj = ifCreateGObjEx((*desc)->joint, 0x1B, 0x15, 1);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, ifResultFreeThink, 0x14);
    JObj_ReplaceMatAnimAll(jobj, *desc, 0.0f, 1.0f);
    ud = ifAddData(gobj, 0x44, player, 0);
    ud->u.resultfree.cursor = 0;
    ud->u.resultfree.cursor_jobj = GObj_GetJObjAtIndex(gobj, 7);
    ud->u.resultfree.digit[0] = -1;
    ud->u.resultfree.digit[1] = -1;
    ud->u.resultfree.digit[2] = -1;
    ud->u.resultfree.digit[3] = -1;
    ud->u.resultfree.digit[4] = -1;
    ud->u.resultfree.digit[5] = -1;
    ifUpdateElement(ud->u.resultfree.cursor_jobj, ud->u.resultfree.cursor);
    ud->u.resultfree.jobj[5] = GObj_GetJObjAtIndex(gobj, 0x11);
    ud->u.resultfree.jobj[4] = GObj_GetJObjAtIndex(gobj, 0x10);
    ud->u.resultfree.jobj[3] = GObj_GetJObjAtIndex(gobj, 0xF);
    ud->u.resultfree.jobj[2] = GObj_GetJObjAtIndex(gobj, 0xE);
    ud->u.resultfree.jobj[1] = GObj_GetJObjAtIndex(gobj, 0xD);
    ud->u.resultfree.jobj[0] = GObj_GetJObjAtIndex(gobj, 0xC);
    w->resultfree.gobj = gobj;
}

void ifDestroyResultFree(void) {
    IfWork* w = ifGetWork();
    if (w->resultfree.gobj != NULL) {
        ifDestroyGObj(w->resultfree.gobj);
        w->resultfree.gobj = NULL;
    }
}
