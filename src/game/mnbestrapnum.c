#include "types.h"
#include "dolphin/mtxtypes.h"
#include <sysdolphin/baselib/jobj.h>
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"
#include "game/mnlib.h"
#include "game/mnpanel.h"
#include "game/lbairride.h"
#include "game/mnbestrapbg.h"
#include "game/gmglobal.h"
#include "game/mnmenu.h"

/* The sboard number panels (mnBestrapNum*). The digit setter's record is GmRecordDate (callers copy it as two words). */

void mnBestrapNumLoadSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetBestrapArchive(), &d->sboard.num, "ScMenSboardNum_scene_models", 0);
}

void mnBestrapNumThink(HSD_GObj* gobj) {
    HSD_JObjAnimAll(((MnSboardNumPanel*)gobj->user_data)->var_new_record_jobj);
}

void mnBestrapNumCreate(void)
{
    Vec3 pos;
    MnSceneSet18* slot;
    f32 f;
    HSD_GObj* gobj;
    s32 i;
    HSD_JObj* jobj;
    s32 idx;
    MnSboardNumPanel* d;
    u8 mode;

    slot = &mnGetGlobal()->sboard.num;
    for (i = 0; i < 18; i++) {
        if (i >= 9) {
            idx = i - 9;
            mode = 1;
        } else {
            idx = i;
            mode = 2;
        }
        gobj = mnCreateElementGObj((*slot->scene_models)->joint);
        jobj = gobj->hsd_obj;
        f = 0.0f;
        mnAddAnim(jobj, *slot->scene_models, f, f);
        mnBestrapPosGetPos(idx, mode, &pos);
        HSD_JObjSetTranslate(jobj, &pos);
        d = mnAddElementData(gobj, 0xC5);
        d->jobj[0] = GObj_GetJObjAtIndex(gobj, 2);
        d->jobj[1] = GObj_GetJObjAtIndex(gobj, 3);
        d->jobj[2] = GObj_GetJObjAtIndex(gobj, 4);
        d->jobj[3] = GObj_GetJObjAtIndex(gobj, 5);
        d->jobj[4] = GObj_GetJObjAtIndex(gobj, 6);
        d->jobj[5] = GObj_GetJObjAtIndex(gobj, 7);
        d->jobj[6] = GObj_GetJObjAtIndex(gobj, 8);
        d->jobj[7] = GObj_GetJObjAtIndex(gobj, 9);
        d->jobj[8] = GObj_GetJObjAtIndex(gobj, 0xA);
        d->jobj[9] = GObj_GetJObjAtIndex(gobj, 0xB);
        d->var_new_record_jobj = GObj_GetJObjAtIndex(gobj, 1);
        if (d->var_new_record_jobj != NULL && d->var_new_record_jobj->aobj != NULL) {
            HSD_ForeachAnim(d->var_new_record_jobj, 6, 0xFFFF, HSD_AObjSetRate, 1, 1.0);
            HSD_ForeachAnim(d->var_new_record_jobj, 6, 0xFFFF, HSD_AObjSetFlags, 3, 0x20000000);
        }
        HSD_GObj_SetupProc(gobj, mnBestrapNumThink, 1);
        slot->gobj[i] = gobj;
    }
}

void mnBestrapNumDestroy(void) {
    s32 i;
    MnGlobal* w = mnGetGlobal();
    MnSceneSet18* s = &w->sboard.num;
    for (i = 0; i < 18; i++) {
        if (s->gobj[i] != NULL) {
            HSD_GObjFree(s->gobj[i]);
            s->gobj[i] = NULL;
        }
    }
}

void mnBestrapNumSetVisible(u8 i, u8 mask, s32 show)
{
    if (mask & 2) {
        MnGlobal* p = mnGetGlobal();
        HSD_GObj* g = p->sboard.num.gobj[i];
        if (show) {
            mnShowElement(g);
        } else {
            mnHideElement(g);
        }
    }
    if (mask & 1) {
        MnGlobal* p = mnGetGlobal();
        s32 k = i + 9;
        HSD_GObj* g = p->sboard.num.gobj[k];
        if (show) {
            mnShowElement(g);
        } else {
            mnHideElement(g);
        }
    }
}

