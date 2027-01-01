#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnglobal.h"
#include "game/mnmenu.h"
#include "game/lbarchive.h"
#include "game/mnpanel.h"

void mnSelplyAbtnm2dThink(HSD_GObj* gobj) {
    (void*)mnGetGlobal();
    HSD_JObjAnimAll(gobj->hsd_obj);
}

void mnLoadSelplyAbtnm2dSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplym2dArchive(), &d->selplym2d.abtn, "ScMenSelplyAbtnm2d_scene_models", 0);
}

void mnCreateSelplyAbtnm2d(s8 port, s8 a) {
    MnPlySceneSet* s = &mnGetGlobal()->selplym2d.abtn;
    HSD_GObj** g2 = s->gobj;
    HSD_GObj* g;
    HSD_JObj* jobj;
    Vec3 pos;

    if (g2[port] != NULL) {
        HSD_GObjFree(g2[port]);
        g2[port] = NULL;
    }
    g = mnCreateElementGObj((*s->scene_models)->joint);
    jobj = g->hsd_obj;
    HSD_GObj_SetupProc(g, mnSelplyAbtnm2dThink, 1);
    JObj_AddAnimSetFrameAndRate(jobj, a, *s->scene_models, 0.0f, 1.0f);
    ((MnSelplyM2dAbtnPanel*)mnAddElementData(g, 0xC0))->port = port;
    mnGetSelplyPosm2dPos(port, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    g2[port] = g;
}

void mnDestroySelplyAbtnm2d(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selplym2d.abtn.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroyAllSelplyAbtnm2d(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        mnDestroySelplyAbtnm2d(i);
    }
}
