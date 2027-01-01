#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/mnmenu.h"
#include "game/lbarchive.h"
#include "game/lbairride.h"
#include "game/mnlib.h"

void mnSetSelplyCursor3CtBar(s8 idx, s8 bar) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->selplyct.cursor3.gobj[idx];
    MnSelplyCtCursor3Panel* mn;
    Vec3 pos;

    if (g != NULL) {
        mn = g->user_data;
        mn->bar = bar;
        if (bar == 0) {
            CitySelect_GetCursorPos(mn->panel, 0xA, &pos);
        } else {
            CitySelect_GetCursorPos(mn->panel, 0xB, &pos);
        }
        HSD_JObjSetTranslate(g->hsd_obj, &pos);
    }
}

void mnShowSelplyCursor3CtPrev(s8 idx) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->selplyct.cursor3.gobj[idx];

    if (g != NULL) {
        HSD_JObjClearFlagsAll(((MnSelplyCtCursor3Panel*) g->user_data)->prev_jobj, 0x10);
    }
}

void mnHideSelplyCursor3CtPrev(s8 idx) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->selplyct.cursor3.gobj[idx];

    if (g != NULL) {
        HSD_JObjSetFlagsAll(((MnSelplyCtCursor3Panel*) g->user_data)->prev_jobj, 0x10);
    }
}

void mnShowSelplyCursor3CtNext(s8 idx) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->selplyct.cursor3.gobj[idx];

    if (g != NULL) {
        HSD_JObjClearFlagsAll(((MnSelplyCtCursor3Panel*) g->user_data)->next_jobj, 0x10);
    }
}

void mnHideSelplyCursor3CtNext(s8 idx) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->selplyct.cursor3.gobj[idx];

    if (g != NULL) {
        HSD_JObjSetFlagsAll(((MnSelplyCtCursor3Panel*) g->user_data)->next_jobj, 0x10);
    }
}

void mnSelplyCursor3CtThink(HSD_GObj* g) {
    HSD_JObjAnimAll(g->hsd_obj);
}

void mnLoadSelplyCursor3CtSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplyCtArchive(), &d->selplyct.cursor3, "ScMenSelplyCursor3Ct_scene_models", 0);
}

void mnCreateSelplyCursor3Ct(s8 idx, s8 bar, s8 panel) {
    MnGlobal* d = mnGetGlobal();
    MnPlySceneSet* s = &d->selplyct.cursor3;
    HSD_GObj* g;
    HSD_JObj* jobj;
    MnSelplyCtCursor3Panel* mn;
    Vec3 pos;

    g = mnCreateGObj((*s->scene_models)->joint, 2, 0x28);
    jobj = g->hsd_obj;
    HSD_GObj_SetupProc(g, mnSelplyCursor3CtThink, 1);
    mnAddAnim(jobj, *s->scene_models, 0.0f, 0.0f);
    mn = mnAddElementData(g, 0x5D);
    mn->port = idx;
    mn->panel = panel;
    mn->bar = bar;
    mn->prev_jobj = GObj_GetJObjAtIndex(g, 1);
    mn->next_jobj = GObj_GetJObjAtIndex(g, 2);
    JObj_AddAnimSetFrameAndRate(jobj, 1, *s->scene_models, 0.0f, 1.0f);
    JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
    if (bar == 0) {
        CitySelect_GetCursorPos(panel, 0xA, &pos);
    } else {
        CitySelect_GetCursorPos(panel, 0xB, &pos);
    }
    HSD_JObjSetTranslate(jobj, &pos);
    s->gobj[idx] = g;
}

void mnDestroySelplyCursor3Ct(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selplyct.cursor3.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroyAllSelplyCursor3Ct(void) {
    s32 i;

    for (i = 0; i < 4; i++) {
        mnDestroySelplyCursor3Ct(i);
    }
}