/* GmRecordDate: the record date (gmglobal.h), copied out of the time / stadium records by SboardAirRide_UpdateRecords */

static void mnBestrapNumSetPanelDate(HSD_GObj* gobj, GmRecordDate* n) {
    MnSboardNumPanel* w;
    s32 hi;
    s32 lo;
    s32 v;
    s32 i;

    (void*)mnGetGlobal();
    w = gobj->user_data;
    if (n->year != 0) {
        hi = n->mon / 10;
        lo = n->mon % 10;
        if (hi != 0) {
            HSD_JObjClearFlags(w->jobj[0], 0x10);
            HSD_JObjReqAnimAll(w->jobj[0], hi);
        } else {
            HSD_JObjSetFlags(w->jobj[0], 0x10);
        }
        HSD_JObjReqAnimAll(w->jobj[1], lo);

        hi = (n->mday / 10) % 10;
        lo = n->mday % 10;
        if (hi != 0) {
            HSD_JObjClearFlags(w->jobj[2], 0x10);
            HSD_JObjReqAnimAll(w->jobj[2], hi);
        } else {
            HSD_JObjSetFlags(w->jobj[2], 0x10);
        }
        HSD_JObjReqAnimAll(w->jobj[3], lo);

        v = n->year;
        HSD_JObjReqAnimAll(w->jobj[4], (v / 10) % 10);
        HSD_JObjReqAnimAll(w->jobj[5], v % 10);

        hi = (n->hour / 10) % 10;
        lo = n->hour % 10;
        if (hi != 0) {
            HSD_JObjClearFlags(w->jobj[6], 0x10);
            HSD_JObjReqAnimAll(w->jobj[6], hi);
        } else {
            HSD_JObjSetFlags(w->jobj[6], 0x10);
        }
        HSD_JObjReqAnimAll(w->jobj[7], lo);

        v = n->min;
        HSD_JObjReqAnimAll(w->jobj[8], (v / 10) % 10);
        HSD_JObjReqAnimAll(w->jobj[9], v % 10);
    } else {
        for (i = 0; i < 10; i++) {
            HSD_JObjClearFlags(w->jobj[i], 0x10);
            HSD_JObjReqAnimAll(w->jobj[i], 10.0f);
        }
    }
    HSD_JObjAnimAll(gobj->hsd_obj);
}

static inline void set(s32 i, GmRecordDate* v) {
    GmRecordDate tmp;
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->sboard.num.gobj[i];
    tmp = *v;
    mnBestrapNumSetPanelDate(g, &tmp);
}

void mnBestrapNumSetDate(u8 i, u8 flags, GmRecordDate* v) {
    if (flags & 2) {
        set(i, v);
    }
    if (flags & 1) {
        set(i + 9, v);
    }
}

static inline HSD_GObj* mnBestrapNumGetGObj(u8 i, u8 kind) {
    MnSceneSet18* s = &mnGetGlobal()->sboard.num;
    s32 idx;
    if (kind != 2 && kind != 1) {
        OSReport("mnBestrapNumGetGObj(): Left? or Right?\n");
        return NULL;
    }
    idx = i;
    if (kind & 1) {
        idx += 9;
    }
    return s->gobj[idx];
}

void mnBestrapNumSetNewRecord(u8 i, u8 kind, s32 on) {
    MnSboardNumPanel* w = mnBestrapNumGetGObj(i, kind)->user_data;
    if (on) {
        HSD_JObjClearFlags(w->var_new_record_jobj, 0x10);
    } else {
        HSD_JObjSetFlags(w->var_new_record_jobj, 0x10);
    }
}
