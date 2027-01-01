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
#include "game/mnmenu.h"
#include "game/lbarchive.h"

void mnSkipResultRank4Intro(s8 i) {
    MnPlySceneSet* s = &mnGetGlobal()->result.rank4;
    HSD_GObj* g = s->gobj[i];
    if (g != NULL) {
        JObj_AddAnimSetFrameAndRate(g->hsd_obj, ((MnResultRank4Panel*) g->user_data)->rank * 2 + 1, *s->scene_models, 0.0f, 0.0f);
    }
}

void mnSetResultRank4Rank(s8 i, s8 rank) {
    MnGlobal* m = mnGetGlobal();
    HSD_GObj* g = m->result.rank4.gobj[i];
    if (g != NULL) {
        ((MnResultRank4Panel*) g->user_data)->rank = rank;
    }
}

void mnOpenResultRank4(s8 i) {
    MnPlySceneSet* s = &mnGetGlobal()->result.rank4;
    HSD_GObj* g = s->gobj[i];
    if (g != NULL) {
        JObj_AddAnimSetFrameAndRate(g->hsd_obj, ((MnResultRank4Panel*) g->user_data)->rank * 2, *s->scene_models, 0.0f, 1.0f);
    }
}

void mnCloseResultRank4(s8 i) {
    MnPlySceneSet* s = &mnGetGlobal()->result.rank4;
    HSD_GObj* g = s->gobj[i];
    if (g != NULL) {
        JObj_AddAnimSetFrameAndRate(g->hsd_obj, ((MnResultRank4Panel*) g->user_data)->rank * 2 + 1, *s->scene_models, 0.0f, 1.0f);
    }
}

static void mnResultRank4Think(HSD_GObj* g) {
    HSD_JObj* jobj = g->hsd_obj;
    MnResultRank4Panel* d = g->user_data;
    Vec3 pos;
    HSD_JObjAnimAll(jobj);
    mnGetResultPos4Pos(d->slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
}

void mnLoadResultRank4SceneModels(void) {
    MnGlobal* d;
    d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResult4Archive(), &d->result.rank4, "ScMenResultRank4_scene_models", 0);
}

void mnCreateResultRank4(s8 idx)
{
    HSD_GObj* g;
    MnPlySceneSet* m;
    HSD_JObj* jobj;
    u8* d;
    Vec3 pos;

    m = &mnGetGlobal()->result.rank4;
    if (idx < 2) {
        HSD_GObj* t = mnCreateGObj((*m->scene_models)->joint, 2, 0x1E);
        g = t;
    } else {
        HSD_GObj* t = mnCreateGObj((*m->scene_models)->joint, 1, 0x1E);
        g = t;
    }
    jobj = g->hsd_obj;
    HSD_GObj_SetupProc(g, mnResultRank4Think, 1);
    mnAddAnim(jobj, *m->scene_models, 0.0f, 0.0f);
    d = mnAddElementData(g, 0x84);
    d[0xC] = idx;
    d[0xD] = 0;
    mnGetResultPos4Pos(idx, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    m->gobj[idx] = g;
}

static inline void destroy(s8 i) {
    MnGlobal* m = mnGetGlobal();
    HSD_GObj** g = m->result.rank4.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroyResultRank4(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        destroy(i);
    }
}
