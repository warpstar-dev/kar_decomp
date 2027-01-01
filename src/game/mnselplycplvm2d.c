#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnlib.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/mnmenu.h"
#include "game/lbarchive.h"

void mnSetSelplyCplvm2dFrame(s8 i, s8 frame) {
    MnPlySceneSet* s = &mnGetGlobal()->selplym2d.cplv;
    HSD_GObj* gobj = s->gobj[i];
    if (gobj != NULL) {
        ((MnSelplyM2dCplvPanel*) gobj->user_data)->frame = frame;
        if (frame != -1) {
            JObj_AddAnimSetFrameAndRate(gobj->hsd_obj, frame, *s->scene_models, 0.0f, 1.0f);
        }
    }
}

void mnShowSelplyCplvm2d(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj;
    d = (MnGlobal*)((u8*)d + i * 4);
    gobj = d->selplym2d.cplv.gobj[0];
    if (gobj != NULL) {
        if (((MnSelplyM2dCplvPanel*) gobj->user_data)->frame == -1) {
            mnHideElement(gobj);
        } else {
            mnShowElement(gobj);
        }
    }
}

void mnHideSelplyCplvm2d(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj;
    d = (MnGlobal*)((u8*)d + i * 4);
    gobj = d->selplym2d.cplv.gobj[0];
    if (gobj != NULL) {
        mnHideElement(gobj);
    }
}

static void mnSelplyCplvm2dThink(HSD_GObj* gobj) {
    Vec3 pos;
    HSD_JObj* jobj;

    (void*)mnGetGlobal();
    jobj = gobj->hsd_obj;
    mnGetSelplyPosm2dPos(((MnSelplyM2dCplvPanel*) gobj->user_data)->slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
}

void mnLoadSelplyCplvm2dSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplym2dArchive(), &d->selplym2d.cplv, "ScMenSelplyCplvm2d_scene_models", 0);
}

void mnCreateSelplyCplvm2d(s8 idx) {
    MnPlySceneSet* s;
    HSD_GObj* gobj;
    void* jobj;
    MnSelplyM2dCplvPanel* it;
    s = &mnGetGlobal()->selplym2d.cplv;
    gobj = mnCreateElementGObj((*s->scene_models)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnSelplyCplvm2dThink, 1);
    JObj_AddAnimSetFrameAndRate(jobj, idx, *s->scene_models, 0.0f, 0.0f);
    it = mnAddElementData(gobj, 0x3B);
    it->slot = idx;
    s->gobj[(s8)idx] = gobj;
}

static inline void destroy(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selplym2d.cplv.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}
void mnDestroySelplyCplvm2d(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        destroy(i);
    }
}
