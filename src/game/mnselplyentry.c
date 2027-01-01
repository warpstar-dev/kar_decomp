#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnpanel.h"
#include "game/mnglobal.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

void mnSelplyEntryThink(HSD_GObj* e) {
    MnGlobal* g = mnGetGlobal();
    HSD_JObj* jobj = e->hsd_obj;
    MnSelplyEntryPanel* d = e->user_data;
    HSD_JObjAnimAll(jobj);
    if (d->intro_done == 0 && JObj_IsAnimPlaying(jobj) == 0) {
        d->intro_done = 1;
        if (d->port >= 2) {
            JObj_AddAnimSetFrameAndRate(jobj, 3, *g->selply.entry.scene_models, 0.0f, 1.0f);
        } else {
            JObj_AddAnimSetFrameAndRate(jobj, 1, *g->selply.entry.scene_models, 0.0f, 1.0f);
        }
        JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
        JObj_SetFrameAndRateTOBJ(d->player_icon, d->port, 0.0f);
    }
}

void mnLoadSelplyEntrySceneModels(void) {
    MnGlobal* g = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplyArchive(), &g->selply.entry, "ScMenSelplyEntry_scene_models", 0);
}

static inline BOOL HSD_JObjMtxIsDirty(HSD_JObj* jobj)
{
    u32 flags;
    BOOL result;
    if (jobj == NULL) {
        __assert("jobj.h", 0x25D, "jobj");
    }
    flags = jobj->flags;
    result = FALSE;
    if (!(flags & 0x800000) && (flags & 0x40)) {
        result = TRUE;
    }
    return result;
}

static inline void HSD_JObjSetMtxDirty(HSD_JObj* jobj)
{
    if (jobj != NULL && !HSD_JObjMtxIsDirty(jobj)) {
        HSD_JObjSetMtxDirtySub(jobj);
    }
}

static inline void HSD_JObjSetTranslate(HSD_JObj* jobj, Vec3* translate)
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x3A9, "jobj");
    }
    jobj->translate = *translate;
    if (!(jobj->flags & 0x02000000)) {
        HSD_JObjSetMtxDirty(jobj);
    }
}

void mnCreateSelplyEntry(s8 port, s8 b) {
    MnPlySceneSet* s;
    HSD_GObj* e;
    HSD_JObj* jobj;
    MnSelplyEntryPanel* d;
    Vec3 pos;

    s = &mnGetGlobal()->selply.entry;
    if (s->gobj[port] == NULL) {
        e = mnCreateGObj((*s->scene_models)->joint, 4, 0);
        jobj = e->hsd_obj;
        HSD_GObj_SetupProc(e, mnSelplyEntryThink, 1);
        mnAddAnim(jobj, *s->scene_models, 0.0f, 0.0f);
        d = mnAddElementData(e, 0x4E);
        d->port = port;
        d->intro_done = 0;
        d->xC = GObj_GetJObjAtIndex(e, 1);
        d->player_icon = GObj_GetJObjAtIndex(e, 2);
        if (b != 0) {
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
        JObj_SetFrameAndRateTOBJ(d->player_icon, port, 0.0f);
        AirRideSelect_GetCursorPos(port, 0, &pos);
        HSD_JObjSetTranslate(jobj, &pos);
        s->gobj[port] = e;
    }
}

void mnDestroySelplyEntry(s8 a) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selply.entry.gobj;
    if (g[a] != NULL) {
        HSD_GObjFree(g[a]);
        g[a] = NULL;
    }
}

void mnDestroyAllSelplyEntry(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        mnDestroySelplyEntry(i);
    }
}
