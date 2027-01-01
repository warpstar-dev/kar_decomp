#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjgxlink.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/lbairride.h"
#include "game/mnlib.h"
#include "game/mnmenu.h"
#include "game/lbarchive.h"

void mnGXLinkSelplyCursor5CtAfter(s8 a, s8 b) {
    MnGlobal* d = mnGetGlobal();
    MnPlySceneSet* s = &d->selplyct.cursor5;
    HSD_GObj* g1 = s->gobj[a];
    HSD_GObj* g2 = s->gobj[b];

    if (g1 == NULL || g2 == NULL) {
        return;
    }
    HSD_GObjGXLinkAfter(g1, g2);
}

s8 mnGetSelplyCursor5CtIcon(s8 idx) {
    MnGlobal* d = mnGetGlobal();
    MnPlySceneSet* s = &d->selplyct.cursor5;
    HSD_GObj* g;
    MnSelplyCtCursor5Panel* mn;

    if (idx < 0) {
        return -1;
    }
    g = s->gobj[idx];
    if (g == NULL) {
        return -1;
    }
    mn = g->user_data;
    if (mn->shown != 0) {
        return mn->icon;
    }
    return -1;
}

void mnSetSelplyCursor5CtColor(s8 idx, s8 val) {
    MnGlobal* d = (MnGlobal*)mnGetGlobal();
    MnPlySceneSet* s = &d->selplyct.cursor5;
    HSD_GObj* g = s->gobj[idx];
    HSD_JObj* j;

    if (g != NULL) {
        j = GET_JOBJ(g);
        ((MnSelplyCtCursor5Panel*) g->user_data)->color = val;
        JObj_AddAnimSetFrameAndRate(j, val, *s->scene_models, 0.0f, 1.0f);
        JObj_SetAllAOBJLoopByFlags(j, 0xFFFF);
    }
}

void mnSetSelplyCursor5CtIcon(s8 idx, s8 icon) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->selplyct.cursor5.gobj[idx];
    HSD_JObj* jobj;
    MnSelplyCtCursor5Panel* mn;
    Vec3 pos;
    Vec3 scale;

    if (g != NULL) {
        jobj = g->hsd_obj;
        mn = g->user_data;
        mn->icon = icon;
        CitySelect_GetIconPos(mn->icon, &pos);
        HSD_JObjSetTranslate(jobj, &pos);
        mnGetSelplyIposCtScale(&scale);
        HSD_JObjSetScale(jobj, &scale);
    }
}

void mnShowSelplyCursor5Ct(s8 idx) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->selplyct.cursor5.gobj[idx];

    if (g != NULL) {
        ((MnSelplyCtCursor5Panel*) g->user_data)->shown = 1;
        mnShowElement(g);
    }
}

void mnHideSelplyCursor5Ct(s8 idx) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->selplyct.cursor5.gobj[idx];

    if (g != NULL) {
        ((MnSelplyCtCursor5Panel*) g->user_data)->shown = 0;
        mnHideElement(g);
    }
}

void mnSelplyCursor5CtThink(HSD_GObj* g) {
    HSD_JObjAnimAll(g->hsd_obj);
}

void mnLoadSelplyCursor5CtSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplyCtArchive(), &d->selplyct.cursor5, "ScMenSelplyCursor5Ct_scene_models", 0);
}

void mnCreateSelplyCursor5Ct(s8 idx) {
    Vec3 pos;
    Vec3 scale;
    MnPlySceneSet* s;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnSelplyCtCursor5Panel* mn;

    s = &mnGetGlobal()->selplyct.cursor5;
    gobj = mnCreateGObj((*s->scene_models)->joint, 1, 0x14);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnSelplyCursor5CtThink, 1);
    mn = mnAddElementData(gobj, 0x5F);
    mn->port = idx;
    mn->icon = 0;
    mn->shown = 0;
    JObj_AddAnimSetFrameAndRate(jobj, mn->color, *s->scene_models, 0.0f, 1.0f);
    JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
    CitySelect_GetIconPos(mn->icon, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    mnGetSelplyIposCtScale(&scale);
    HSD_JObjSetScale(jobj, &scale);
    s->gobj[idx] = gobj;
    mnHideElement(gobj);
}

static inline void clear(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selplyct.cursor5.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroySelplyCursor5Ct(void) {
    s32 i;

    for (i = 0; i < 4; i++) {
        clear(i);
    }
}
