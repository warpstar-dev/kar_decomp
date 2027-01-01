#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/mnmenu.h"
#include "game/lbarchive.h"

void mnShowResultStarm2d(s8 i) {
    MnGlobal* t = mnGetGlobal();
    if (t->resultm2d.star.gobj[i] != NULL) {
        mnShowElement(t->resultm2d.star.gobj[i]);
    }
}

void mnHideResultStarm2d(s8 i) {
    MnGlobal* t = mnGetGlobal();
    if (t->resultm2d.star.gobj[i] != NULL) {
        mnHideElement(t->resultm2d.star.gobj[i]);
    }
}

void mnResultStarm2dThink(HSD_GObj* gobj) {
    HSD_JObj* jobj = gobj->hsd_obj;
    MnResultM2dStarPanel* w = gobj->user_data;
    Vec3 pos;
    HSD_JObjAnimAll(jobj);
    mnGetResultPosm2dPos(w->slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
}

void mnLoadResultStarm2dSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResultm2dArchive(), &d->resultm2d.star, "ScMenResultStarm2d_scene_models", 0);
}

void mnCreateResultStarm2d(s8 slot) {
    MnSceneSet4* s = &mnGetGlobal()->resultm2d.star;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnResultM2dStarPanel* w;
    Vec3 pos;

    gobj = mnCreateGObj((*s->scene_models)->joint, 2, 0);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnResultStarm2dThink, 1);
    mnAddAnim(jobj, *s->scene_models, 0.0f, 0.0f);
    w = mnAddElementData(gobj, 0xA1);
    w->slot = slot;
    mnGetResultPosm2dPos(slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    s->gobj[slot] = gobj;
    mnHideElement(gobj);
}

static inline void clear(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->resultm2d.star.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}
void mnDestroyResultStarm2d(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        clear(i);
    }
}
