#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnglobal.h"
#include "game/lbairride.h"
#include "game/mnlib.h"
#include "game/mnpanel.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

static void mnSelplyEntryCtThink(HSD_GObj* gobj) {
    MnGlobal* d;
    HSD_JObj* jobj;
    MnSelplyCtEntryPanel* mn;

    d = mnGetGlobal();
    jobj = gobj->hsd_obj;
    mn = gobj->user_data;
    HSD_JObjAnimAll(jobj);
    if (mn->intro_done == 0 && JObj_IsAnimPlaying(jobj) == 0) {
        mn->intro_done = 1;
        if (mn->port >= 2) {
            JObj_AddAnimSetFrameAndRate(jobj, 3, *d->selplyct.entry.scene_models, 0.0f, 1.0f);
        } else {
            JObj_AddAnimSetFrameAndRate(jobj, 1, *d->selplyct.entry.scene_models, 0.0f, 1.0f);
        }
        JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
        JObj_SetFrameAndRateTOBJ(mn->player_icon, mn->port, 0.0f);
    }
}

void mnLoadSelplyEntryCtSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplyCtArchive(), &d->selplyct.entry, "ScMenSelplyEntryCt_scene_models", 0);
}

void mnCreateSelplyEntryCt(s8 idx, s8 arg1) {
    Vec3 pos;
    MnPlySceneSet* s;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnSelplyCtEntryPanel* mn;

    s = &mnGetGlobal()->selplyct.entry;
    if (s->gobj[idx] == NULL) {
        gobj = mnCreateGObj((*s->scene_models)->joint, 4, 0);
        jobj = gobj->hsd_obj;
        HSD_GObj_SetupProc(gobj, mnSelplyEntryCtThink, 1);
        mnAddAnim(jobj, *s->scene_models, 0.0f, 0.0f);
        mn = mnAddElementData(gobj, 0x62);
        mn->port = idx;
        mn->intro_done = 0;
        mn->xC = GObj_GetJObjAtIndex(gobj, 1);
        mn->player_icon = GObj_GetJObjAtIndex(gobj, 2);
        if (arg1 != 0) {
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
        JObj_SetFrameAndRateTOBJ(mn->player_icon, idx, 0.0f);
        CitySelect_GetCursorPos(idx, 0, &pos);
        HSD_JObjSetTranslate(jobj, &pos);
        s->gobj[idx] = gobj;
    }
}

void mnDestroySelplyEntryCt(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selplyct.entry.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroyAllSelplyEntryCt(void) {
    s32 i;

    for (i = 0; i < 4; i++) {
        mnDestroySelplyEntryCt(i);
    }
}
