#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/mnmenu.h"
#include "game/lbairride.h"
#include "game/lbarchive.h"
#include "game/mnlib.h"

void mnGetSelplyPosm2dPos(s8 i, Vec3* out) {
    HSD_GObj* e = mnGetGlobal()->selplym2d.pos.gobj[0];
    if (e != NULL) {
        MnSelplyM2dPosPanel* d = (MnSelplyM2dPosPanel*)e->user_data;
        *out = d->pos[i];
    }
}

static inline void updatePos(HSD_GObj* e) {
    s32 i;
    MnSelplyM2dPosPanel* d = e->user_data;
    for (i = 0; i < 4; i++) {
        JObj_GetWorldPosition(d->jobjs[i], NULL, &d->pos[i]);
    }
}

void mnSelplyPosm2dThink(HSD_GObj* e) {
    HSD_JObjAnimAll(e->hsd_obj);
    updatePos(e);
}

void mnLoadSelplyPosm2dSceneModels(void) {
    MnGlobal* g = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplym2dArchive(), &g->selplym2d.pos, "ScMenSelplyPosm2d_scene_models", 0);
}

void mnCreateSelplyPosm2d(void) {
    MnGlobal* g = mnGetGlobal();
    HSD_GObj* e;
    HSD_JObj* jobj;
    MnSelplyM2dPosPanel* d;

    e = mnCreateElementGObj((*g->selplym2d.pos.scene_models)->joint);
    jobj = e->hsd_obj;
    HSD_GObj_SetupProc(e, mnSelplyPosm2dThink, 1);
    mnAddAnim(jobj, *g->selplym2d.pos.scene_models, 0.0f, 0.0f);
    d = mnAddElementData(e, 0x31);
    d->jobjs[0] = GObj_GetJObjAtIndex(e, 1);
    d->jobjs[1] = GObj_GetJObjAtIndex(e, 2);
    d->jobjs[2] = GObj_GetJObjAtIndex(e, 3);
    d->jobjs[3] = GObj_GetJObjAtIndex(e, 4);
    updatePos(e);
    g->selplym2d.pos.gobj[0] = e;
}

void mnDestroySelplyPosm2d(void) {
    MnGlobal* g = mnGetGlobal();
    if (g->selplym2d.pos.gobj[0] != NULL) {
        HSD_GObjFree(g->selplym2d.pos.gobj[0]);
        g->selplym2d.pos.gobj[0] = NULL;
    }
}
