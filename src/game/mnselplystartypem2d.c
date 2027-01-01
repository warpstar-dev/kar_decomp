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
#include "game/lbairride.h"

void mnStartSelplyStartypem2d(s8 i, s8 machine) {
    MnPlySceneSet* s = &mnGetGlobal()->selplym2d.startype;
    HSD_GObj* gobj = s->gobj[i];
    if (gobj != NULL) {
        HSD_JObj* jobj = gobj->hsd_obj;
        ((MnSelplyM2dStartypePanel*) gobj->user_data)->machine = machine;
        if (machine >= 0) {
            JObj_AddAnimSetFrameAndRate(jobj, machine, *s->scene_models, 0.0f, 1.0f);
        }
    }
}

void mnSkipSelplyStartypem2d(s8 i, s8 machine) {
    MnPlySceneSet* s = &mnGetGlobal()->selplym2d.startype;
    HSD_GObj* gobj = s->gobj[i];
    if (gobj != NULL) {
        HSD_JObj* jobj = gobj->hsd_obj;
        ((MnSelplyM2dStartypePanel*) gobj->user_data)->machine = machine;
        if (machine >= 0) {
            JObj_AddAnimSetFrameAndRate(jobj, machine, *s->scene_models, 49.0f, 0.0f);
        }
    }
}

void mnSetSelplyStartypem2dKind(s8 i, s8 pkind) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj;
    d = (MnGlobal*)((u8*)d + i * 4);
    gobj = d->selplym2d.startype.gobj[0];
    if (gobj != NULL) {
        ((MnSelplyM2dStartypePanel*) gobj->user_data)->pkind = pkind;
    }
}

void mnShowSelplyStartypem2d(s8 i) {
    MnGlobal* d = mnGetGlobal();
    if (d->selplym2d.startype.gobj[i] != NULL) {
        if (((MnSelplyM2dStartypePanel*) d->selplym2d.startype.gobj[i]->user_data)->pkind <= 1) {
            mnShowElement(d->selplym2d.startype.gobj[i]);
        } else {
            mnHideElement(d->selplym2d.startype.gobj[i]);
        }
    }
}

void mnHideSelplyStartypem2d(s8 i) {
    MnGlobal* d = mnGetGlobal();
    if (d->selplym2d.startype.gobj[i] != NULL) {
        mnHideElement(d->selplym2d.startype.gobj[i]);
    }
}

static void mnSelplyStartypem2dThink(HSD_GObj* gobj) {
    HSD_JObj* jobj;
    Vec3 pos;

    (void*)mnGetGlobal();
    jobj = gobj->hsd_obj;
    mnGetSelplyPosm2dPos(((MnSelplyM2dStartypePanel*) gobj->user_data)->slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    HSD_JObjAnimAll(jobj);
}

void mnLoadSelplyStartypem2dSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplym2dArchive(), &d->selplym2d.startype, "ScMenSelplyStartypem2d_scene_models", 0);
}

void mnCreateSelplyStartypem2d(s8 slot) {
    MnPlySceneSet* s = &mnGetGlobal()->selplym2d.startype;
    HSD_GObj* g = mnCreateGObj((*s->scene_models)->joint, 4, 0);
    HSD_JObj* jobj = g->hsd_obj;
    MnSelplyM2dStartypePanel* d;
    HSD_GObj_SetupProc(g, mnSelplyStartypem2dThink, 1);
    JObj_AddAnimSetFrameAndRate(jobj, 0, *s->scene_models, 0.0f, 0.0f);
    JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
    d = mnAddElementData(g, 0x3D);
    d->slot = slot;
    d->pkind = 0;
    d->machine = 0;
    mnHideElement(g);
    s->gobj[slot] = g;
}

static inline void destroy(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selplym2d.startype.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroySelplyStartypem2d(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        destroy(i);
    }
}
