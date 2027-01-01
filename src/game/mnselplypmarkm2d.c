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

void mnSetSelplyPmarkm2dKind(s8 i, s8 a, s8 b) {
    MnPlySceneSet* s = &mnGetGlobal()->selplym2d.pmark;
    HSD_GObj* gobj = s->gobj[i];
    s32 frame;
    if (gobj != NULL) {
        MnSelplyM2dPmarkPanel* it = gobj->user_data;
        it->pkind[i] = a;
        it->color[i] = b;
        switch (a) {
        case 0:
            frame = b + i * 10;
            break;
        case 1:
            frame = 40;
            break;
        case 2:
            frame = 50;
            break;
        }
        mnAddAnim(gobj->hsd_obj, *s->scene_models, frame, 0.0f);
    }
}

void mnShowSelplyPmarkm2d(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selplym2d.pmark.gobj;
    HSD_GObj* gobj;
    gobj = g[i];
    if (gobj != NULL) {
        mnShowElement(gobj);
    }
}

void mnHideSelplyPmarkm2d(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selplym2d.pmark.gobj;
    HSD_GObj* gobj;
    gobj = g[i];
    if (gobj != NULL) {
        mnHideElement(gobj);
    }
}

void mnSelplyPmarkm2dThink(HSD_GObj* gobj) {
    Vec3 pos;
    HSD_JObj* jobj;

    (void*)mnGetGlobal();
    jobj = gobj->hsd_obj;
    mnGetSelplyPosm2dPos(((MnSelplyM2dPmarkPanel*) gobj->user_data)->port, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    HSD_JObjAnimAll(jobj);
}

void mnLoadSelplyPmarkm2dSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplym2dArchive(), &d->selplym2d.pmark, "ScMenSelplyPmarkm2d_scene_models", 0);
}

void mnCreateSelplyPmarkm2d(s8 idx) {
    MnPlySceneSet* s;
    HSD_GObj* gobj;
    MnSelplyM2dPmarkPanel* it;
    s = &mnGetGlobal()->selplym2d.pmark;
    gobj = mnCreateGObj((*s->scene_models)->joint, 4, 0);
    HSD_GObj_SetupProc(gobj, mnSelplyPmarkm2dThink, 1);
    it = mnAddElementData(gobj, 0x38);
    it->port = idx;
    it->pkind[idx] = 0;
    it->color[idx] = 0;
    mnHideElement(gobj);
    s->gobj[idx] = gobj;
}

static inline void destroy(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selplym2d.pmark.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}
void mnDestroySelplyPmarkm2d(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        destroy(i);
    }
}
