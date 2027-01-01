#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

void mnSkipResultMapm2dIntro(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->resultm2d.map.gobj[0];
    if (g != NULL) {
        MnResultM2dMapPanel* w = g->user_data;
        HSD_JObjReqAnim(w->intro_jobj, HSD_AObjGetEndFrame(w->intro_jobj->aobj));
        HSD_AObjSetRate(w->intro_jobj->aobj, 0.0f);
        HSD_JObjAnim(w->intro_jobj);
    }
}

void mnSetResultMapm2dCourse(s8 course) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->resultm2d.map.gobj[0];
    if (g != NULL) {
        MnResultM2dMapPanel* w = g->user_data;
        w->course = course;
        JObj_SetFrameAndRate(w->course_jobj, course, 0.0f);
    }
}

static void mnResultMapm2dThink(HSD_GObj* g) {
    HSD_JObjAnimAll(g->hsd_obj);
}

void mnLoadResultMapm2dSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResultm2dArchive(), &d->resultm2d.map, "ScMenResultMapm2d_scene_models", 0);
}

void mnCreateResultMapm2d(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = mnCreateGObj((*d->resultm2d.map.scene_models)->joint, 1, 0);
    HSD_JObj* jobj = g->hsd_obj;
    MnResultM2dMapPanel* w;
    HSD_GObj_SetupProc(g, mnResultMapm2dThink, 1);
    mnAddAnim(jobj, *d->resultm2d.map.scene_models, 0.0f, 0.0f);
    w = mnAddElementData(g, 0x9C);
    w->course = 0;
    w->intro_jobj = GObj_GetJObjAtIndex(g, 1);
    w->course_jobj = GObj_GetJObjAtIndex(g, 2);
    JObj_SetFrameAndRate(w->intro_jobj, 0, 1.0f);
    d->resultm2d.map.gobj[0] = g;
}

void mnDestroyResultMapm2d(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->resultm2d.map.gobj[0] != NULL) {
        HSD_GObjFree(d->resultm2d.map.gobj[0]);
        d->resultm2d.map.gobj[0] = NULL;
    }
}
