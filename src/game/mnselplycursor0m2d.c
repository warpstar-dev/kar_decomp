#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjgxlink.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnglobal.h"
#include "game/mnlib.h"
#include "game/mnpanel.h"
#include "game/mnmenu.h"
#include "game/lbarchive.h"
#include "game/lbairride.h"

void mnGXLinkSelplyCursor0m2dBefore(s8 a, s8 b) {
    MnPlySceneSet* s = &mnGetGlobal()->selplym2d.cursor0;
    HSD_GObj* x = s->gobj[a];
    HSD_GObj* y = s->gobj[b];
    if (x == NULL || y == NULL) {
        return;
    }
    HSD_GObjGXLinkBefore(x, y);
}

void mnGXLinkSelplyCursor0m2dAfter(s8 a, s8 b) {
    MnPlySceneSet* s = &mnGetGlobal()->selplym2d.cursor0;
    HSD_GObj* x = s->gobj[a];
    HSD_GObj* y = s->gobj[b];
    if (x == NULL || y == NULL) {
        return;
    }
    HSD_GObjGXLinkAfter(x, y);
}

void mnMoveSelplyCursor0m2d(s8 a, s8 panel, s8 c) {
    MnGlobal* g = mnGetGlobal();
    HSD_GObj* e = g->selplym2d.cursor0.gobj[a];
    MnSelplyM2dCursor0Panel* d;
    if (e != NULL) {
        d = (MnSelplyM2dCursor0Panel*)e->user_data;
        if (c == 0) {
            JObj_SetFrameAndRate(d->prev_jobj, 0, 1.0f);
            JObj_SetFrameAndRate(d->next_jobj, 0, 0.0f);
        } else {
            JObj_SetFrameAndRate(d->prev_jobj, 0, 0.0f);
            JObj_SetFrameAndRate(d->next_jobj, 0, 1.0f);
        }
        d->panel = panel;
    }
}

void fn_mnSetSelplyCursor0m2dPanel(s8 a, s8 panel) {
    MnGlobal* g = mnGetGlobal();
    HSD_GObj* e = g->selplym2d.cursor0.gobj[a];
    MnSelplyM2dCursor0Panel* d;
    if (e != NULL) {
        d = (MnSelplyM2dCursor0Panel*)e->user_data;
        JObj_SetFrameAndRate(d->prev_jobj, 0, 0.0f);
        JObj_SetFrameAndRate(d->next_jobj, 0, 0.0f);
        d->panel = panel;
    }
}

void mnSetSelplyCursor0m2dColor(s8 a, s8 color) {
    MnGlobal* g = mnGetGlobal();
    HSD_GObj* e = g->selplym2d.cursor0.gobj[a];
    MnSelplyM2dCursor0Panel* d;
    if (e != NULL) {
        d = (MnSelplyM2dCursor0Panel*)e->user_data;
        d->color = color;
        JObj_SetFrameAndRate(d->color_jobj, d->color, 0.0f);
    }
}

void mnShowSelplyCursor0m2d(s8 a) {
    MnGlobal* g = mnGetGlobal();
    HSD_GObj* e = g->selplym2d.cursor0.gobj[a];
    if (e != NULL) {
        mnShowElement(e);
    }
}

void mnHideSelplyCursor0m2d(s8 a) {
    MnGlobal* g = mnGetGlobal();
    HSD_GObj* e = g->selplym2d.cursor0.gobj[a];
    if (e != NULL) {
        mnHideElement(e);
    }
}

f32 var_mnSelplyTopRideCursorOffsets[] = { -3.0f, -1.0f, 1.0f, 3.0f };

void mnSelplyCursor0m2dThink(HSD_GObj* gobj) {
    Vec3 pos;
    HSD_JObj* jobj;
    MnSelplyM2dCursor0Panel* it;

    (void*)mnGetGlobal();
    it = gobj->user_data;
    jobj = gobj->hsd_obj;
    mnGetSelplyPosm2dPos(it->panel, &pos);
    pos.x += var_mnSelplyTopRideCursorOffsets[it->port];
    HSD_JObjSetTranslate(jobj, &pos);
    HSD_JObjAnimAll(jobj);
}

void mnLoadSelplyCursor0m2dSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplym2dArchive(), &d->selplym2d.cursor0, "ScMenSelplyCursor0m2d_scene_models", 0);
}

void mnCreateSelplyCursor0m2d(s8 idx) {
    MnPlySceneSet* s;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnSelplyM2dCursor0Panel* it;
    s = &mnGetGlobal()->selplym2d.cursor0;
    gobj = mnCreateGObj((*s->scene_models)->joint, 1, 0x28);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnSelplyCursor0m2dThink, 1);
    mnAddAnim(jobj, *s->scene_models, 0.0f, 0.0f);
    it = mnAddElementData(gobj, 0x32);
    it->panel = idx;
    it->port = idx;
    it->player_icon = GObj_GetJObjAtIndex(gobj, 3);
    it->color_jobj = GObj_GetJObjAtIndex(gobj, 1);
    it->prev_jobj = GObj_GetJObjAtIndex(gobj, 2);
    it->next_jobj = GObj_GetJObjAtIndex(gobj, 4);
    JObj_SetFrameAndRate(it->player_icon, idx, 0.0f);
    s->gobj[(s8)idx] = gobj;
}

static inline void destroy(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selplym2d.cursor0.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}
void mnDestroySelplyCursor0m2d(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        destroy(i);
    }
}
