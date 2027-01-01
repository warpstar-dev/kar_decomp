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

void mnSkipResultMapIntro(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->result.map.gobj[0];
    if (gobj != NULL) {
        MnResultMapPanel* u = gobj->user_data;
        HSD_JObjReqAnim(u->intro_jobj, HSD_AObjGetEndFrame(u->intro_jobj->aobj));
        HSD_AObjSetRate(u->intro_jobj->aobj, 0.0f);
        HSD_JObjAnim(u->intro_jobj);
    }
}

void mnSetResultMapCourse(s8 course) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->result.map.gobj[0];
    if (gobj != NULL) {
        MnResultMapPanel* u = gobj->user_data;
        u->course = course;
        JObj_SetFrameAndRate(u->course_jobj, course, 0.0f);
    }
}

static void mnResultMapThink(HSD_GObj* gobj) {
    HSD_JObjAnimAll(gobj->hsd_obj);
}

void mnLoadResultMapSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResultArchive(), &d->result.map, "ScMenResultMap_scene_models", 0);
}

void mnCreateResultMap(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnResultMapPanel* u;
    gobj = mnCreateGObj((*d->result.map.scene_models)->joint, 1, 0);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnResultMapThink, 1);
    mnAddAnim(jobj, *d->result.map.scene_models, 0.0f, 0.0f);
    u = mnAddElementData(gobj, 0x67);
    u->course = 0;
    u->intro_jobj = GObj_GetJObjAtIndex(gobj, 1);
    u->course_jobj = GObj_GetJObjAtIndex(gobj, 2);
    JObj_SetFrameAndRate(u->intro_jobj, 0, 1.0f);
    d->result.map.gobj[0] = gobj;
}

void mnDestroyResultMap(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->result.map.gobj[0] != NULL) {
        HSD_GObjFree(d->result.map.gobj[0]);
        d->result.map.gobj[0] = NULL;
    }
}
