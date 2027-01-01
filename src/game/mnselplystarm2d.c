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

void mnSetSelplyStarm2dFrame(s8 i, s8 frame) {
    MnPlySceneSet* s = &mnGetGlobal()->selplym2d.star;
    HSD_GObj* gobj = s->gobj[i];
    if (gobj != NULL) {
        ((MnSelplyM2dStarPanel*) gobj->user_data)->frame = frame;
        if (frame != -1) {
            JObj_AddAnimSetFrameAndRate(gobj->hsd_obj, frame, *s->scene_models, 0.0f, 1.0f);
        }
    }
}

void mnShowSelplyStarm2d(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj;
    d = (MnGlobal*)((u8*)d + i * 4);
    gobj = d->selplym2d.star.gobj[0];
    if (gobj != NULL) {
        if (((MnSelplyM2dStarPanel*) gobj->user_data)->frame == -1) {
            mnHideElement(gobj);
        } else {
            mnShowElement(gobj);
        }
    }
}

void mnHideSelplyStarm2d(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj;
    d = (MnGlobal*)((u8*)d + i * 4);
    gobj = d->selplym2d.star.gobj[0];
    if (gobj != NULL) {
        mnHideElement(gobj);
    }
}

static void mnSelplyStarm2dThink(HSD_GObj* gobj) {
    Vec3 pos;
    HSD_JObj* jobj;

    (void*)mnGetGlobal();
    jobj = gobj->hsd_obj;
    mnGetSelplyPosm2dPos(((MnSelplyM2dStarPanel*) gobj->user_data)->slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    HSD_JObjAnimAll(jobj);
}

void mnLoadSelplyStarm2dSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplym2dArchive(), &d->selplym2d.star, "ScMenSelplyStarm2d_scene_models", 0);
}

void mnCreateSelplyStarm2d(s8 idx) {
    MnPlySceneSet* s;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnSelplyM2dStarPanel* it;
    s = &mnGetGlobal()->selplym2d.star;
    gobj = mnCreateElementGObj((*s->scene_models)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnSelplyStarm2dThink, 1);
    JObj_AddAnimSetFrameAndRate(jobj, 0, *s->scene_models, 0.0f, 1.0f);
    it = mnAddElementData(gobj, 0x3C);
    it->slot = idx;
    s->gobj[idx] = gobj;
}

static inline void destroy(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selplym2d.star.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}
void mnDestroySelplyStarm2d(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        destroy(i);
    }
}
