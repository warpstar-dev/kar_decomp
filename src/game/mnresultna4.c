#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnlib.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/mnmenu.h"
#include "game/lbarchive.h"

void mnSkipResultNa4Intro(s8 i) {
    MnGlobal* m = mnGetGlobal();
    HSD_GObj* g = m->result.na4.gobj[i];
    if (g != NULL) {
        JObj_SetFrameAndRate(g->hsd_obj, 0x23, 0.0f);
    }
}

static void mnResultNa4Think(HSD_GObj* g) {
    HSD_JObj* jobj = g->hsd_obj;
    MnResultNa4Panel* d = g->user_data;
    Vec3 pos;
    HSD_JObjAnimAll(jobj);
    mnGetResultPos4Pos(d->slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
}

void mnLoadResultNa4SceneModels(void) {
    MnGlobal* d;
    d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResult4Archive(), &d->result.na4, "ScMenResultNa4_scene_models", 0);
}

void mnCreateResultNa4(s8 slot) {
    MnPlySceneSet* m;
    MnPlySceneSet* set;
    HSD_GObj* g;
    HSD_JObj* jobj;
    MnResultNa4Panel* w;
    Vec3 pos;

    m = &mnGetGlobal()->result.na4;
    set = (MnPlySceneSet*)((u8*)m + slot * 4);
    if (set->gobj[0] != NULL) {
        HSD_GObjFree(set->gobj[0]);
        set->gobj[0] = NULL;
    }
    g = mnCreateGObj((*m->scene_models)->joint, 2, 0x1E);
    jobj = g->hsd_obj;
    HSD_GObj_SetupProc(g, mnResultNa4Think, 1);
    mnAddAnim(jobj, *m->scene_models, 0.0f, 1.0f);
    w = mnAddElementData(g, 0x87);
    w->slot = slot;
    mnGetResultPos4Pos(slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    set->gobj[0] = g;
}

static inline void destroy(s8 i) {
    MnGlobal* m = mnGetGlobal();
    HSD_GObj** g = m->result.na4.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroyResultNa4(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        destroy(i);
    }
}
