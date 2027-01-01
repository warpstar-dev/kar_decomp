#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnpanel.h"
#include "game/mnglobal.h"
#include "game/lbairride.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

void mnSetSelplyAbtnCtKind(s8 idx, s8 pkind) {
    MnPlySceneSet* s;
    HSD_GObj* g;
    MnSelplyCtAbtnPanel* mn;
    HSD_JObj* jobj;

    s = &mnGetGlobal()->selplyct.abtn;
    g = s->gobj[idx];
    if (g != NULL) {
        mn = g->user_data;
        jobj = g->hsd_obj;
        mn->pkind = pkind;
        if (pkind == 4) {
            if (mn->port >= 2) {
                JObj_AddAnimSetFrameAndRate(jobj, 2, *s->scene_models, 0.0f, 1.0f);
            } else {
                JObj_AddAnimSetFrameAndRate(jobj, 0, *s->scene_models, 0.0f, 1.0f);
            }
        } else if (mn->port >= 2) {
            JObj_AddAnimSetFrameAndRate(jobj, 3, *s->scene_models, 0.0f, 1.0f);
        } else {
            JObj_AddAnimSetFrameAndRate(jobj, 1, *s->scene_models, 0.0f, 1.0f);
        }
        JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
    }
}

static void mnSelplyAbtnCtThink(HSD_GObj* gobj) {
    (void*)mnGetGlobal();
    HSD_JObjAnimAll(gobj->hsd_obj);
}

void mnLoadSelplyAbtnCtSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplyCtArchive(), &d->selplyct.abtn, "ScMenSelplyAbtnCt_scene_models", 0);
}

void mnCreateSelplyAbtnCt(s8 idx, s8 pkind) {
    Vec3 pos;
    MnPlySceneSet* e;
    MnPlySceneSet* s;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnSelplyCtAbtnPanel* mn;

    s = &mnGetGlobal()->selplyct.abtn;
    e = (MnPlySceneSet*)((u8*)s + idx * 4);
    if (e->gobj[0] != NULL) {
        HSD_GObjFree(e->gobj[0]);
        e->gobj[0] = NULL;
    }
    gobj = mnCreateGObj((*s->scene_models)->joint, 2, 0x28);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnSelplyAbtnCtThink, 1);
    mnAddAnim(jobj, *s->scene_models, 0.0f, 0.0f);
    mn = mnAddElementData(gobj, 0xB8);
    mn->port = idx;
    mn->pkind = pkind;
    if (pkind == 4) {
        if (idx >= 2) {
            JObj_AddAnimSetFrameAndRate(jobj, 2, *s->scene_models, 0.0f, 1.0f);
        } else {
            JObj_AddAnimSetFrameAndRate(jobj, 0, *s->scene_models, 0.0f, 1.0f);
        }
    } else if (idx >= 2) {
        JObj_AddAnimSetFrameAndRate(jobj, 3, *s->scene_models, 0.0f, 1.0f);
    } else {
        JObj_AddAnimSetFrameAndRate(jobj, 1, *s->scene_models, 0.0f, 1.0f);
    }
    JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
    CitySelect_GetCursorPos(idx, 8, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    e->gobj[0] = gobj;
}

void mnDestroySelplyAbtnCt(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selplyct.abtn.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroyAllSelplyAbtnCt(void) {
    s32 i;

    for (i = 0; i < 4; i++) {
        mnDestroySelplyAbtnCt(i);
    }
}
