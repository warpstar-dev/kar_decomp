#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

void mnSetSelplyAbtnKind(s8 a, s8 pkind) {
    MnPlySceneSet* s = &mnGetGlobal()->selply.abtn;
    HSD_GObj* e = s->gobj[a];
    HSD_JObj* jobj;
    MnSelplyAbtnPanel* d;
    if (e != NULL) {
        d = e->user_data;
        jobj = e->hsd_obj;
        d->pkind = pkind;
        if (pkind == 4) {
            if (d->port >= 2) {
                JObj_AddAnimSetFrameAndRate(jobj, 2, *s->scene_models, 0.0f, 1.0f);
            } else {
                JObj_AddAnimSetFrameAndRate(jobj, 0, *s->scene_models, 0.0f, 1.0f);
            }
        } else if (d->port >= 2) {
            JObj_AddAnimSetFrameAndRate(jobj, 3, *s->scene_models, 0.0f, 1.0f);
        } else {
            JObj_AddAnimSetFrameAndRate(jobj, 1, *s->scene_models, 0.0f, 1.0f);
        }
        JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
    }
}

static void mnSelplyAbtnThink(HSD_GObj* gobj) {
    (void*)mnGetGlobal();
    HSD_JObjAnimAll(gobj->hsd_obj);
}

void mnLoadSelplyAbtnSceneModels(void) {
    MnGlobal* g = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplyArchive(), &g->selply.abtn, "ScMenSelplyAbtn_scene_models", 0);
}

void mnCreateSelplyAbtn(s8 port, s8 pkind) {
    MnPlySceneSet* t;
    MnPlySceneSet* s;
    HSD_GObj* e;
    HSD_JObj* jobj;
    MnSelplyAbtnPanel* d;
    Vec3 pos;

    s = &mnGetGlobal()->selply.abtn;
    t = (MnPlySceneSet*)((HSD_GObj**)s + port);
    if (t->gobj[0] != NULL) {
        HSD_GObjFree(t->gobj[0]);
        t->gobj[0] = NULL;
    }
    e = mnCreateGObj((*s->scene_models)->joint, 2, 0x28);
    jobj = e->hsd_obj;
    HSD_GObj_SetupProc(e, mnSelplyAbtnThink, 1);
    mnAddAnim(jobj, *s->scene_models, 0.0f, 0.0f);
    d = mnAddElementData(e, 0xB7);
    d->port = port;
    d->pkind = pkind;
    if (pkind == 4) {
        if (port >= 2) {
            JObj_AddAnimSetFrameAndRate(jobj, 2, *s->scene_models, 0.0f, 1.0f);
        } else {
            JObj_AddAnimSetFrameAndRate(jobj, 0, *s->scene_models, 0.0f, 1.0f);
        }
    } else if (port >= 2) {
        JObj_AddAnimSetFrameAndRate(jobj, 3, *s->scene_models, 0.0f, 1.0f);
    } else {
        JObj_AddAnimSetFrameAndRate(jobj, 1, *s->scene_models, 0.0f, 1.0f);
    }
    JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
    AirRideSelect_GetCursorPos(port, 8, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    t->gobj[0] = e;
}

void mnDestroySelplyAbtn(s8 a) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selply.abtn.gobj;
    if (g[a] != NULL) {
        HSD_GObjFree(g[a]);
        g[a] = NULL;
    }
}

void mnDestroyAllSelplyAbtn(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        mnDestroySelplyAbtn(i);
    }
}
