#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnlib.h"
#include "game/mnglobal.h"
#include "game/lbairride.h"
#include "game/mnpanel.h"
#include "game/mnmenu.h"
#include "game/lbarchive.h"

void mnSkipResultNaCtIntro(s8 i) {
    MnGlobal* m = mnGetGlobal();
    HSD_GObj* g = m->resultct.na.gobj[i];
    if (g != NULL) {
        JObj_SetFrameAndRate(g->hsd_obj, 0x1E, 0.0f);
    }
}

void mnShowResultNaCt(s8 i) {
    MnPlySceneSet* s = &mnGetGlobal()->resultct.na;
    HSD_GObj* g = s->gobj[i];
    if (g != NULL) {
        mnAddAnim(g->hsd_obj, *s->scene_models, 5.0f, 1.0f);
        mnShowElement(g);
    }
}

static void mnResultNaCtThink(HSD_GObj* gobj) {
    HSD_JObj* jobj = gobj->hsd_obj;
    MnResultCtNaPanel* w = gobj->user_data;
    Vec3 pos;
    HSD_JObjAnimAll(jobj);
    mnGetResultPosCtPos(w->player, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
}

void mnLoadResultNaCtSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResultCtArchive(), &d->resultct.na, "ScMenResultNaCt_scene_models", 0);
}

void mnCreateResultNaCt(s8 a) {
    MnGlobal* d = mnGetGlobal();
    void** arr = (void**)(&d->resultct.na);
    void** slot = arr + a;
    HSD_GObj* g;
    HSD_JObj* jobj;
    u8* e;
    Vec3 v;

    if (slot[1] != NULL) {
        HSD_GObjFree(slot[1]);
        slot[1] = NULL;
    }
    g = mnCreateGObj((HSD_Joint*)(*(void**)*(void**)arr[0]), 2, 0x1E);
    jobj = g->hsd_obj;
    HSD_GObj_SetupProc(g, mnResultNaCtThink, 1);
    mnAddAnim(jobj, *(void**)arr[0], 0.0f,
                1.0f);
    e = mnAddElementData(g, 0x99);
    e[0xC] = a;
    mnGetResultPosCtPos(a, &v);
    HSD_JObjSetTranslate(jobj, &v);
    slot[1] = g;
    mnHideElement(g);
}

static inline void destroy(s8 i) {
    MnGlobal* m = mnGetGlobal();
    HSD_GObj** g = m->resultct.na.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroyResultNaCt(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        destroy(i);
    }
}
