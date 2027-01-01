#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/mnpanel.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

void mnSkipResultMap4Intro(void) {
    HSD_GObj* g = mnGetGlobal()->result.map4.gobj[0];
    if (g != NULL) {
        MnResultMap4Panel* w = g->user_data;
        HSD_JObjReqAnim(w->intro_jobj, HSD_AObjGetEndFrame(w->intro_jobj->aobj));
        HSD_AObjSetRate(w->intro_jobj->aobj, 0.0f);
        HSD_JObjAnim(w->intro_jobj);
    }
}

void mnSetResultMap4Course(s8 course) {
    HSD_GObj* g = mnGetGlobal()->result.map4.gobj[0];
    if (g != NULL) {
        MnResultMap4Panel* w = g->user_data;
        w->course = course;
        JObj_SetFrameAndRate(w->course_jobj, course, 0.0f);
    }
}

static void mnResultMap4Think(HSD_GObj* gobj) {
    HSD_JObjAnimAll(gobj->hsd_obj);
}

void mnLoadResultMap4SceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResult4Archive(), &d->result.map4, "ScMenResultMap4_scene_models", 0);
}

void mnCreateResultMap4(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnResultMap4Panel* w;
    gobj = mnCreateGObj((*d->result.map4.scene_models)->joint, 1, 0);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnResultMap4Think, 1);
    mnAddAnim(jobj, *d->result.map4.scene_models, 0.0f, 0.0f);
    w = mnAddElementData(gobj, 0x7F);
    w->course = 0;
    w->intro_jobj = GObj_GetJObjAtIndex(gobj, 1);
    w->course_jobj = GObj_GetJObjAtIndex(gobj, 2);
    JObj_SetFrameAndRate(w->intro_jobj, 0, 1.0f);
    d->result.map4.gobj[0] = gobj;
}

void mnDestroyResultMap4(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->result.map4.gobj[0] != NULL) {
        HSD_GObjFree(d->result.map4.gobj[0]);
        d->result.map4.gobj[0] = NULL;
    }
}
