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
#include "game/lbarchive.h"
#include "game/lbairride.h"
#include "game/mnmenu.h"

void mnSelectSelruleFrame(s8 row, s8 col) {
    u8* p = (u8*)mnGetGlobal(); /* a byte walk: plain gobj[row][col] indexing adds the strides before the base */
    HSD_GObj* gobj;
    p += row * sizeof(((MnGlobal*)0)->selrule.frame.gobj[0]);
    p += col * sizeof(HSD_GObj*);
    gobj = ((MnGlobal*)p)->selrule.frame.gobj[0][0];
    if (gobj != NULL) {
        MnSelruleFramePanel* u = gobj->user_data;
        u->highlight = 1;
        JObj_SetFrameAndRate(u->highlight_jobj, u->highlight, 0.0f);
    }
}

void mnDeselectSelruleFrame(s8 row, s8 col) {
    u8* p = (u8*)mnGetGlobal();
    HSD_GObj* gobj;
    p += row * sizeof(((MnGlobal*)0)->selrule.frame.gobj[0]);
    p += col * sizeof(HSD_GObj*);
    gobj = ((MnGlobal*)p)->selrule.frame.gobj[0][0];
    if (gobj != NULL) {
        MnSelruleFramePanel* u = gobj->user_data;
        u->highlight = 0;
        JObj_SetFrameAndRate(u->highlight_jobj, u->highlight, 0.0f);
    }
}

void mnSetSelruleFrameLabel(s8 row, s8 col, s8 label) {
    u8* p = (u8*)mnGetGlobal();
    HSD_GObj* gobj;
    p += row * sizeof(((MnGlobal*)0)->selrule.frame.gobj[0]);
    p += col * sizeof(HSD_GObj*);
    gobj = ((MnGlobal*)p)->selrule.frame.gobj[0][0];
    if (gobj != NULL) {
        MnSelruleFramePanel* u = gobj->user_data;
        u->label = label;
        JObj_SetFrameAndRate(u->label_jobj, label, 0.0f);
    }
}

static void mnSelruleFrameThink(HSD_GObj* gobj) {
    MnSelruleFramePanel* m = gobj->user_data;
    HSD_JObj* jobj = gobj->hsd_obj;
    Vec3 v;
    HSD_JObjAnimAll(jobj);
    mnGetSelruleFposPos(m->row, m->col, &v);
    HSD_JObjSetTranslate(jobj, &v);
}

void mnLoadSelruleFrameSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelruleArchive(), &d->selrule.frame, "ScMenSelruleFrame_scene_models", 0);
}

void mnCreateSelruleFrame(s8 row, s8 col, s8 label) {
    MnSceneSet2x5* d = &mnGetGlobal()->selrule.frame;
    HSD_GObj* g;
    HSD_JObj* j;
    MnSelruleFramePanel* m;
    Vec3 v;

    g = mnCreateElementGObj((*d->scene_models)->joint);
    j = g->hsd_obj;
    HSD_GObj_SetupProc(g, mnSelruleFrameThink, 1);
    mnAddAnim(j, *d->scene_models, 0.0f, 0.0f);
    m = mnAddElementData(g, 0xa5);
    m->row = row;
    m->col = col;
    m->label = label;
    m->highlight = 0;
    m->highlight_jobj = GObj_GetJObjAtIndex(g, 1);
    m->label_jobj = GObj_GetJObjAtIndex(g, 5);
    JObj_SetFrameAndRate(m->highlight_jobj, m->highlight, 0.0f);
    JObj_SetFrameAndRate(m->label_jobj, label, 0.0f);
    mnGetSelruleFposPos(row, col, &v);
    HSD_JObjSetTranslate(j, &v);
    d->gobj[row][col] = g;
}

static inline void destroy(s8 i, s8 j) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* (*g)[5] = d->selrule.frame.gobj;
    if (g[i][j] != NULL) {
        HSD_GObjFree(g[i][j]);
        g[i][j] = NULL;
    }
}

void mnDestroySelruleFrame(void) {
    s32 i;
    for (i = 0; i < 5; i++) {
        destroy(0, i);
        destroy(1, i);
    }
}
