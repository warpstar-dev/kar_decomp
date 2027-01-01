#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/ifwork.h"
#include "game/lbairride.h"
#include "game/lbaudio.h"
#include "game/lbarchive.h"

void ifShowWrongWay(s32 i) {
    IfWork* w = ifGetWork();
    if (w->wrongway.gobj[i] != NULL) {
        ifSetVisible(w->wrongway.gobj[i]);
    }
}

void ifHideWrongWay(s32 i) {
    IfWork* w = ifGetWork();
    if (w->wrongway.gobj[i] != NULL) {
        ifSetHidden(w->wrongway.gobj[i]);
    }
}

void ifWrongWayThink(HSD_GObj* gobj) {
    IfWork* w;
    HSD_JObj* jobj;
    IfData* d;

    w = ifGetWork();
    jobj = gobj->hsd_obj;
    d = gobj->user_data;
    HSD_JObjAnimAll(jobj);
    if (w->warningfall.gobj[d->player] != NULL) {
        ifDestroyWrongWay(d->view_player);
        return;
    }
    if (JObj_IsAnimPlaying(jobj) == 0) {
        if (d->u.wrongway.retrigger != 0) {
            d->u.wrongway.retrigger = 0;
            HSD_JObjReqAnimAll(jobj, 0.0f);
            lbaudio_PlaySFXFullVolume(SFX_info_rev_beep);
        } else {
            ifDestroyWrongWay(d->view_player);
        }
    }
}

void ifLoadWrongWaySceneModels(void) {
    IfWork* w = ifGetWork();
    lbArchive_LoadSections(*ifGetCommonArchive(), &w->wrongway, "ScInfWrongway_scene_models", 0);
}

static inline void setFlag(HSD_GObj* g) {
    if (g != NULL) {
        ((IfData*) g->user_data)->u.wrongway.retrigger = 1;
    }
}

void ifCreateWrongWay(s32 player, s32 idx) {
    IfWork* w;
    IfData* d;
    HSD_GObj** slot;
    IfPlySceneSet* s;
    HSD_GObj* gobj;
    HSD_JObj* jobj;

    w = ifGetWork();
    s = &w->wrongway;
    if (player >= 4 || idx >= 4) {
        return;
    }
    if (w->warningfall.gobj[player] != NULL) {
        return;
    }
    slot = (HSD_GObj**)s + idx;
    if (slot[1] != NULL) {
        setFlag(slot[1]);
        return;
    }
    gobj = ifCreatePlayerGObj(idx, (*s->scene_models)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, ifWrongWayThink, 0x14);
    JObj_ReplaceMatAnimAll(jobj, *s->scene_models, 0.0f, 1.0f);
    d = ifAddData(gobj, 0xD, player, idx);
    d->u.wrongway.retrigger = 0;
    slot[1] = gobj;
    lbaudio_PlaySFXFullVolume(SFX_info_rev_beep);
}

void ifDestroyWrongWay(s8 i) {
    IfWork* w = (IfWork*)((void**)ifGetWork() + i);
    if (w->wrongway.gobj[0] != NULL) {
        ifDestroyGObj(w->wrongway.gobj[0]);
        w->wrongway.gobj[0] = NULL;
    }
}

void ifDestroyAllWrongWay(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        ifDestroyWrongWay(i);
    }
}
