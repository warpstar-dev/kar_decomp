#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/lbairride.h"
#include "game/lbarchive.h"
#include "game/mnlib.h"
#include "game/mnmenu.h"

void mnGetResultPos4Pos(s8 i, Vec3* out) {
    HSD_GObj* g = mnGetGlobal()->result.pos4.gobj[0];
    if (g != NULL) {
        MnResultPos4Panel* p = g->user_data;
        *out = p->pos[i];
    }
}

static inline void updatePositions(HSD_GObj* gobj) {
    s32 i;
    MnResultPos4Panel* d = gobj->user_data;
    for (i = 0; i < 4; i++) {
        JObj_GetWorldPosition(d->jobjs[i], NULL, &d->pos[i]);
    }
}

void mnResultPos4Think(HSD_GObj* g) {
    HSD_JObjAnimAll(g->hsd_obj);
    updatePositions(g);
}

void mnLoadResultPos4SceneModels(void) {
    MnGlobal* d;
    d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResult4Archive(), &d->result.pos4, "ScMenResultPos4_scene_models", 0);
}

void mnCreateResultPos4(void) {
    MnGlobal* m;
    HSD_GObj* g;
    HSD_JObj* jobj;
    MnResultPos4Panel* d;

    m = mnGetGlobal();
    g = mnCreateGObj((*m->result.pos4.scene_models)->joint, 2, 0);
    jobj = g->hsd_obj;
    HSD_GObj_SetupProc(g, mnResultPos4Think, 1);
    mnAddAnim(jobj, *m->result.pos4.scene_models, 0.0f, 1.0f);
    d = mnAddElementData(g, 0x82);
    d->jobjs[0] = GObj_GetJObjAtIndex(g, 1);
    d->jobjs[1] = GObj_GetJObjAtIndex(g, 2);
    d->jobjs[2] = GObj_GetJObjAtIndex(g, 3);
    d->jobjs[3] = GObj_GetJObjAtIndex(g, 4);
    m->result.pos4.gobj[0] = g;
    updatePositions(g);
}

void mnDestroyResultPos4(void) {
    MnGlobal* m = mnGetGlobal();
    if (m->result.pos4.gobj[0] != NULL) {
        HSD_GObjFree(m->result.pos4.gobj[0]);
        m->result.pos4.gobj[0] = NULL;
    }
}
