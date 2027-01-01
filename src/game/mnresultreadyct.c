/* Result-screen "ready" panels (mnGetGlobal()->resultct.ready, one per player) */
#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/mnlib.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnmenu.h"
#include "game/lbarchive.h"
#include "game/lbairride.h"
#include "sysdolphin/baselib/gobj.h"

void mnResultReadyCtThink(HSD_GObj* gobj) {
    MnGlobal* d = mnGetGlobal();
    MnResultCtReadyPanel* w = gobj->user_data;
    HSD_JObj* jobj = gobj->hsd_obj;
    Vec3 pos;
    HSD_JObjAnimAll(jobj);
    if (w->mode <= 1) {
        mnGetResultPosCtLabelPos(0, &pos);
    } else {
        mnGetResultPosCtPos(w->player, &pos);
    }
    HSD_JObjSetTranslate(jobj, &pos);
    if (w->in_intro == 1 && JObj_IsAnimPlaying(jobj) == 0) {
        w->in_intro = 0;
        JObj_AddAnimSetFrameAndRate(jobj, 1, *d->resultct.ready.scene_models, 0.0f, 1.0f);
        JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
    }
}

void mnLoadResultReadyCtSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResultCtArchive(), &d->resultct.ready, "ScMenResultReadyCt_scene_models", 0);
}

void mnCreateResultReadyCt(s8 player, s8 mode) {
    MnPlySceneSet* s = &mnGetGlobal()->resultct.ready;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnResultCtReadyPanel* w;
    Vec3 pos;

    if (s->gobj[player] != NULL) {
        HSD_GObjFree(s->gobj[player]);
        s->gobj[player] = NULL;
    }
    gobj = mnCreateGObj((*s->scene_models)->joint, 4, 0x50);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnResultReadyCtThink, 1);
    mnAddAnim(jobj, *s->scene_models, 0.0f, 1.0f);
    w = mnAddElementData(gobj, 0x98);
    w->in_intro = 1;
    w->player = player;
    w->mode = mode;
    if (mode <= 1) {
        mnGetResultPosCtLabelPos(0, &pos);
    } else {
        mnGetResultPosCtPos(player, &pos);
    }
    HSD_JObjSetTranslate(jobj, &pos);
    s->gobj[player] = gobj;
}

void mnDestroyResultReadyCt(s8 i) {
    MnGlobal* t = mnGetGlobal();
    HSD_GObj** g = t->resultct.ready.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroyAllResultReadyCt(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        mnDestroyResultReadyCt(i);
    }
}
