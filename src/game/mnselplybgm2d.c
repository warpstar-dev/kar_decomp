#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnmenu.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"
#include "game/mnlib.h"

void mnSelplyBgm2dThink(HSD_GObj* gobj) {
    HSD_JObjAnimAll(gobj->hsd_obj);
}

void mnLoadSelplyBgm2dSceneModels(void) {
    MnGlobal* g = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplym2dArchive(), &g->selplym2d.bg, "ScMenSelplyBgm2d_scene_models", 0);
}

void mnCreateSelplyBgm2d(void) {
    MnGlobal* g = mnGetGlobal();
    HSD_GObj* e;
    HSD_JObj* jobj;

    e = mnCreateGObj((*g->selplym2d.bg.scene_models)->joint, 1, 0);
    jobj = e->hsd_obj;
    HSD_GObj_SetupProc(e, mnSelplyBgm2dThink, 1);
    mnAddAnim(jobj, *g->selplym2d.bg.scene_models, 0.0f, 1.0f);
    mnAddElementData(e, 0x2D);
    g->selplym2d.bg.gobj[0] = e;
}

void mnDestroySelplyBgm2d(void) {
    MnGlobal* g = mnGetGlobal();
    if (g->selplym2d.bg.gobj[0] != NULL) {
        HSD_GObjFree(g->selplym2d.bg.gobj[0]);
        g->selplym2d.bg.gobj[0] = NULL;
    }
}
