#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/mnglobal.h"
#include "game/mnlib.h"
#include "game/mnpanel.h"
#include "game/lbairride.h"
#include "game/lbarchive.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnmenu.h"

void mnSkipResultBg2Intro(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->result.bg2.gobj[0];
    if (gobj != NULL) {
        HSD_JObj* jobj = gobj->hsd_obj;
        MnResultBg2Panel* o = gobj->user_data;
        if (o->intro_done == 0) {
            o->intro_done = 1;
            JObj_AddAnimSetFrameAndRate(jobj, 1, *d->result.bg2.scene_models, 0.0f, 1.0f);
            JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
        }
    }
}

static void mnResultBg2Think(HSD_GObj* gobj) {
    MnGlobal* d = mnGetGlobal();
    HSD_JObj* jobj = gobj->hsd_obj;
    MnResultBg2Panel* o = gobj->user_data;
    HSD_JObjAnimAll(jobj);
    if (o->intro_done == 0 && JObj_IsAnimPlaying(jobj) == 0) {
        o->intro_done = 1;
        JObj_AddAnimSetFrameAndRate(jobj, 1, *d->result.bg2.scene_models, 0.0f, 1.0f);
        JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
    }
}

void mnLoadResultBg2SceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResult2Archive(), &d->result.bg2, "ScMenResultBg2_scene_models", 0);
}

void mnCreateResultBg2(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = mnCreateGObj((*d->result.bg2.scene_models)->joint, 1, 0);
    HSD_JObj* jobj = gobj->hsd_obj;
    MnResultBg2Panel* o;
    HSD_GObj_SetupProc(gobj, mnResultBg2Think, 1);
    JObj_AddAnimSetFrameAndRate(jobj, 0, *d->result.bg2.scene_models, 0.0f, 1.0f);
    o = mnAddElementData(gobj, 0x71);
    o->intro_done = 0;
    d->result.bg2.gobj[0] = gobj;
}

void mnDestroyResultBg2(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->result.bg2.gobj[0] != NULL) {
        HSD_GObjFree(d->result.bg2.gobj[0]);
        d->result.bg2.gobj[0] = NULL;
    }
}
