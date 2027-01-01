#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/mnmenu.h"
#include "game/lbarchive.h"

void mnGetResultRposCtPos(s8 i, Vec3* out) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->resultct.rpos.gobj[0];
    if (g != NULL) {
        MnResultCtRposPanel* w = g->user_data;
        *out = w->pos[i];
    }
}

static inline void storeJointPosJ(HSD_GObj* g) {
    MnResultCtRposPanel* w = g->user_data;
    s32 j;
    for (j = 0; j < 4; j++) {
        JObj_GetWorldPosition(w->jobjs[j], NULL, &w->pos[j]);
    }
}
void mnResultRposCtThink(HSD_GObj* g) {
    HSD_JObjAnimAll(g->hsd_obj);
    storeJointPosJ(g);
}

void mnLoadResultRposCtSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResultCtArchive(), &d->resultct.rpos, "ScMenResultRposCt_scene_models", 0);
}

static inline void storeJointPos(HSD_GObj* gobj) {
    MnResultCtRposPanel* u = gobj->user_data;
    s32 i;
    for (i = 0; i < 4; i++) {
        JObj_GetWorldPosition(u->jobjs[i], NULL, &u->pos[i]);
    }
}

void mnCreateResultRposCt(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnResultCtRposPanel* u;
    gobj = mnCreateGObj((*d->resultct.rpos.scene_models)->joint, 2, 0);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnResultRposCtThink, 1);
    mnAddAnim(jobj, *d->resultct.rpos.scene_models, 0.0f, 1.0f);
    u = mnAddElementData(gobj, 0x8D);
    u->jobjs[0] = GObj_GetJObjAtIndex(gobj, 1);
    u->jobjs[1] = GObj_GetJObjAtIndex(gobj, 2);
    u->jobjs[2] = GObj_GetJObjAtIndex(gobj, 3);
    u->jobjs[3] = GObj_GetJObjAtIndex(gobj, 4);
    d->resultct.rpos.gobj[0] = gobj;
    storeJointPos(gobj);
}

void mnDestroyResultRposCt(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->resultct.rpos.gobj[0] != NULL) {
        HSD_GObjFree(d->resultct.rpos.gobj[0]);
        d->resultct.rpos.gobj[0] = NULL;
    }
}
