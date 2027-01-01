#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/mnlib.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

void mnSetSelplySpecialm2dFrame(s8 i, s8 frame) {
    MnPlySceneSet* s = &mnGetGlobal()->selplym2d.special;
    HSD_GObj* gobj = s->gobj[i];
    if (gobj != NULL) {
        ((MnSelplyM2dSpecialPanel*) gobj->user_data)->frame = frame;
        if (frame != -1) {
            JObj_AddAnimSetFrameAndRate(gobj->hsd_obj, frame, *s->scene_models, 0.0f, 1.0f);
        }
    }
}

void mnShowSelplySpecialm2d(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selplym2d.special.gobj;
    HSD_GObj* gobj;
    gobj = g[i];
    if (gobj != NULL) {
        if (((MnSelplyM2dSpecialPanel*) gobj->user_data)->frame == -1) {
            mnHideElement(gobj);
        } else {
            mnShowElement(gobj);
        }
    }
}

void mnHideSelplySpecialm2d(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selplym2d.special.gobj;
    HSD_GObj* gobj;
    gobj = g[i];
    if (gobj != NULL) {
        mnHideElement(gobj);
    }
}

void mnLoadSelplySpecialm2dSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplym2dArchive(), &d->selplym2d.special, "ScMenSelplySpecialm2d_scene_models", 0);
}

static inline void destroy(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selplym2d.special.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}
void mnDestroySelplySpecialm2d(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        destroy(i);
    }
}
