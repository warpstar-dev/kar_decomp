#include "types.h"
#include "game/mnpanel.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/mnlib.h"
#include "game/mnglobal.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/lbairride.h"
#include "game/lbarchive.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnmenu.h"

void mnSkipResultMap2Intro(void) {
    HSD_GObj* gobj = mnGetGlobal()->result.map2.gobj[0];
    if (gobj != NULL) {
        MnResultMap2Panel* o = gobj->user_data;
        HSD_JObjReqAnim(o->intro_jobj, HSD_AObjGetEndFrame(o->intro_jobj->aobj));
        HSD_AObjSetRate(o->intro_jobj->aobj, 0.0f);
        HSD_JObjAnim(o->intro_jobj);
    }
}

void mnSetResultMap2Course(s8 course) {
    HSD_GObj* gobj = mnGetGlobal()->result.map2.gobj[0];
    if (gobj != NULL) {
        MnResultMap2Panel* o = gobj->user_data;
        o->course = course;
        JObj_SetFrameAndRate(o->course_jobj, course, 0.0f);
    }
}

static void mnResultMap2Think(HSD_GObj* gobj) {
    HSD_JObjAnimAll(gobj->hsd_obj);
}

void mnLoadResultMap2SceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResult2Archive(), &d->result.map2, "ScMenResultMap2_scene_models", 0);
}

void mnCreateResultMap2(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = mnCreateGObj((*d->result.map2.scene_models)->joint, 1, 0);
    HSD_JObj* jobj = gobj->hsd_obj;
    MnResultMap2Panel* o;
    HSD_GObj_SetupProc(gobj, mnResultMap2Think, 1);
    mnAddAnim(jobj, *d->result.map2.scene_models, 0.0f, 0.0f);
    o = mnAddElementData(gobj, 0x72);
    o->course = 0;
    o->intro_jobj = GObj_GetJObjAtIndex(gobj, 1);
    o->course_jobj = GObj_GetJObjAtIndex(gobj, 2);
    JObj_SetFrameAndRate(o->intro_jobj, 0, 1.0f);
    d->result.map2.gobj[0] = gobj;
}

void mnDestroyResultMap2(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->result.map2.gobj[0] != NULL) {
        HSD_GObjFree(d->result.map2.gobj[0]);
        d->result.map2.gobj[0] = NULL;
    }
}
