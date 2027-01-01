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
#include "game/lbarchive.h"
#include "game/mnmenu.h"

void mnGetResultPosm2dPos(s8 i, Vec3* out) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->resultm2d.pos.gobj[0];
    if (g != NULL) {
        MnResultM2dPosPanel* w = g->user_data;
        *out = w->pos[i];
    }
}

static inline void storeJointPos(HSD_GObj* g) {
    MnResultM2dPosPanel* w = g->user_data;
    s32 j;
    for (j = 0; j < 4; j++) {
        JObj_GetWorldPosition(w->jobjs[j], NULL, &w->pos[j]);
    }
}
void mnResultPosm2dThink(HSD_GObj* g) {
    HSD_JObjAnimAll(g->hsd_obj);
    storeJointPos(g);
}

void mnLoadResultPosm2dSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResultm2dArchive(), &d->resultm2d.pos, "ScMenResultPosm2d_scene_models", 0);
}

void mnCreateResultPosm2d(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = mnCreateGObj((*d->resultm2d.pos.scene_models)->joint, 2, 0);
    HSD_JObj* jobj = g->hsd_obj;
    MnResultM2dPosPanel* w;
    HSD_GObj_SetupProc(g, mnResultPosm2dThink, 1);
    mnAddAnim(jobj, *d->resultm2d.pos.scene_models, 0.0f, 1.0f);
    w = mnAddElementData(g, 0x9E);
    w->jobjs[0] = GObj_GetJObjAtIndex(g, 1);
    w->jobjs[1] = GObj_GetJObjAtIndex(g, 2);
    w->jobjs[2] = GObj_GetJObjAtIndex(g, 3);
    w->jobjs[3] = GObj_GetJObjAtIndex(g, 4);
    d->resultm2d.pos.gobj[0] = g;
    storeJointPos(g);
}

void mnDestroyResultPosm2d(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->resultm2d.pos.gobj[0] != NULL) {
        HSD_GObjFree(d->resultm2d.pos.gobj[0]);
        d->resultm2d.pos.gobj[0] = NULL;
    }
}
