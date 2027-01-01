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

void mnShowResultRankm2d(s8 i) {
    MnPlySceneSet* s = &mnGetGlobal()->resultm2d.rank;
    HSD_GObj* g = s->gobj[i];
    if (g != NULL) {
        JObj_AddAnimSetFrameAndRate(g->hsd_obj, ((MnResultM2dRankPanel*)g->user_data)->rank, *s->scene_models, 0.0f, 1.0f);
        mnShowElement(g);
    }
}

void mnSkipResultRankm2dIntro(s8 i) {
    MnGlobal* t = mnGetGlobal();
    HSD_GObj* g = t->resultm2d.rank.gobj[i];
    if (g != NULL) {
        JObj_SetFrameAndRate(g->hsd_obj, 0x13, 0.0f);
        mnShowElement(g);
    }
}

void mnHideResultRankm2d(s8 i) {
    MnGlobal* t = mnGetGlobal();
    if (t->resultm2d.rank.gobj[i] != NULL) {
        mnHideElement(t->resultm2d.rank.gobj[i]);
    }
}

static void mnResultRankm2dThink(HSD_GObj* gobj) {
    HSD_JObj* jobj = gobj->hsd_obj;
    MnResultM2dRankPanel* w = gobj->user_data;
    Vec3 pos;
    HSD_JObjAnimAll(jobj);
    mnGetResultPosm2dPos(w->slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
}

void mnLoadResultRankm2dSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResultm2dArchive(), &d->resultm2d.rank, "ScMenResultRankm2d_scene_models", 0);
}

void mnCreateResultRankm2d(s8 slot, s8 rank) {
    MnPlySceneSet* s = &mnGetGlobal()->resultm2d.rank;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnResultM2dRankPanel* w;
    Vec3 pos;

    gobj = mnCreateGObj((*s->scene_models)->joint, 2, 0);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnResultRankm2dThink, 1);
    JObj_AddAnimSetFrameAndRate(jobj, rank, *s->scene_models, 0.0f, 0.0f);
    w = mnAddElementData(gobj, 0xA0);
    w->slot = slot;
    w->rank = rank;
    mnGetResultPosm2dPos(slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    s->gobj[slot] = gobj;
    mnHideElement(gobj);
}

static inline void clear(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->resultm2d.rank.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}
void mnDestroyResultRankm2d(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        clear(i);
    }
}
