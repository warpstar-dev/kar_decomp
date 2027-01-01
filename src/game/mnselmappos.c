#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnpanel.h"
#include "game/lbairride.h"
#include "game/mnglobal.h"
#include "game/mnmenu.h"
#include "game/mnlib.h"
#include "game/lbarchive.h"

void mnGetSelmapPosPos(s8 i, Vec3* out) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->selmap.pos.gobj[0];
    if (g != NULL) {
        Vec3* v = ((MnSelmapPosPanel*)g->user_data)->pos;
        *out = v[i];
    }
}

static inline void updPos(HSD_GObj* g) {
    MnSelmapPosPanel* m = (MnSelmapPosPanel*)g->user_data;
    s32 i;
    for (i = 0; i < 10; i++) {
        JObj_GetWorldPosition(m->jobjs[i], NULL, &m->pos[i]);
    }
}

static void mnSelmapPosThink(HSD_GObj* g) {
    MnSelmapPosPanel* m = (MnSelmapPosPanel*)g->user_data;
    HSD_JObj* j = g->hsd_obj;

    if (m->timer >= 0) {
        if (--m->timer < 0) {
            JObj_SetAllAOBJRateByFlags(j, 0x20, 0.0f);
            fn_mnShowSelmapPanoramaAfterIntro();
            mnShowSelmapScoreAndTexts();
        }
    }
    HSD_JObjAnimAll(j);
    updPos(g);
}

void mnLoadSelmapPosSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelmapArchive(), &d->selmap.pos, "ScMenSelmapPos_scene_models", 0);
}

void mnCreateSelmapPos(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g;
    HSD_JObj* j;
    MnSelmapPosPanel* m;

    g = mnCreateElementGObj((*d->selmap.pos.scene_models)->joint);
    j = g->hsd_obj;
    HSD_GObj_SetupProc(g, mnSelmapPosThink, 1);
    mnAddAnim(j, *d->selmap.pos.scene_models, 0.0f, 1.0f);
    m = (MnSelmapPosPanel*)mnAddElementData(g, 0x22);
    m->timer = 10;
    m->jobjs[0] = GObj_GetJObjAtIndex(g, 1);
    m->jobjs[1] = GObj_GetJObjAtIndex(g, 2);
    m->jobjs[2] = GObj_GetJObjAtIndex(g, 3);
    m->jobjs[3] = GObj_GetJObjAtIndex(g, 4);
    m->jobjs[4] = GObj_GetJObjAtIndex(g, 5);
    m->jobjs[5] = GObj_GetJObjAtIndex(g, 6);
    m->jobjs[6] = GObj_GetJObjAtIndex(g, 7);
    m->jobjs[7] = GObj_GetJObjAtIndex(g, 8);
    m->jobjs[8] = GObj_GetJObjAtIndex(g, 9);
    m->jobjs[9] = GObj_GetJObjAtIndex(g, 10);
    updPos(g);
    d->selmap.pos.gobj[0] = g;
}

void mnDestroySelmapPos(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selmap.pos.gobj[0] != NULL) {
        HSD_GObjFree(d->selmap.pos.gobj[0]);
        d->selmap.pos.gobj[0] = NULL;
    }
}
