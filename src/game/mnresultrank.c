#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

void mnSetResultRankRank(s8 rank) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->result.rank.gobj[0];
    if (gobj != NULL) {
        ((MnResultRankPanel*)gobj->user_data)->rank = rank;
    }
}

void mnSkipResultRankIntro(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->result.rank.gobj[0];
    if (gobj != NULL) {
        JObj_AddAnimSetFrameAndRate(gobj->hsd_obj, ((MnResultRankPanel*)gobj->user_data)->rank * 2 + 1, *d->result.rank.scene_models, 0.0f, 0.0f);
    }
}

void mnOpenResultRank(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->result.rank.gobj[0];
    if (gobj != NULL) {
        JObj_AddAnimSetFrameAndRate(gobj->hsd_obj, ((MnResultRankPanel*)gobj->user_data)->rank * 2, *d->result.rank.scene_models, 0.0f, 1.0f);
    }
}

void mnCloseResultRank(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->result.rank.gobj[0];
    if (gobj != NULL) {
        JObj_AddAnimSetFrameAndRate(gobj->hsd_obj, ((MnResultRankPanel*)gobj->user_data)->rank * 2 + 1, *d->result.rank.scene_models, 0.0f, 1.0f);
    }
}

static void mnResultRankThink(HSD_GObj* gobj) {
    HSD_JObjAnimAll(gobj->hsd_obj);
}

void mnLoadResultRankSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResultArchive(), &d->result.rank, "ScMenResultRank_scene_models", 0);
}

void mnCreateResultRank(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnResultRankPanel* u;
    gobj = mnCreateGObj((*d->result.rank.scene_models)->joint, 4, 0);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnResultRankThink, 1);
    mnAddAnim(jobj, *d->result.rank.scene_models, 0.0f, 0.0f);
    u = mnAddElementData(gobj, 0x6C);
    u->rank = 0;
    d->result.rank.gobj[0] = gobj;
}

void mnDestroyResultRank(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->result.rank.gobj[0] != NULL) {
        HSD_GObjFree(d->result.rank.gobj[0]);
        d->result.rank.gobj[0] = NULL;
    }
}
