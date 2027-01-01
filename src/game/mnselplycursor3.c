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
#include "game/mnlib.h"
#include "game/lbairride.h"

void mnSetSelplyCursor3Bar(s8 idx, s8 val)
{
    MnGlobal* m = mnGetGlobal();
    HSD_GObj* g = m->selply.cursor3.gobj[idx];
    MnSelplyCursor3Panel* d;
    Vec3 pos;
    if (g != NULL) {
        d = g->user_data;
        d->bar = val;
        if (val == 0) {
            AirRideSelect_GetCursorPos(d->panel, 0xA, &pos);
        } else {
            AirRideSelect_GetCursorPos(d->panel, 0xB, &pos);
        }
        HSD_JObjSetTranslate(g->hsd_obj, &pos);
    }
}

void mnShowSelplyCursor3Prev(s8 idx)
{
    MnGlobal* m = mnGetGlobal();
    HSD_GObj* g = m->selply.cursor3.gobj[idx];
    if (g != NULL) {
        HSD_JObjClearFlagsAll(((MnSelplyCursor3Panel*) g->user_data)->prev_jobj, 0x10);
    }
}

void mnHideSelplyCursor3Prev(s8 idx)
{
    MnGlobal* m = mnGetGlobal();
    HSD_GObj* g = m->selply.cursor3.gobj[idx];
    if (g != NULL) {
        HSD_JObjSetFlagsAll(((MnSelplyCursor3Panel*) g->user_data)->prev_jobj, 0x10);
    }
}

void mnShowSelplyCursor3Next(s8 idx)
{
    MnGlobal* m = mnGetGlobal();
    HSD_GObj* g = m->selply.cursor3.gobj[idx];
    if (g != NULL) {
        HSD_JObjClearFlagsAll(((MnSelplyCursor3Panel*) g->user_data)->next_jobj, 0x10);
    }
}

void mnHideSelplyCursor3Next(s8 idx)
{
    MnGlobal* m = mnGetGlobal();
    HSD_GObj* g = m->selply.cursor3.gobj[idx];
    if (g != NULL) {
        HSD_JObjSetFlagsAll(((MnSelplyCursor3Panel*) g->user_data)->next_jobj, 0x10);
    }
}

void mnSelplyCursor3Think(HSD_GObj* g)
{
    HSD_JObjAnimAll(g->hsd_obj);
}

void mnLoadSelplyCursor3SceneModels(void)
{
    MnGlobal* m = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplyArchive(), &m->selply.cursor3, "ScMenSelplyCursor3_scene_models", 0);
}

void mnCreateSelplyCursor3(s8 idx, s8 val, s8 panel)
{
    MnGlobal* m = mnGetGlobal();
    MnPlySceneSet* s = &m->selply.cursor3;
    HSD_GObj* g = mnCreateGObj((*s->scene_models)->joint, 2, 0x28);
    HSD_JObj* jobj = g->hsd_obj;
    MnSelplyCursor3Panel* d;
    Vec3 pos;
    HSD_GObj_SetupProc(g, mnSelplyCursor3Think, 1);
    mnAddAnim(jobj, *s->scene_models, 0.0f, 0.0f);
    d = mnAddElementData(g, 0x49);
    d->port = idx;
    d->panel = panel;
    d->bar = val;
    d->prev_jobj = GObj_GetJObjAtIndex(g, 1);
    d->next_jobj = GObj_GetJObjAtIndex(g, 2);
    JObj_AddAnimSetFrameAndRate(jobj, 1, *s->scene_models, 0.0f, 1.0f);
    JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
    if (val == 0) {
        AirRideSelect_GetCursorPos(panel, 0xA, &pos);
    } else {
        AirRideSelect_GetCursorPos(panel, 0xB, &pos);
    }
    HSD_JObjSetTranslate(jobj, &pos);
    s->gobj[idx] = g;
}

void mnDestroySelplyCursor3(s8 idx) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selply.cursor3.gobj;
    if (g[idx] != NULL) {
        HSD_GObjFree(g[idx]);
        g[idx] = NULL;
    }
}

void mnDestroyAllSelplyCursor3(void)
{
    s32 i;
    for (i = 0; i < 4; i++) {
        mnDestroySelplyCursor3(i);
    }
}
