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

void mnStartSelplyEntrym2dIntro(s8 i) {
    MnPlySceneSet* s = &mnGetGlobal()->selplym2d.entry;
    HSD_GObj* gobj = s->gobj[i];
    if (gobj != NULL) {
        MnSelplyM2dEntryPanel* it = gobj->user_data;
        JObj_AddAnimSetFrameAndRate(gobj->hsd_obj, 0, *s->scene_models, 0.0f, 1.0f);
        it->intro_playing = 1;
    }
}

void mnSetSelplyEntrym2dVisible(s8 i, s8 visible) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj;
    d = (MnGlobal*)((u8*)d + i * 4);
    gobj = d->selplym2d.entry.gobj[0];
    if (gobj != NULL) {
        ((MnSelplyM2dEntryPanel*) gobj->user_data)->visible = visible;
    }
}

void mnShowSelplyEntrym2d(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj;
    d = (MnGlobal*)((u8*)d + i * 4);
    gobj = d->selplym2d.entry.gobj[0];
    if (gobj != NULL) {
        if (((MnSelplyM2dEntryPanel*) gobj->user_data)->visible == 1) {
            mnShowElement(gobj);
        } else {
            mnHideElement(gobj);
        }
    }
}

void mnHideSelplyEntrym2d(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj;
    d = (MnGlobal*)((u8*)d + i * 4);
    gobj = d->selplym2d.entry.gobj[0];
    if (gobj != NULL) {
        ((MnSelplyM2dEntryPanel*) gobj->user_data)->visible = 0;
        mnHideElement(gobj);
    }
}

static void mnSelplyEntrym2dThink(HSD_GObj* gobj) {
    Vec3 pos;
    MnGlobal* d;
    HSD_JObj* jobj;
    MnSelplyM2dEntryPanel* it;

    d = mnGetGlobal();
    it = gobj->user_data;
    jobj = gobj->hsd_obj;
    mnGetSelplyPosm2dPos(it->slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    HSD_JObjAnimAll(jobj);
    if (it->intro_playing == 1 && JObj_IsAnimPlaying(jobj) == 0) {
        it->intro_playing = 0;
        JObj_AddAnimSetFrameAndRate(jobj, 1, *d->selplym2d.entry.scene_models, 0.0f, 1.0f);
        JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
    }
}

void mnLoadSelplyEntrym2dSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplym2dArchive(), &d->selplym2d.entry, "ScMenSelplyEntrym2d_scene_models", 0);
}

void mnCreateSelplyEntrym2d(s8 slot) {
    MnPlySceneSet* q;
    MnPlySceneSet* s;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnSelplyM2dEntryPanel* it;
    s = &mnGetGlobal()->selplym2d.entry;
    q = (MnPlySceneSet*)((u8*)s + slot * 4);
    if (q->gobj[0] != NULL) {
        HSD_GObjFree(q->gobj[0]);
        q->gobj[0] = NULL;
    }
    gobj = mnCreateElementGObj((*s->scene_models)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnSelplyEntrym2dThink, 1);
    JObj_AddAnimSetFrameAndRate(jobj, 1, *s->scene_models, 0.0f, 1.0f);
    JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
    it = mnAddElementData(gobj, 0x34);
    it->visible = 0;
    it->slot = slot;
    it->intro_playing = 0;
    q->gobj[0] = gobj;
}

static inline void destroy(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selplym2d.entry.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}
void mnDestroySelplyEntrym2d(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        destroy(i);
    }
}
