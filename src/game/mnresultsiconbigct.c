#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/mnglobal.h"
#include "game/mnmenu.h"
#include "game/lbarchive.h"
#include "game/mnpanel.h"

void mnShowResultSiconbigCt(s8 i) {
    MnGlobal* t = mnGetGlobal();
    if (t->resultct.siconbig.gobj[i] != NULL) {
        mnShowElement(t->resultct.siconbig.gobj[i]);
    }
}

void mnHideResultSiconbigCt(s8 i) {
    MnGlobal* t = mnGetGlobal();
    if (t->resultct.siconbig.gobj[i] != NULL) {
        mnHideElement(t->resultct.siconbig.gobj[i]);
    }
}

void mnResultSiconbigCtThink(HSD_GObj* g) {
    HSD_JObj* jobj = g->hsd_obj;
    MnResultCtSiconbigPanel* work = g->user_data;
    Vec3 a;
    Vec3 b;

    HSD_JObjAnimAll(jobj);
    if (work->mode <= 1) {
        mnGetResultBoardCtSiconbigPos(&a);
        mnGetResultBoardCtSiconbigScale(&b);
    } else if (work->mode == 2) {
        mnGetResultBoard2CtSiconbigPos(work->idx, &a);
        mnGetResultBoard2CtSiconbigScale(work->idx, &b);
    } else {
        mnGetResultBoard4CtSiconbigPos(work->idx, &a);
        mnGetResultBoard4CtSiconbigScale(work->idx, &b);
    }
    HSD_JObjSetTranslate(jobj, &a);
    HSD_JObjSetScale(jobj, &b);
}

void mnLoadResultSiconbigCtSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResultCtArchive(), &d->resultct.siconbig, "ScMenResultSiconbigCt_scene_models", 0);
}

void mnCreateResultSiconbigCt(s8 idx, s8 mode, s8 icon, s8 color)
{
    MnGlobal* data;
    MnSceneSet4* set;
    HSD_GObj* g;
    HSD_JObj* jobj;
    MnResultCtSiconbigPanel* o;
    Vec3 t;
    Vec3 s;
    s8 v;

    data = mnGetGlobal();
    set = &data->resultct.siconbig;
    if (icon == -1) {
        return;
    }
    g = mnCreateGObj((*set->scene_models)->joint, 2, 0);
    jobj = g->hsd_obj;
    HSD_GObj_SetupProc(g, mnResultSiconbigCtThink, 1);
    if (icon == 0x12) {
        v = color + 0x14;
    } else if (icon == 0x13) {
        v = color + 0x1E;
    } else {
        v = icon;
    }
    mnAddAnim(jobj, *set->scene_models, (f32)v, 0.0f);
    o = mnAddElementData(g, 0xBF);
    o->idx = idx;
    o->mode = mode;
    o->icon = icon;
    o->color = color;
    mnHideElement(g);
    if (mode <= 1) {
        mnGetResultBoardCtSiconbigPos(&t);
        mnGetResultBoardCtSiconbigScale(&s);
    } else if (mode == 2) {
        mnGetResultBoard2CtSiconbigPos(idx, &t);
        mnGetResultBoard2CtSiconbigScale(idx, &s);
    } else {
        mnGetResultBoard4CtSiconbigPos(idx, &t);
        mnGetResultBoard4CtSiconbigScale(idx, &s);
    }
    HSD_JObjSetTranslate(jobj, &t);
    HSD_JObjSetScale(jobj, &s);
    set->gobj[o->idx] = g;
}

static inline void destroy(s8 i) {
    MnGlobal* m = mnGetGlobal();
    HSD_GObj** g = m->resultct.siconbig.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroyResultSiconbigCt(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        destroy(i);
    }
}
