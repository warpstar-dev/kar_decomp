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
#include "game/lbairride.h"
#include "game/mnlib.h"
#include "game/lbarchive.h"

static inline HSD_MObj* getMObj(HSD_JObj* jobj) {
    HSD_DObj* dobj = HSD_JObjGetDObj(jobj);
    return dobj ? dobj->mobj : NULL;
}

void fn_mnSetSelplyCursor0Translucent(s8 i, s8 on) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->selply.cursor0.gobj[i];
    if (gobj != NULL) {
        MnSelplyCursor0Panel* u = gobj->user_data;
        if (on) {
            HSD_MObjSetAlpha(getMObj(u->var_player_jobj), 0.35000002f);
            HSD_MObjSetAlpha(getMObj(u->var_empty_jobj), 0.35000002f);
        } else {
            HSD_MObjSetAlpha(getMObj(u->var_player_jobj), 1.0f);
            HSD_MObjSetAlpha(getMObj(u->var_empty_jobj), 1.0f);
        }
    }
}

void mnGXLinkSelplyCursor0After(s8 i, s8 j) {
    MnPlySceneSet* p = &mnGetGlobal()->selply.cursor0;
    HSD_GObj* a = p->gobj[i];
    HSD_GObj* b = p->gobj[j];
    if (a == NULL || b == NULL) {
        return;
    }
    HSD_GObjGXLinkAfter(a, b);
}

s8 mnGetSelplyCursor0Panel(s8 idx)
{
    MnPlySceneSet* m = &mnGetGlobal()->selply.cursor0;
    HSD_GObj* g;
    MnSelplyCursor0Panel* d;
    if (idx < 0) {
        return -1;
    }
    g = m->gobj[idx];
    if (g == NULL) {
        return -1;
    }
    d = g->user_data;
    if (d->active) {
        return d->panel;
    }
    return -1;
}

void mnSetSelplyCursor0Pos(s8 idx, s8 val)
{
    MnGlobal* m = (MnGlobal*)mnGetGlobal();
    HSD_GObj* g = m->selply.cursor0.gobj[idx];
    HSD_JObj* jobj;
    Vec3 pos;
    if (g != NULL) {
        jobj = g->hsd_obj;
        ((MnSelplyCursor0Panel*) g->user_data)->panel = val;
        if (val >= 2) {
            HSD_JObjSetRotationY(jobj, 3.1415927f);
        } else {
            HSD_JObjSetRotationY(jobj, 0.0f);
        }
        AirRideSelect_GetCursorPos(val, 0, &pos);
        HSD_JObjSetTranslate(jobj, &pos);
    }
}

void mnSetSelplyCursor0Kind(s8 idx, s8 val)
{
    MnGlobal* m = (MnGlobal*)mnGetGlobal();
    MnPlySceneSet* s = &m->selply.cursor0;
    HSD_GObj* g = s->gobj[idx];
    HSD_JObj* jobj;
    MnSelplyCursor0Panel* d;
    s8 v;
    if (g != NULL) {
        d = g->user_data;
        jobj = g->hsd_obj;
        d->pkind = val;
        v = d->color;
        if (val >= 4) {
            HSD_JObjSetFlagsAll(d->var_player_jobj, 0x10);
            HSD_JObjClearFlagsAll(d->var_empty_jobj, 0x10);
        } else {
            HSD_JObjClearFlagsAll(d->var_player_jobj, 0x10);
            HSD_JObjSetFlagsAll(d->var_empty_jobj, 0x10);
        }
        JObj_AddAnimSetFrameAndRate(jobj, v, *s->scene_models, 0.0f, 1.0f);
        JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
    }
}

void mnSetSelplyCursor0Color(s8 idx, s8 val)
{
    MnGlobal* m = (MnGlobal*)mnGetGlobal();
    MnPlySceneSet* s = &m->selply.cursor0;
    HSD_GObj* g = s->gobj[idx];
    HSD_JObj* jobj;
    if (g != NULL) {
        jobj = g->hsd_obj;
        ((MnSelplyCursor0Panel*) g->user_data)->color = val;
        JObj_AddAnimSetFrameAndRate(jobj, val, *s->scene_models, 0.0f, 1.0f);
        JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
    }
}

void mnActivateSelplyCursor0(s8 idx)
{
    MnGlobal* m = mnGetGlobal();
    HSD_GObj* g = m->selply.cursor0.gobj[idx];
    MnSelplyCursor0Panel* d;
    if (g != NULL) {
        d = g->user_data;
        d->active = 1;
        mnShowElement(g);
    }
}

void mnShowSelplyCursor0(s8 idx)
{
    MnGlobal* m = mnGetGlobal();
    HSD_GObj* g = m->selply.cursor0.gobj[idx];
    if (g != NULL) {
        mnShowElement(g);
    }
}

void mnDeactivateSelplyCursor0(s8 idx)
{
    MnGlobal* m = mnGetGlobal();
    HSD_GObj* g = m->selply.cursor0.gobj[idx];
    MnSelplyCursor0Panel* d;
    if (g != NULL) {
        d = g->user_data;
        d->active = 0;
        mnHideElement(g);
    }
}

void mnHideSelplyCursor0(s8 idx)
{
    MnGlobal* m = mnGetGlobal();
    HSD_GObj* g = m->selply.cursor0.gobj[idx];
    if (g != NULL) {
        mnHideElement(g);
    }
}

void mnSelplyCursor0Think(HSD_GObj* g)
{
    HSD_JObj* jobj;
    Vec3 pos;
    mnGetGlobal();
    jobj = g->hsd_obj;
    AirRideSelect_GetCursorPos(((MnSelplyCursor0Panel*) g->user_data)->panel, 0, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    HSD_JObjAnimAll(jobj);
}

void mnLoadSelplyCursor0SceneModels(void)
{
    MnGlobal* m = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplyArchive(), &m->selply.cursor0, "ScMenSelplyCursor0_scene_models", 0);
}

void mnCreateSelplyCursor0(s8 idx)
{
    MnGlobal* m = mnGetGlobal();
    MnPlySceneSet* s = &m->selply.cursor0;
    HSD_GObj* g = mnCreateGObj((*s->scene_models)->joint, 1, 0x28);
    HSD_JObj* jobj = g->hsd_obj;
    MnSelplyCursor0Panel* d;
    HSD_GObj_SetupProc(g, mnSelplyCursor0Think, 1);
    mnAddAnim(jobj, *s->scene_models, 0.0f, 0.0f);
    d = mnAddElementData(g, 0x41);
    d->panel = idx;
    d->port = idx;
    d->active = 1;
    d->var_player_jobj = GObj_GetJObjAtIndex(g, 2);
    d->var_empty_jobj = GObj_GetJObjAtIndex(g, 1);
    s->gobj[idx] = g;
}

static inline MnGlobal* getSlot(s8 i)
{
    return (MnGlobal*)((u8*)mnGetGlobal() + i * 4);
}

void mnDestroySelplyCursor0(void)
{
    MnGlobal* s;
    s32 i;
    for (i = 0; i < 4; i++) {
        s = getSlot(i);
        if (s->selply.cursor0.gobj[0] != NULL) {
            HSD_GObjFree(s->selply.cursor0.gobj[0]);
            s->selply.cursor0.gobj[0] = NULL;
        }
    }
}
