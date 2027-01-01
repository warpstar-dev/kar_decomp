#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnlib.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/mnmenu.h"
#include "game/lbarchive.h"

void mnSetSelplyPmark2m2dKind(s8 i, s8 a, s8 b) {
    s32 v;
    MnPlySceneSet* s = &mnGetGlobal()->selplym2d.pmark2;
    HSD_GObj* g = s->gobj[i];
    if (g != NULL) {
        MnSelplyM2dPmark2Panel* d = g->user_data;
        d->pkind[i] = a;
        d->color[i] = b;
        switch (a) {
        case 0:
            v = b + i * 10;
            break;
        case 1:
            v = 40;
            break;
        case 2:
            v = 50;
            break;
        }
        mnAddAnim(g->hsd_obj, *s->scene_models, v, 0.0f);
    }
}

void mnShowSelplyPmark2m2d(s8 i) {
    MnGlobal* d = mnGetGlobal();
    if (d->selplym2d.pmark2.gobj[i] != NULL) {
        mnShowElement(d->selplym2d.pmark2.gobj[i]);
    }
}

void mnHideSelplyPmark2m2d(s8 i) {
    MnGlobal* d = mnGetGlobal();
    if (d->selplym2d.pmark2.gobj[i] != NULL) {
        mnHideElement(d->selplym2d.pmark2.gobj[i]);
    }
}

void mnSelplyPmark2m2dThink(HSD_GObj* gobj) {
    HSD_JObj* jobj;
    Vec3 pos;

    (void*)mnGetGlobal();
    jobj = gobj->hsd_obj;
    mnGetSelplyPosm2dPos(((MnSelplyM2dPmark2Panel*) gobj->user_data)->port, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    HSD_JObjAnimAll(jobj);
}

void mnLoadSelplyPmark2m2dSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplym2dArchive(), &d->selplym2d.pmark2, "ScMenSelplyPmark2m2d_scene_models", 0);
}

void mnCreateSelplyPmark2m2d(s8 port) {
    MnPlySceneSet* s = &mnGetGlobal()->selplym2d.pmark2;
    HSD_GObj* g = mnCreateGObj((*s->scene_models)->joint, 4, 0);
    MnSelplyM2dPmark2Panel* d;
    HSD_GObj_SetupProc(g, mnSelplyPmark2m2dThink, 1);
    d = mnAddElementData(g, 0xC2);
    d->port = port;
    d->pkind[port] = 0;
    d->color[port] = 0;
    mnHideElement(g);
    s->gobj[port] = g;
}

static inline void destroy(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selplym2d.pmark2.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroySelplyPmark2m2d(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        destroy(i);
    }
}
