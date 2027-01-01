#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnpanel.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

static void mnResultBgA4Think(HSD_GObj* gobj) {
    HSD_JObj* jobj;
    MnGlobal* d;
    MnResultBgA4Panel* w;
    d = mnGetGlobal();
    jobj = gobj->hsd_obj;
    w = gobj->user_data;
    HSD_JObjAnimAll(jobj);
    if (w->intro_done == 0 && JObj_IsAnimPlaying(jobj) == 0) {
        w->intro_done = 1;
        JObj_AddAnimSetFrameAndRate(jobj, 1, *d->result.bgA4.scene_models, 0.0f, 1.0f);
        JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
    }
}

static void mnResultBgB4Think(HSD_GObj* gobj) {
    HSD_JObj* jobj;
    MnGlobal* d;
    MnResultBgB4Panel* w;
    d = mnGetGlobal();
    jobj = gobj->hsd_obj;
    w = gobj->user_data;
    HSD_JObjAnimAll(jobj);
    if (w->intro_done == 0 && JObj_IsAnimPlaying(jobj) == 0) {
        w->intro_done = 1;
        JObj_AddAnimSetFrameAndRate(jobj, 1, *d->result.bgB4.scene_models, 0.0f, 1.0f);
        JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
    }
}

static inline void fa(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->result.bgA4.gobj[0];
    if (g != NULL) {
        MnResultBgA4Panel* w = g->user_data;
        HSD_JObj* jobj = g->hsd_obj;
        if (w->intro_done == 0) {
            w->intro_done = 1;
            JObj_AddAnimSetFrameAndRate(jobj, 1, *d->result.bgA4.scene_models, 0.0f, 1.0f);
            JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
        }
    }
}
static inline void fb(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->result.bgB4.gobj[0];
    if (g != NULL) {
        MnResultBgB4Panel* w = g->user_data;
        HSD_JObj* jobj = g->hsd_obj;
        if (w->intro_done == 0) {
            w->intro_done = 1;
            JObj_AddAnimSetFrameAndRate(jobj, 1, *d->result.bgB4.scene_models, 0.0f, 1.0f);
            JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
        }
    }
}
void mnSkipResult4BgIntro(void) {
    fa();
    fb();
}

void mnLoadResult4BgSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResult4Archive(), &d->result.bgA4, "ScMenResultBgA4_scene_models", 0);
    d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResult4Archive(), &d->result.bgB4, "ScMenResultBgB4_scene_models", 0);
}

static inline void ca(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_JObj* jobj;
    HSD_GObj* gobj;
    MnResultBgA4Panel* w;
    gobj = mnCreateGObj((*d->result.bgA4.scene_models)->joint, 1, 0);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnResultBgA4Think, 1);
    JObj_AddAnimSetFrameAndRate(jobj, 0, *d->result.bgA4.scene_models, 0.0f, 1.0f);
    w = mnAddElementData(gobj, 0x7D);
    w->intro_done = 0;
    d->result.bgA4.gobj[0] = gobj;
}
static inline void cb(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = mnCreateGObj((*d->result.bgB4.scene_models)->joint, 2, 0);
    HSD_JObj* jobj = gobj->hsd_obj;
    MnResultBgB4Panel* w;
    HSD_GObj_SetupProc(gobj, mnResultBgB4Think, 1);
    JObj_AddAnimSetFrameAndRate(jobj, 0, *d->result.bgB4.scene_models, 0.0f, 1.0f);
    w = mnAddElementData(gobj, 0x7E);
    w->intro_done = 0;
    d->result.bgB4.gobj[0] = gobj;
}
void mnCreateResult4Bg(void) {
    ca();
    cb();
}

static inline void da(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->result.bgA4.gobj[0] != NULL) {
        HSD_GObjFree(d->result.bgA4.gobj[0]);
        d->result.bgA4.gobj[0] = NULL;
    }
}
static inline void db(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->result.bgB4.gobj[0] != NULL) {
        HSD_GObjFree(d->result.bgB4.gobj[0]);
        d->result.bgB4.gobj[0] = NULL;
    }
}
void mnDestroyResult4Bg(void) {
    da();
    db();
}
