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
#include "game/iflib.h"
#include "game/gmracecommon.h"

void ifShowReadyGo(s32 i) {
    IfWork* w = ifGetWork();
    if (w->readygo.gobj[i] != NULL) {
        ifSetVisible(w->readygo.gobj[i]);
    }
}

void ifHideReadyGo(s32 i) {
    IfWork* w = ifGetWork();
    if (w->readygo.gobj[i] != NULL) {
        ifSetHidden(w->readygo.gobj[i]);
    }
}

void ifReadyGoThink(HSD_GObj* gobj) {
    HSD_JObj* jobj;
    IfData* d;

    ifGetWork();
    jobj = gobj->hsd_obj;
    d = gobj->user_data;
    HSD_JObjAnimAll(jobj);
    if (d->u.readygo.kind == 0 && JObj_IsAnimPlaying(jobj) == 0) {
        ifDestroyReadyGo(d->view_player);
    }
}

void ifInitReadyGo(void) {
    IfPlySceneSet3* s = &ifGetWork()->readygo;
    struct HSD_Archive** arch = ifGetCommonArchive();
    lbArchive_LoadSections(*arch, &s->scene_models[0], "ScInfReadygo_scene_models", 0);
    lbArchive_LoadSections(*arch, &s->scene_models[1], "ScInfTimeup_scene_models", 0);
    lbArchive_LoadSections(*arch, &s->scene_models[2], "ScInfFinish_scene_models", 0);
}

void ifCreateReadyGoElement(s32 player, s32 idx, s32 kind) {
    IfPlySceneSet3* s;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    IfData* d;
    Vec3 scale;
    f32 rate;

    s = &ifGetWork()->readygo;
    gobj = (void*)GObj_Create(0x1B, 0x1B, 0);
    jobj = HSD_JObjLoadJoint((*s->scene_models[kind])->joint);
    GObj_AddObject(gobj, HSD_GObj_JObjKind, jobj);
    GObj_SetupGXLink(gobj, ifRenderIfVisible, idx + 0x16, 1);
    JObj_SetAllMOBJFlags(jobj, 0x28000000);
    HSD_GObj_SetupProc(gobj, ifReadyGoThink, 0x14);
    if (kind == 0) {
        rate = gmGetDataAll()->game_params->cue_rate;
    } else {
        rate = 1.0f;
    }
    JObj_ReplaceMatAnimAll(jobj, *s->scene_models[kind], 0.0f, rate);
    d = ifAddData(gobj, 0xF, player, idx);
    d->u.readygo.kind = kind;
    HSD_JObjGetScale(jobj, &scale);
    if (gmGetPlyViewNum() == 2) {
        if (d->u.readygo.kind == 2) {
            scale.x *= 1.4f;
            scale.y *= 1.4f;
            scale.z *= 1.4f;
        } else {
            scale.x *= 1.2f;
            scale.y *= 1.2f;
            scale.z *= 1.2f;
        }
    }
    HSD_JObjSetScale(jobj, &scale);
    s->gobj[idx] = gobj;
}

void ifDestroyReadyGo(s8 i) {
    IfWork* w = (IfWork*)((void**)ifGetWork() + i);
    if (w->readygo.gobj[0] != NULL) {
        ifDestroyGObj(w->readygo.gobj[0]);
        w->readygo.gobj[0] = NULL;
    }
}

void ifDestroyAllReadyGo(void) {
    s8 i;
    ifGetWork();
    for (i = 0; i < 4; i++) {
        ifDestroyReadyGo(i);
    }
}
