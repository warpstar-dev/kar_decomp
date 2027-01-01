#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnlib.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/mnmenu.h"
#include "game/lbarchive.h"

/* Result-screen rank panels (mnGetGlobal()->resultct.rank, one per player) */

void mnSkipResultRankCtIntro(s8 idx) {
    MnPlySceneSet* s = &mnGetGlobal()->resultct.rank;
    HSD_GObj* g = s->gobj[idx];
    if (g != NULL) {
        MnResultCtRankPanel* w = g->user_data;
        JObj_AddAnimSetFrameAndRate(g->hsd_obj, w->rank * 2 + 1, *s->scene_models, 0.0f, 0.0f);
    }
}

void mnOpenResultRankCt(s8 idx) {
    MnPlySceneSet* s = &mnGetGlobal()->resultct.rank;
    HSD_GObj* g = s->gobj[idx];
    if (g != NULL) {
        MnResultCtRankPanel* w = g->user_data;
        JObj_AddAnimSetFrameAndRate(g->hsd_obj, w->rank * 2, *s->scene_models, 0.0f, 1.0f);
    }
}

void mnCloseResultRankCt(s8 idx) {
    MnPlySceneSet* s = &mnGetGlobal()->resultct.rank;
    HSD_GObj* g = s->gobj[idx];
    if (g != NULL) {
        MnResultCtRankPanel* w = g->user_data;
        JObj_AddAnimSetFrameAndRate(g->hsd_obj, w->rank * 2 + 1, *s->scene_models, 0.0f, 1.0f);
    }
}

void mnResultRankCtThink(HSD_GObj* gobj) {
    HSD_JObj* jobj = gobj->hsd_obj;
    MnResultCtRankPanel* w = gobj->user_data;
    Vec3 pos;
    HSD_JObjAnimAll(jobj);
    if (w->mode <= 1) {
        mnGetResultPosCtLabelPos(1, &pos);
    } else {
        mnGetResultPosCtPos(w->player, &pos);
    }
    HSD_JObjSetTranslate(jobj, &pos);
}

void mnLoadResultRankCtSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResultCtArchive(), &d->resultct.rank, "ScMenResultRankCt_scene_models", 0);
}

void mnCreateResultRankCt(s8 player, s8 mode, s8 anim) {
    MnPlySceneSet* s = &mnGetGlobal()->resultct.rank;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnResultCtRankPanel* w;
    Vec3 pos;

    gobj = mnCreateGObj((*s->scene_models)->joint, 4, 0);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnResultRankCtThink, 1);
    mnAddAnim(jobj, *s->scene_models, 0.0f, 0.0f);
    w = mnAddElementData(gobj, 0x97);
    w->player = player;
    w->mode = mode;
    w->rank = anim;
    if (mode <= 1) {
        mnGetResultPosCtLabelPos(1, &pos);
    } else {
        mnGetResultPosCtPos(player, &pos);
    }
    HSD_JObjSetTranslate(jobj, &pos);
    s->gobj[player] = gobj;
}

/* free one rank panel; only mnDestroyResultRankCt uses it (inlined, no out-of-line copy in the binary) */
static inline void freeRank(s8 i) {
    MnGlobal* t = mnGetGlobal();
    HSD_GObj** g = t->resultct.rank.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroyResultRankCt(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        freeRank(i);
    }
}
