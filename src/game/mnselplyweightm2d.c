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
#include "game/lbairride.h"
#include "game/mnmenu.h"
#include "game/lbarchive.h"

void mnSetSelplyWeightm2dFrame(s8 i, s8 frame) {
    MnPlySceneSet* s = &mnGetGlobal()->selplym2d.weight;
    HSD_GObj* gobj = s->gobj[i];
    if (gobj != NULL) {
        HSD_JObj* jobj = gobj->hsd_obj;
        ((MnSelplyM2dWeightPanel*) gobj->user_data)->frame = frame;
        JObj_AddAnimSetFrameAndRate(jobj, frame, *s->scene_models, 0.0f, 1.0f);
        JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
    }
}

void mnShowSelplyWeightm2d(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj;
    d = (MnGlobal*)((u8*)d + i * 4);
    gobj = d->selplym2d.weight.gobj[0];
    if (gobj != NULL) {
        if (((MnSelplyM2dWeightPanel*) gobj->user_data)->frame == -1) {
            mnHideElement(gobj);
        } else {
            mnShowElement(gobj);
        }
    }
}

void mnHideSelplyWeightm2d(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj;
    d = (MnGlobal*)((u8*)d + i * 4);
    gobj = d->selplym2d.weight.gobj[0];
    if (gobj != NULL) {
        mnHideElement(gobj);
    }
}

static void mnSelplyWeightm2dThink(HSD_GObj* gobj) {
    Vec3 pos;
    HSD_JObj* jobj;

    (void*)mnGetGlobal();
    jobj = gobj->hsd_obj;
    mnGetSelplyPosm2dPos(((MnSelplyM2dWeightPanel*) gobj->user_data)->slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    HSD_JObjAnimAll(jobj);
}

void mnLoadSelplyWeightm2dSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplym2dArchive(), &d->selplym2d.weight, "ScMenSelplyWeightm2d_scene_models", 0);
}

void mnCreateSelplyWeightm2d(s8 idx) {
    MnPlySceneSet* s;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnSelplyM2dWeightPanel* it;
    s = &mnGetGlobal()->selplym2d.weight;
    gobj = mnCreateElementGObj((*s->scene_models)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnSelplyWeightm2dThink, 1);
    JObj_AddAnimSetFrameAndRate(jobj, idx, *s->scene_models, 0.0f, 1.0f);
    JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
    it = mnAddElementData(gobj, 0x35);
    it->slot = idx;
    s->gobj[(s8)idx] = gobj;
}

static inline void destroy(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selplym2d.weight.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}
void mnDestroySelplyWeightm2d(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        destroy(i);
    }
}
