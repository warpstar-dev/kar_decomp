#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnpanel.h"
#include "game/mnlib.h"
#include "game/mnglobal.h"
#include "game/mnmenu.h"
#include "game/lbarchive.h"
#include "game/lbairride.h"

void mnSelectSelruleContents(s8 row, s8 col, s8 alt) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g;
    MnSelruleContentsPanel* u;
    g = d->selrule.contents.gobj[row][col][alt];
    if (g != NULL) {
        u = g->user_data;
        u->highlight = 1;
        JObj_SetFrameAndRate(u->highlight_jobj, u->highlight, 0.0f);
    }
}

void mnDeselectSelruleContents(s8 row, s8 col, s8 alt) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g;
    MnSelruleContentsPanel* u;
    g = d->selrule.contents.gobj[row][col][alt];
    if (g != NULL) {
        u = g->user_data;
        u->highlight = 0;
        JObj_SetFrameAndRate(u->highlight_jobj, u->highlight, 0.0f);
    }
}

void mnSetSelruleContentsLabel(s8 row, s8 col, s8 alt, s8 label) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g;
    MnSelruleContentsPanel* u;
    g = d->selrule.contents.gobj[row][col][alt];
    if (g != NULL) {
        u = g->user_data;
        u->label = label;
        JObj_SetFrameAndRate(u->label_jobj, label, 0.0f);
    }
}

void mnShowOptionElement(s8 row, s8 col, s8 alt) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g;
    g = d->selrule.contents.gobj[row][col][alt];
    if (g != NULL) {
        mnShowElement(g);
    }
}

void mnHideSelruleContents(s8 row, s8 col, s8 alt) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g;
    g = d->selrule.contents.gobj[row][col][alt];
    if (g != NULL) {
        mnHideElement(g);
    }
}

void mnSelruleContentsThink(HSD_GObj* gobj) {
    HSD_JObj* jobj = gobj->hsd_obj;
    MnSelruleContentsPanel* m = gobj->user_data;
    Vec3 v;
    Vec3 v2;
    HSD_JObjAnimAll(jobj);
    mnSelruleGetCursorPos(m->row, m->col, m->alt_position, &v);
    HSD_JObjSetTranslate(jobj, &v);
    if (m->alt_position != 0) {
        mnGetSelruleCposScale(m->row, m->col, &v2);
        HSD_JObjSetScale(jobj, &v2);
    }
}

void mnLoadSelruleContentsSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelruleArchive(), &d->selrule.contents, "ScMenSelruleContents_scene_models", 0);
}

void mnCreateSelruleContents(s8 row, s8 col, s8 alt_position, s8 label)
{
    MnSceneSet2x5x5* base;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnSelruleContentsPanel* data;
    Vec3 pos;
    Vec3 scl;

    base = &mnGetGlobal()->selrule.contents;
    gobj = mnCreateElementGObj((*base->scene_models)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnSelruleContentsThink, 2);
    mnAddAnim(jobj, *base->scene_models, 0.0f, 0.0f);
    data = mnAddElementData(gobj, 0xa8);
    data->row = row;
    data->col = col;
    data->alt_position = alt_position;
    data->label = label;
    if (alt_position == 0) {
        data->highlight = 1;
    } else {
        data->highlight = 0;
    }
    data->highlight_jobj = GObj_GetJObjAtIndex(gobj, 1);
    data->label_jobj = GObj_GetJObjAtIndex(gobj, 2);
    JObj_SetFrameAndRate(data->highlight_jobj, data->highlight, 0.0f);
    JObj_SetFrameAndRate(data->label_jobj, label, 0.0f);
    mnSelruleGetCursorPos(row, col, alt_position, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    if (data->alt_position) {
        mnGetSelruleCposScale(data->row, data->col, &scl);
        HSD_JObjSetScale(jobj, &scl);
    }
    base->gobj[row][col][alt_position] = gobj;
}

static inline void destroy(s8 k, s8 i, s8 j) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* (*g)[5][5] = d->selrule.contents.gobj;
    if (g[k][i][j] != NULL) {
        HSD_GObjFree(g[k][i][j]);
        g[k][i][j] = NULL;
    }
}

void mnDestroyAllSelruleContents(void) {
    s32 i;
    s32 j;
    for (i = 0; i < 5; i++) {
        for (j = 0; j < 5; j++) {
            destroy(0, i, j);
            destroy(1, i, j);
        }
    }
}
