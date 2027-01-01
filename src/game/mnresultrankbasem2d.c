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
#include "game/mnpanel.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

void mnShowResultRankbasem2d(s8 i) {
    MnPlySceneSet* s = &mnGetGlobal()->resultm2d.rankbase;
    HSD_GObj* g = s->gobj[i];
    if (g != NULL) {
        mnAddAnim(g->hsd_obj, *s->scene_models, 0.0f, 1.0f);
        mnShowElement(g);
    }
}

void mnSkipResultRankbasem2dIntro(s8 i) {
    MnGlobal* t = mnGetGlobal();
    HSD_GObj* g = t->resultm2d.rankbase.gobj[i];
    if (g != NULL) {
        JObj_SetFrameAndRate(g->hsd_obj, 0xF, 0.0f);
        mnShowElement(g);
    }
}

void mnHideResultRankbasem2d(s8 i) {
    MnGlobal* t = mnGetGlobal();
    if (t->resultm2d.rankbase.gobj[i] != NULL) {
        mnHideElement(t->resultm2d.rankbase.gobj[i]);
    }
}

static void mnResultRankbasem2dThink(HSD_GObj* gobj) {
    HSD_JObj* jobj = gobj->hsd_obj;
    MnResultM2dRankbasePanel* w = gobj->user_data;
    Vec3 pos;
    HSD_JObjAnimAll(jobj);
    mnGetResultPosm2dPos(w->slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
}

void mnLoadResultRankbasem2dSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResultm2dArchive(), &d->resultm2d.rankbase, "ScMenResultRankbasem2d_scene_models", 0);
}

void mnCreateResultRankbasem2d(s8 slot) {
    MnPlySceneSet* s = &mnGetGlobal()->resultm2d.rankbase;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnResultM2dRankbasePanel* w;
    Vec3 pos;

    gobj = mnCreateGObj((*s->scene_models)->joint, 2, 0);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnResultRankbasem2dThink, 1);
    mnAddAnim(jobj, *s->scene_models, 0.0f, 0.0f);
    w = mnAddElementData(gobj, 0x9F);
    w->slot = slot;
    mnGetResultPosm2dPos(slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    s->gobj[slot] = gobj;
    mnHideElement(gobj);
}

static inline void clear(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->resultm2d.rankbase.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}
void mnDestroyResultRankbasem2d(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        clear(i);
    }
}
