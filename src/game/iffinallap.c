#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/ifwork.h"
#include "game/lbairride.h"
#include "game/lbarchive.h"
#include "game/plclearchecker.h"

void ifShowFinalLap(s32 i) {
    IfWork* w = ifGetWork();
    if (w->finallap.gobj[i] != NULL) {
        ifSetVisible(w->finallap.gobj[i]);
    }
}

void ifHideFinalLap(s32 i) {
    IfWork* w = ifGetWork();
    if (w->finallap.gobj[i] != NULL) {
        ifSetHidden(w->finallap.gobj[i]);
    }
}

void ifFinalLapThink(HSD_GObj* gobj) {
    HSD_JObj* jobj;
    ifGetWork();
    jobj = gobj->hsd_obj;
    HSD_JObjAnimAll(jobj);
    if (lbIsMatAnimPlaying(jobj) == 0) {
        ifDestroyAllFinalLap();
    }
}

void ifLoadFinalLapSceneModels(void) {
    IfWork* w = ifGetWork();
    lbArchive_LoadSections(*ifGetCommonArchive(), &w->finallap, "ScInfFinallap_scene_models", 0);
}

void ifCreateFinalLap(s32 player, s32 idx) {
    IfPlySceneSet* s;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    Vec3 scale;

    s = &ifGetWork()->finallap;
    if (player >= 4 || idx >= 4) {
        return;
    }
    gobj = ifCreatePlayerGObj(idx, (*s->scene_models)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, ifFinalLapThink, 0x14);
    JObj_ReplaceMatAnimAll(jobj, *s->scene_models, 0.0f, 1.0f);
    ifAddData(gobj, 0x11, player, idx);
    HSD_JObjGetScale(jobj, &scale);
    if (gmGetPlyViewNum() == 2) {
        scale.x *= 1.8f;
        scale.y *= 1.8f;
        scale.z *= 1.8f;
    } else if (gmGetPlyViewNum() >= 3) {
        scale.x *= 1.6f;
        scale.y *= 1.6f;
        scale.z *= 1.6f;
    }
    HSD_JObjSetScale(jobj, &scale);
    s->gobj[idx] = gobj;
}

static inline void release(s32 i) {
    IfWork* w = (IfWork*)((void**)ifGetWork() + i);
    if (w->finallap.gobj[0] != NULL) {
        ifDestroyGObj(w->finallap.gobj[0]);
        w->finallap.gobj[0] = NULL;
    }
}

void ifDestroyAllFinalLap(void) {
    s32 i;
    ifGetWork();
    for (i = 0; i < 4; i++) {
        release(i);
    }
}
