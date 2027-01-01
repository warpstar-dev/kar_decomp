#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/mnmenu.h"
#include "game/lbarchive.h"

void mnShowSelplyCursor1m2dPrev(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selplym2d.cursor1.gobj;
    HSD_GObj* gobj;
    gobj = g[i];
    if (gobj != NULL) {
        HSD_JObjClearFlagsAll(((MnSelplyM2dCursor1Panel*) gobj->user_data)->prev_jobj, 0x10);
    }
}

void mnHideSelplyCursor1m2dPrev(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selplym2d.cursor1.gobj;
    HSD_GObj* gobj;
    gobj = g[i];
    if (gobj != NULL) {
        HSD_JObjSetFlagsAll(((MnSelplyM2dCursor1Panel*) gobj->user_data)->prev_jobj, 0x10);
    }
}

void mnShowSelplyCursor1m2dNext(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selplym2d.cursor1.gobj;
    HSD_GObj* gobj;
    gobj = g[i];
    if (gobj != NULL) {
        HSD_JObjClearFlagsAll(((MnSelplyM2dCursor1Panel*) gobj->user_data)->next_jobj, 0x10);
    }
}

void mnHideSelplyCursor1m2dNext(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selplym2d.cursor1.gobj;
    HSD_GObj* gobj;
    gobj = g[i];
    if (gobj != NULL) {
        HSD_JObjSetFlagsAll(((MnSelplyM2dCursor1Panel*) gobj->user_data)->next_jobj, 0x10);
    }
}

void mnSetSelplyCursor1m2dPanelRow(s8 i, s8 panel_row) {
    MnPlySceneSet* s = &mnGetGlobal()->selplym2d.cursor1;
    HSD_GObj* gobj = s->gobj[i];
    if (gobj != NULL) {
        HSD_JObj* jobj = gobj->hsd_obj;
        ((MnSelplyM2dCursor1Panel*) gobj->user_data)->panel_row = panel_row;
        JObj_AddAnimSetFrameAndRate(jobj, panel_row, *s->scene_models, 0.0f, 1.0f);
        JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
    }
}

void mnShowSelplyCursor1m2d(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj;
    d = (MnGlobal*)((u8*)d + i * 4);
    gobj = d->selplym2d.cursor1.gobj[0];
    if (gobj != NULL) {
        mnShowElement(gobj);
    }
}

void mnHideSelplyCursor1m2d(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj;
    d = (MnGlobal*)((u8*)d + i * 4);
    gobj = d->selplym2d.cursor1.gobj[0];
    if (gobj != NULL) {
        mnHideElement(gobj);
    }
}

static void mnSelplyCursor1m2dThink(HSD_GObj* gobj) {
    Vec3 pos;
    HSD_JObj* jobj;

    (void*)mnGetGlobal();
    jobj = gobj->hsd_obj;
    mnGetSelplyPosm2dPos(((MnSelplyM2dCursor1Panel*) gobj->user_data)->port, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    HSD_JObjAnimAll(jobj);
}

void mnLoadSelplyCursor1m2dSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplym2dArchive(), &d->selplym2d.cursor1, "ScMenSelplyCursor1m2d_scene_models", 0);
}

void mnCreateSelplyCursor1m2d(s8 idx) {
    MnPlySceneSet* s;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnSelplyM2dCursor1Panel* it;
    s = &mnGetGlobal()->selplym2d.cursor1;
    gobj = mnCreateGObj((*s->scene_models)->joint, 4, 0);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnSelplyCursor1m2dThink, 1);
    it = mnAddElementData(gobj, 0x3A);
    it->port = idx;
    it->panel_row = 0;
    it->prev_jobj = GObj_GetJObjAtIndex(gobj, 2);
    it->next_jobj = GObj_GetJObjAtIndex(gobj, 5);
    JObj_AddAnimSetFrameAndRate(jobj, it->panel_row, *s->scene_models, 0.0f, 1.0f);
    mnHideElement(gobj);
    s->gobj[idx] = gobj;
}

static inline void destroy(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selplym2d.cursor1.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}
void mnDestroySelplyCursor1m2d(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        destroy(i);
    }
}
