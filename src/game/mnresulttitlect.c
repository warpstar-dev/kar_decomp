#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

void mnSkipResultTitleCtIntro(void) {
    HSD_GObj* g = mnGetGlobal()->resultct.title.gobj[0];
    if (g != NULL) {
        MnResultCtTitlePanel* w = g->user_data;
        HSD_JObjReqAnim(w->intro_jobj, 19.0f);
        HSD_AObjSetRate(w->intro_jobj->aobj, 0.0f);
        HSD_JObjAnim(w->intro_jobj);
    }
}

void mnSetResultTitleCtStadium(s8 stadium) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->resultct.title.gobj[0];
    if (g != NULL) {
        MnResultCtTitlePanel* w = g->user_data;
        w->stadium = stadium;
        JObj_SetFrameAndRate(w->stadium_jobj, stadium, 0.0f);
    }
}

void mnResultTitleCtThink(HSD_GObj* g) {
    HSD_JObjAnimAll(g->hsd_obj);
}

void mnLoadResultTitleCtSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResultCtArchive(), &d->resultct.title, "ScMenResultTitleCt_scene_models", 0);
}

void mnCreateResultTitleCt(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = mnCreateGObj((*d->resultct.title.scene_models)->joint, 2, 0);
    HSD_JObj* jobj = gobj->hsd_obj;
    MnResultCtTitlePanel* p;
    HSD_GObj_SetupProc(gobj, mnResultTitleCtThink, 1);
    JObj_AddAnimSetFrameAndRate(jobj, 0, *d->resultct.title.scene_models, 0.0f, 0.0f);
    p = mnAddElementData(gobj, 0x91);
    p->stadium = 0;
    p->intro_jobj = GObj_GetJObjAtIndex(gobj, 1);
    p->stadium_jobj = GObj_GetJObjAtIndex(gobj, 2);
    HSD_AObjSetRate(p->intro_jobj->aobj, 1.0f);
    d->resultct.title.gobj[0] = gobj;
}

void fn_mnCreateResult4TitleCt(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = mnCreateGObj((*d->resultct.title.scene_models)->joint, 2, 0);
    HSD_JObj* jobj = gobj->hsd_obj;
    MnResultCtTitlePanel* p;
    HSD_GObj_SetupProc(gobj, mnResultTitleCtThink, 1);
    JObj_AddAnimSetFrameAndRate(jobj, 1, *d->resultct.title.scene_models, 0.0f, 0.0f);
    p = mnAddElementData(gobj, 0x91);
    p->stadium = 0;
    p->intro_jobj = GObj_GetJObjAtIndex(gobj, 1);
    p->stadium_jobj = GObj_GetJObjAtIndex(gobj, 2);
    HSD_AObjSetRate(p->intro_jobj->aobj, 1.0f);
    d->resultct.title.gobj[0] = gobj;
}

void mnDestroyResultTitleCt(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->resultct.title.gobj[0] != NULL) {
        HSD_GObjFree(d->resultct.title.gobj[0]);
        d->resultct.title.gobj[0] = NULL;
    }
}
