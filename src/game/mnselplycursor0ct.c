#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/mobj.h"
#include "sysdolphin/baselib/gobjgxlink.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/mnmenu.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/lbarchive.h"

static inline HSD_MObj* getMObj(HSD_JObj* jobj) {
    HSD_DObj* dobj = HSD_JObjGetDObj(jobj);
    return dobj != NULL ? dobj->mobj : NULL;
}

void mnSetSelplyCursor0CtTranslucent(s8 i, s8 on) {
    MnGlobal* data = mnGetGlobal();
    if (data->selplyct.cursor0.gobj[i] != NULL) {
        MnSelplyCtCursor0Panel* d = data->selplyct.cursor0.gobj[i]->user_data;
        if (on) {
            HSD_MObjSetAlpha(getMObj(d->var_player_jobj), 0.35000002f);
            HSD_MObjSetAlpha(getMObj(d->var_empty_jobj), 0.35000002f);
        } else {
            HSD_MObjSetAlpha(getMObj(d->var_player_jobj), 1.0f);
            HSD_MObjSetAlpha(getMObj(d->var_empty_jobj), 1.0f);
        }
    }
}

void mnGXLinkSelplyCursor0CtAfter(s8 a, s8 b) {
    MnPlySceneSet* s = &mnGetGlobal()->selplyct.cursor0;
    HSD_GObj* ga = s->gobj[a];
    HSD_GObj* gb = s->gobj[b];
    if (ga == NULL || gb == NULL) {
        return;
    }
    HSD_GObjGXLinkAfter(ga, gb);
}

s8 mnGetSelplyCursor0CtPanel(s8 i) {
    MnPlySceneSet* s = &mnGetGlobal()->selplyct.cursor0;
    HSD_GObj* g;
    if (i < 0) {
        return -1;
    }
    g = s->gobj[i];
    if (g == NULL) {
        return -1;
    }
    if (((MnSelplyCtCursor0Panel*) g->user_data)->active) {
        return ((MnSelplyCtCursor0Panel*) g->user_data)->panel;
    }
    return -1;
}

void mnSetSelplyCursor0CtPos(s8 i, s8 mode) {
    MnGlobal* data = mnGetGlobal();
    if (data->selplyct.cursor0.gobj[i] != NULL) {
        HSD_JObj* jobj = data->selplyct.cursor0.gobj[i]->hsd_obj;
        Vec3 pos;
        ((MnSelplyCtCursor0Panel*) data->selplyct.cursor0.gobj[i]->user_data)->panel = mode;
        if (mode >= 2) {
            HSD_JObjSetRotationY(jobj, 3.1415927f);
        } else {
            HSD_JObjSetRotationY(jobj, 0.0f);
        }
        CitySelect_GetCursorPos(mode, 0, &pos);
        HSD_JObjSetTranslate(jobj, &pos);
    }
}

void mnSetSelplyCursor0CtKind(s8 i, s8 mode) {
    MnPlySceneSet* s = &mnGetGlobal()->selplyct.cursor0;
    HSD_GObj* g = s->gobj[i];
    if (g != NULL) {
        HSD_JObj* jobj;
        MnSelplyCtCursor0Panel* d;
        d = g->user_data;
        jobj = g->hsd_obj;
        d->pkind = mode;
        if (mode >= 4) {
            HSD_JObjSetFlagsAll(d->var_player_jobj, 0x10);
            HSD_JObjClearFlagsAll(d->var_empty_jobj, 0x10);
        } else {
            HSD_JObjClearFlagsAll(d->var_player_jobj, 0x10);
            HSD_JObjSetFlagsAll(d->var_empty_jobj, 0x10);
        }
        JObj_AddAnimSetFrameAndRate(jobj, d->color, *s->scene_models, 0.0f, 1.0f);
        JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
    }
}

void mnSetSelplyCursor0CtColor(s8 idx, s8 val) {
    MnGlobal* d = mnGetGlobal();
    MnPlySceneSet* s = &d->selplyct.cursor0;
    HSD_GObj* g = s->gobj[idx];
    HSD_JObj* j;

    if (g != NULL) {
        j = GET_JOBJ(g);
        ((MnSelplyCtCursor0Panel*) g->user_data)->color = val;
        JObj_AddAnimSetFrameAndRate(j, val, *s->scene_models, 0.0f, 1.0f);
        JObj_SetAllAOBJLoopByFlags(j, 0xFFFF);
    }
}

void mnActivateSelplyCursor0Ct(s8 idx) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->selplyct.cursor0.gobj[idx];

    if (g != NULL) {
        ((MnSelplyCtCursor0Panel*) g->user_data)->active = 1;
        mnShowElement(g);
    }
}

void mnShowSelplyCursor0Ct(s8 idx) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->selplyct.cursor0.gobj[idx];

    if (g != NULL) {
        mnShowElement(g);
    }
}

void mnDeactivateSelplyCursor0Ct(s8 idx) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->selplyct.cursor0.gobj[idx];

    if (g != NULL) {
        ((MnSelplyCtCursor0Panel*) g->user_data)->active = 0;
        mnHideElement(g);
    }
}

void mnHideSelplyCursor0Ct(s8 idx) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->selplyct.cursor0.gobj[idx];

    if (g != NULL) {
        mnHideElement(g);
    }
}

void mnSelplyCursor0CtThink(HSD_GObj* gobj) {
    HSD_JObj* jobj;
    Vec3 pos;

    (void*)mnGetGlobal();
    jobj = gobj->hsd_obj;
    CitySelect_GetCursorPos(((MnSelplyCtCursor0Panel*)gobj->user_data)->panel, 0, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    HSD_JObjAnimAll(jobj);
}

void mnLoadSelplyCursor0CtSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplyCtArchive(), &d->selplyct.cursor0, "ScMenSelplyCursor0Ct_scene_models", 0);
}

void mnCreateSelplyCursor0Ct(s8 idx) {
    MnGlobal* d = mnGetGlobal();
    MnPlySceneSet* s = &d->selplyct.cursor0;
    HSD_GObj* g;
    HSD_JObj* jobj;
    MnSelplyCtCursor0Panel* mn;

    g = mnCreateGObj((*s->scene_models)->joint, 1, 0x28);
    jobj = g->hsd_obj;
    HSD_GObj_SetupProc(g, mnSelplyCursor0CtThink, 1);
    mnAddAnim(jobj, *s->scene_models, 0.0f, 0.0f);
    mn = mnAddElementData(g, 0x55);
    mn->panel = idx;
    mn->port = idx;
    mn->active = 1;
    mn->var_player_jobj = GObj_GetJObjAtIndex(g, 2);
    mn->var_empty_jobj = GObj_GetJObjAtIndex(g, 1);
    s->gobj[idx] = g;
}

static inline void removeOne(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selplyct.cursor0.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroySelplyCursor0Ct(void) {
    s32 i;

    for (i = 0; i < 4; i++) {
        removeOne(i);
    }
}
