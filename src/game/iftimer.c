#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/ifwork.h"
#include "game/gmglobal.h"
#include "game/greventlighthouse.h"
#include "game/iflib.h"
#include "game/lbarchive.h"
#include "game/lbairride.h"
#include "game/plclearchecker.h"
#include "game/mnmenu.h"

void ifShowTimer(void) {
    IfWork* w = ifGetWork();
    if (w->time_gobj != NULL) {
        ifSetVisible(w->time_gobj);
    }
}

void ifHideTimer(void) {
    IfWork* w = ifGetWork();
    if (w->time_gobj != NULL) {
        ifSetHidden(w->time_gobj);
    }
}

static inline void setDigit(HSD_GObj* gobj, s32 idx, s32 v) {
    IfData* ud = gobj->user_data;
    s32 val = v;
    if (ud->u.timer.digits[idx] != val) {
        ud->u.timer.digits[idx] = val;
        ifUpdateElement(ud->u.timer.jobjs[idx], val);
    }
}

void ifTimerUpdate(HSD_GObj* gobj) {
    s32 a;
    s32 b;
    s32 c;
    ifGetWork();
    switch (gmGetRule()) {
    case 1:
    case 5:
    case 13:
    case 14:
    case 16:
    case 18:
        City_GetMinSecMs(&a, &b, &c);
        break;
    case 3:
    case 6:
        fn_gmGetLapTimeMinSecMs(&a, &b, &c);
        break;
    case 4:
        gmGetPlayTimeMinSecMs(&a, &b, &c);
        break;
    case 0:
    case 7:
    case 8:
    case 9:
    case 11:
    case 15:
        gmGetPlayTimeMinSecMs(&a, &b, &c);
        break;
    }
    setDigit(gobj, 5, (a / 10) % 10);
    setDigit(gobj, 4, a % 10);
    setDigit(gobj, 3, (b / 10) % 10);
    setDigit(gobj, 2, b % 10);
    setDigit(gobj, 1, (c / 10) % 10);
    setDigit(gobj, 0, c % 10);
}

void ifIndexTimerSymbols(void) {
    DynamicModelDesc*** p;
    struct HSD_Archive** arch;
    ifGetWork();
    p = &ifGetWork()->time_models;
    arch = ifGetCommonArchive();
    lbArchive_LoadSections(*arch, &p[0], "ScInfTime_scene_models", 0);
    lbArchive_LoadSections(*arch, &p[1], "ScInfTime4_scene_models", 0);
}

void ifCreateTimer(void) {
    IfWork* w = ifGetWork();
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    DynamicModelDesc** desc;
    IfData* ud;

    if (gmGetPlyViewNum() <= 1) {
        desc = w->time_models;
    } else {
        desc = w->time4_models;
    }
    if (gmGetCurrentMajor() == 4 && gmGetAirRideMode() == 2) {
        gobj = ifCreateGObjEx((*desc)->joint, 0x1B, 0x15, 1);
    } else if (gmGetCurrentMajor() == 4 && gmGetAirRideMode() == 1) {
        gobj = ifCreateGObjEx((*desc)->joint, 0x1B, 0x15, 1);
    } else {
        gobj = ifCreateGObjEx((*desc)->joint, 0x1A, 0x15, 1);
    }
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, ifTimerUpdate, 0x14);
    JObj_ReplaceMatAnimAll(jobj, *desc, 0.0f, 0.0f);
    ud = ifAddData(gobj, 3, 0, 0);
    ud->u.timer.digits[0] = 0;
    ud->u.timer.digits[1] = 0;
    ud->u.timer.digits[2] = 0;
    ud->u.timer.digits[3] = 0;
    ud->u.timer.digits[4] = 0;
    ud->u.timer.digits[5] = 0;
    if (gmGetPlyViewNum() <= 1) {
        ud->u.timer.jobjs[5] = GObj_GetJObjAtIndex(gobj, 6);
        ud->u.timer.jobjs[4] = GObj_GetJObjAtIndex(gobj, 5);
        ud->u.timer.jobjs[3] = GObj_GetJObjAtIndex(gobj, 4);
        ud->u.timer.jobjs[2] = GObj_GetJObjAtIndex(gobj, 3);
        ud->u.timer.jobjs[1] = GObj_GetJObjAtIndex(gobj, 2);
        ud->u.timer.jobjs[0] = GObj_GetJObjAtIndex(gobj, 1);
    } else {
        ud->u.timer.jobjs[5] = GObj_GetJObjAtIndex(gobj, 6);
        ud->u.timer.jobjs[4] = GObj_GetJObjAtIndex(gobj, 5);
        ud->u.timer.jobjs[3] = GObj_GetJObjAtIndex(gobj, 4);
        ud->u.timer.jobjs[2] = GObj_GetJObjAtIndex(gobj, 3);
        ud->u.timer.jobjs[1] = GObj_GetJObjAtIndex(gobj, 2);
        ud->u.timer.jobjs[0] = GObj_GetJObjAtIndex(gobj, 1);
    }
    w->time_gobj = gobj;
}

void ifDestroyTimer(void) {
    IfWork* w = ifGetWork();
    if (w->time_gobj != NULL) {
        ifDestroyGObj(w->time_gobj);
        w->time_gobj = NULL;
    }
}
