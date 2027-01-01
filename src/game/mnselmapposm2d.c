#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/lbairride.h"
#include "game/mnmenu.h"
#include "game/lbarchive.h"
#include "game/mnlib.h"
#include "game/gmmain.h"

void mnGetSelmapPosm2dPos(s8 i, Vec3* out) {
    HSD_GObj* gobj = mnGetGlobal()->selmapm2d.pos.gobj[0];
    if (gobj != NULL) {
        MnSelmapM2dPosPanel* u = gobj->user_data;
        *out = u->pos[i];
        if (DbIsExpoBuild != 0) {
            out->x -= 5.0f;
        }
    }
}

static inline void updatePos(HSD_GObj* gobj) {
    MnSelmapM2dPosPanel* u = gobj->user_data;
    s32 i;
    for (i = 0; i < 10; i++) {
        JObj_GetWorldPosition(u->jobjs[i], NULL, &u->pos[i]);
    }
}

void mnSelmapPosm2dThink(HSD_GObj* gobj) {
    MnSelmapM2dPosPanel* u = gobj->user_data;
    HSD_JObj* jobj = gobj->hsd_obj;

    if (u->timer >= 0) {
        if (--u->timer < 0) {
            JObj_SetAllAOBJRateByFlags(jobj, 0x20, 0.0f);
            fn_mnShowSelmapPanoramam2dAfterIntro();
            mnShowSelmapScorem2dAndTexts();
        }
    }
    HSD_JObjAnimAll(jobj);
    updatePos(gobj);
}

void mnLoadSelmapPosm2dSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelmapm2dArchive(), &d->selmapm2d.pos, "ScMenSelmapPosm2d_scene_models", 0);
}

void mnCreateSelmapPosm2d(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = mnCreateElementGObj((*d->selmapm2d.pos.scene_models)->joint);
    HSD_JObj* jobj = gobj->hsd_obj;
    MnSelmapM2dPosPanel* u;

    HSD_GObj_SetupProc(gobj, mnSelmapPosm2dThink, 1);
    mnAddAnim(jobj, *d->selmapm2d.pos.scene_models, 0.0f, 1.0f);
    u = mnAddElementData(gobj, 0x29);
    u->timer = 10;
    u->jobjs[0] = GObj_GetJObjAtIndex(gobj, 1);
    u->jobjs[1] = GObj_GetJObjAtIndex(gobj, 2);
    u->jobjs[2] = GObj_GetJObjAtIndex(gobj, 3);
    u->jobjs[3] = GObj_GetJObjAtIndex(gobj, 4);
    u->jobjs[4] = GObj_GetJObjAtIndex(gobj, 5);
    u->jobjs[5] = GObj_GetJObjAtIndex(gobj, 6);
    u->jobjs[6] = GObj_GetJObjAtIndex(gobj, 7);
    u->jobjs[7] = GObj_GetJObjAtIndex(gobj, 8);
    u->jobjs[8] = GObj_GetJObjAtIndex(gobj, 9);
    updatePos(gobj);
    d->selmapm2d.pos.gobj[0] = gobj;
}

void mnDestroySelmapPosm2d(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selmapm2d.pos.gobj[0] != NULL) {
        HSD_GObjFree(d->selmapm2d.pos.gobj[0]);
        d->selmapm2d.pos.gobj[0] = NULL;
    }
}
