#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnpanel.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"
#include "game/mnlib.h"
#include "game/lbairride.h"

void mnSelectSelruleFrame2(s8 i) {
    MnSceneSet2* arr = &mnGetGlobal()->selrule.frame2;
    HSD_GObj* g = arr->gobj[i];
    if (g != NULL) {
        MnSelruleFrame2Panel* m = g->user_data;
        m->selected = 1;
        JObj_AddAnimSetFrameAndRate(g->hsd_obj, m->selected, *arr->scene_models, 0.0f, 1.0f);
    }
}

void mnDeselectSelruleFrame2(s8 i) {
    MnSceneSet2* arr = &mnGetGlobal()->selrule.frame2;
    HSD_GObj* g = arr->gobj[i];
    if (g != NULL) {
        MnSelruleFrame2Panel* m = g->user_data;
        m->selected = 0;
        JObj_AddAnimSetFrameAndRate(g->hsd_obj, m->selected, *arr->scene_models, 0.0f, 1.0f);
    }
}

static void mnSelruleFrame2Think(HSD_GObj* gobj) {
    MnSelruleFrame2Panel* m = gobj->user_data;
    HSD_JObj* jobj = gobj->hsd_obj;
    Vec3 v;
    HSD_JObjAnimAll(jobj);
    mnGetSelruleFposPos(m->row, m->col, &v);
    HSD_JObjSetTranslate(jobj, &v);
}

void mnLoadSelruleFrame2SceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelruleArchive(), &d->selrule.frame2, "ScMenSelruleFrame2_scene_models", 0);
}

void mnCreateSelruleFrame2(s8 row, s8 col) {
    MnSceneSet2* arr = &mnGetGlobal()->selrule.frame2;
    HSD_GObj* g;
    HSD_JObj* j;
    MnSelruleFrame2Panel* m;
    Vec3 v;

    g = mnCreateElementGObj((*arr->scene_models)->joint);
    j = g->hsd_obj;
    HSD_GObj_SetupProc(g, mnSelruleFrame2Think, 1);
    m = mnAddElementData(g, 0xa6);
    m->row = row;
    m->col = col;
    m->selected = 0;
    JObj_AddAnimSetFrameAndRate(j, m->selected, *arr->scene_models, 0.0f, 1.0f);
    mnGetSelruleFposPos(row, col, &v);
    HSD_JObjSetTranslate(j, &v);
    arr->gobj[row] = g;
}

static inline void del(s8 i) {
    MnGlobal* s = mnGetGlobal();
    HSD_GObj** g = s->selrule.frame2.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}
void mnDestroySelruleFrame2(void) {
    s32 i;
    for (i = 0; i < 2; i++) {
        del(i);
    }
}
