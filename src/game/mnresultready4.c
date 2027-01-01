#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnpanel.h"
#include "game/mnmenu.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"

void mnResultReady4Think(HSD_GObj* g) {
    HSD_JObj* jobj = g->hsd_obj;
    MnResultReady4Panel* d = g->user_data;
    Vec3 pos;
    HSD_JObjAnimAll(jobj);
    mnGetResultPos4Pos(d->slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
}

void mnLoadResultReady4SceneModels(void) {
    MnGlobal* d;
    d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResult4Archive(), &d->result.ready4, "ScMenResultReady4_scene_models", 0);
}

void mnCreateResultReady4(s8 slot) {
    MnPlySceneSet* m;
    MnPlySceneSet* set;
    HSD_GObj* g;
    HSD_JObj* jobj;
    MnResultReady4Panel* w;
    Vec3 pos;

    m = &mnGetGlobal()->result.ready4;
    set = (MnPlySceneSet*)((u8*)m + slot * 4);
    if (set->gobj[0] != NULL) {
        HSD_GObjFree(set->gobj[0]);
        set->gobj[0] = NULL;
    }
    g = mnCreateGObj((*m->scene_models)->joint, 2, 0x50);
    jobj = g->hsd_obj;
    HSD_GObj_SetupProc(g, mnResultReady4Think, 1);
    mnAddAnim(jobj, *m->scene_models, 0.0f, 1.0f);
    w = mnAddElementData(g, 0x83);
    w->slot = slot;
    mnGetResultPos4Pos(slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    set->gobj[0] = g;
}

void mnDestroyResultReady4(s8 i) {
    MnGlobal* m = mnGetGlobal();
    HSD_GObj** g = m->result.ready4.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroyAllResultReady4(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        mnDestroyResultReady4(i);
    }
}
