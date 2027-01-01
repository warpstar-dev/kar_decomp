#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnpanel.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

void mnSetResultRank2Rank(s8 i, s8 rank) {
    MnGlobal* m = mnGetGlobal();
    HSD_GObj* g = m->result.rank2.gobj[i];
    if (g != NULL) {
        ((MnResultRank2Panel*)g->user_data)->rank = rank;
    }
}

void mnSkipResultRank2Intro(s8 i) {
    MnSceneSet2* s = &mnGetGlobal()->result.rank2;
    HSD_GObj* g = s->gobj[i];
    if (g != NULL) {
        MnResultRank2Panel* w = g->user_data;
        JObj_AddAnimSetFrameAndRate(g->hsd_obj, w->rank * 2 + 1, *s->scene_models, 0.0f, 0.0f);
    }
}

void mnOpenResultRank2(s8 i) {
    MnSceneSet2* s = &mnGetGlobal()->result.rank2;
    HSD_GObj* g = s->gobj[i];
    if (g != NULL) {
        MnResultRank2Panel* w = g->user_data;
        JObj_AddAnimSetFrameAndRate(g->hsd_obj, w->rank * 2, *s->scene_models, 0.0f, 1.0f);
    }
}

void mnCloseResultRank2(s8 i) {
    MnSceneSet2* s = &mnGetGlobal()->result.rank2;
    HSD_GObj* g = s->gobj[i];
    if (g != NULL) {
        MnResultRank2Panel* w = g->user_data;
        JObj_AddAnimSetFrameAndRate(g->hsd_obj, w->rank * 2 + 1, *s->scene_models, 0.0f, 1.0f);
    }
}

static void mnResultRank2Think(HSD_GObj* gobj) {
    HSD_JObj* jobj;
    MnResultRank2Panel* w;
    Vec3 pos;
    jobj = gobj->hsd_obj;
    w = gobj->user_data;
    HSD_JObjAnimAll(jobj);
    mnGetResultPos2Pos(w->slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
}

void mnLoadResultRank2SceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResult2Archive(), &d->result.rank2, "ScMenResultRank2_scene_models", 0);
}

void mnCreateResultRank2(s8 slot) {
    MnSceneSet2* s = &mnGetGlobal()->result.rank2;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnResultRank2Panel* w;
    Vec3 pos;

    gobj = mnCreateGObj((*s->scene_models)->joint, 4, 0);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnResultRank2Think, 1);
    mnAddAnim(jobj, *s->scene_models, 0.0f, 0.0f);
    w = mnAddElementData(gobj, 0x77);
    w->slot = slot;
    w->rank = 0;
    mnGetResultPos2Pos(slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    s->gobj[slot] = gobj;
}

static inline void del(s8 i) {
    MnGlobal* s = mnGetGlobal();
    HSD_GObj** g = s->result.rank2.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}
void mnDestroyResultRank2(void) {
    s32 i;
    for (i = 0; i < 2; i++) {
        del(i);
    }
}
