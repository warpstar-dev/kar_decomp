#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnlib.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/mnmenu.h"
#include "game/lbarchive.h"

/* Result-screen winner panels (mnGetGlobal()->resultct.winner, one per player) */

void mnSkipResultWinnerCtIntro(s8 i) {
    MnGlobal* m = mnGetGlobal();
    HSD_GObj* g = m->resultct.winner.gobj[i];
    if (g != NULL) {
        MnResultCtWinnerPanel* s = g->user_data;
        HSD_JObj* o = g->hsd_obj;
        if (s->timer > 0) {
            s->timer = 0;
            JObj_SetFrameAndRate(o, 0x46, 1.0f);
        }
    }
}

static void mnResultWinnerCtThink(HSD_GObj* gobj) {
    HSD_JObj* jobj = gobj->hsd_obj;
    MnResultCtWinnerPanel* w = gobj->user_data;
    Vec3 pos;
    HSD_JObjAnimAll(jobj);
    if (w->mode <= 1) {
        mnGetResultPosCtLabelPos(0, &pos);
    } else {
        mnGetResultPosCtPos(w->player, &pos);
    }
    HSD_JObjSetTranslate(jobj, &pos);
    if (w->timer > 0) {
        w->timer--;
    }
}

void mnLoadResultWinnerCtSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResultCtArchive(), &d->resultct.winner, "ScMenResultWinnerCt_scene_models", 0);
}

void mnCreateResultWinnerCt(s8 player, s8 mode) {
    MnPlySceneSet* s = &mnGetGlobal()->resultct.winner;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnResultCtWinnerPanel* w;
    Vec3 pos;

    if (s->gobj[player] != NULL) {
        HSD_GObjFree(s->gobj[player]);
        s->gobj[player] = NULL;
    }
    gobj = mnCreateGObj((*s->scene_models)->joint, 1, 0);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnResultWinnerCtThink, 1);
    mnAddAnim(jobj, *s->scene_models, 0.0f, 1.0f);
    w = mnAddElementData(gobj, 0x93);
    w->player = player;
    w->mode = mode;
    w->timer = 0x46;
    if (mode <= 1) {
        mnGetResultPosCtLabelPos(0, &pos);
    } else {
        mnGetResultPosCtPos(player, &pos);
    }
    HSD_JObjSetTranslate(jobj, &pos);
    s->gobj[player] = gobj;
}

void mnDestroyResultWinnerCt(s8 i) {
    MnGlobal* t = mnGetGlobal();
    HSD_GObj** g = t->resultct.winner.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroyAllResultWinnerCt(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        mnDestroyResultWinnerCt(i);
    }
}
