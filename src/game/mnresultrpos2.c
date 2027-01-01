#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/mnpanel.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"
#include "sysdolphin/baselib/aobj.h"
#include "game/mnmenu.h"

static inline void upd(HSD_GObj* g) {
    MnResultRpos2Panel* w = g->user_data;
    s32 i;
    for (i = 0; i < 4; i++) {
        JObj_GetWorldPosition(w->jobjs[i], NULL, &w->pos[i]);
    }
}
void mnSkipResultRpos2Intro(void) {
    HSD_GObj* g = mnGetGlobal()->result.rpos2.gobj[0];
    s32 i;
    MnResultRpos2Panel* w;
    if (g != NULL) {
        w = g->user_data;
        for (i = 0; i < 4; i++) {
            JObj_SetFrameAndRate(w->jobjs[i], (s32)HSD_AObjGetEndFrame(w->jobjs[i]->aobj), 0.0f);
        }
        upd(g);
    }
}

void mnGetResultRpos2Pos(s8 i, Vec3* out) {
    HSD_GObj* g = mnGetGlobal()->result.rpos2.gobj[0];
    if (g != NULL) {
        MnResultRpos2Panel* w = g->user_data;
        *out = w->pos[i];
    }
}

static void mnResultRpos2Think(HSD_GObj* gobj) {
    HSD_JObjAnimAll(gobj->hsd_obj);
    upd(gobj);
}

void mnLoadResultRpos2SceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResult2Archive(), &d->result.rpos2, "ScMenResultRpos2_scene_models", 0);
}

void mnCreateResultRpos2(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = mnCreateGObj((*d->result.rpos2.scene_models)->joint, 2, 0);
    HSD_JObj* jobj = gobj->hsd_obj;
    MnResultRpos2Panel* w;
    HSD_GObj_SetupProc(gobj, mnResultRpos2Think, 1);
    mnAddAnim(jobj, *d->result.rpos2.scene_models, 0.0f, 1.0f);
    w = mnAddElementData(gobj, 0x7A);
    w->jobjs[0] = GObj_GetJObjAtIndex(gobj, 1);
    w->jobjs[1] = GObj_GetJObjAtIndex(gobj, 2);
    w->jobjs[2] = GObj_GetJObjAtIndex(gobj, 3);
    w->jobjs[3] = GObj_GetJObjAtIndex(gobj, 4);
    d->result.rpos2.gobj[0] = gobj;
    upd(gobj);
}

void mnDestroyResultRpos2(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->result.rpos2.gobj[0] != NULL) {
        HSD_GObjFree(d->result.rpos2.gobj[0]);
        d->result.rpos2.gobj[0] = NULL;
    }
}
