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
#include "game/lbarchive.h"
#include "game/mnmenu.h"
#include "game/mnpanel.h"

void mnSkipResultRetireCtIntro(s8 i) {
    MnGlobal* m = mnGetGlobal();
    HSD_GObj* g = m->resultct.retire.gobj[i];
    if (g != NULL) {
        JObj_SetFrameAndRate(g->hsd_obj, 0x32, 0.0f);
    }
}

void mnShowResultRetireCt(s8 i) {
    MnPlySceneSet* s = &mnGetGlobal()->resultct.retire;
    HSD_GObj* g = s->gobj[i];
    if (g != NULL) {
        mnAddAnim(g->hsd_obj, *s->scene_models, 5.0f, 1.0f);
        mnShowElement(g);
    }
}

void mnHideResultRetireCt(s8 i) {
    MnGlobal* t = mnGetGlobal();
    if (t->resultct.retire.gobj[i] != NULL) {
        mnHideElement(t->resultct.retire.gobj[i]);
    }
}

void mnResultRetireCtThink(HSD_GObj* g) {
    HSD_JObj* jobj = g->hsd_obj;
    MnResultCtRetirePanel* work = g->user_data;
    Vec3 v;

    HSD_JObjAnimAll(jobj);
    if (work->mode <= 1) {
        mnGetResultPosCtLabelPos(0, &v);
    } else {
        mnGetResultPosCtPos(work->player, &v);
    }
    HSD_JObjSetTranslate(jobj, &v);
}

void mnLoadResultRetireCtSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResultCtArchive(), &d->resultct.retire, "ScMenResultRetireCt_scene_models", 0);
}

void mnCreateResultRetireCt(s8 player, s8 mode) {
    MnGlobal* d = mnGetGlobal();
    void** arr = (void**)(&d->resultct.retire);
    void** slot = arr + player;
    HSD_GObj* g;
    HSD_JObj* jobj;
    MnResultCtRetirePanel* e;
    Vec3 v;

    if (slot[1] != NULL) {
        HSD_GObjFree(slot[1]);
        slot[1] = NULL;
    }
    g = mnCreateGObj((HSD_Joint*)(*(void**)*(void**)arr[0]), 2, 0x1E);
    jobj = g->hsd_obj;
    HSD_GObj_SetupProc(g, mnResultRetireCtThink, 1);
    mnAddAnim(jobj, *(void**)arr[0], 0.0f,
                0.0f);
    e = mnAddElementData(g, 0x9A);
    e->player = player;
    e->mode = mode;
    if (mode <= 1) {
        mnGetResultPosCtLabelPos(0, &v);
    } else {
        mnGetResultPosCtPos(player, &v);
    }
    HSD_JObjSetTranslate(jobj, &v);
    slot[1] = g;
    mnHideElement(g);
}

static inline void destroy(s8 i) {
    MnGlobal* m = mnGetGlobal();
    HSD_GObj** g = m->resultct.retire.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroyResultRetireCt(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        destroy(i);
    }
}
