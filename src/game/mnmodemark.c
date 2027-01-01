#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/mnmenu.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"

void mnMarkAnimProc(HSD_GObj* gobj) {
    HSD_JObjAnimAll(gobj->hsd_obj);
}

void mnLoadModeMarkSceneModels(void) {
    DynamicModelDesc*** p = mnGetGlobal()->mainmenu.mark_models;
    struct HSD_Archive** arch = mnGetMainMenuArchive();
    lbArchive_LoadSections(*arch, &p[0], "ScMenMarkAr_scene_models\0\0\0", 0);
    lbArchive_LoadSections(*arch, &p[1], "ScMenMarkUr_scene_models\0\0\0", 0);
    lbArchive_LoadSections(*arch, &p[2], "ScMenMarkCt_scene_models\0\0\0\0\0\0\0", 0);
}

void mnCreateMarkAr(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    if (d->mainmenu.mark_gobj != NULL) {
        HSD_GObjFree(d->mainmenu.mark_gobj);
        d->mainmenu.mark_gobj = NULL;
    }
    gobj = mnCreateElementGObj((*d->mainmenu.mark_models[0])->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnMarkAnimProc, 1);
    mnAddAnim(jobj, *d->mainmenu.mark_models[0], 0.0f, 1.0f);
    mnAddElementData(gobj, 2);
    d->mainmenu.mark_gobj = gobj;
}

void mnCreateMarkUr(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    if (d->mainmenu.mark_gobj != NULL) {
        HSD_GObjFree(d->mainmenu.mark_gobj);
        d->mainmenu.mark_gobj = NULL;
    }
    gobj = mnCreateElementGObj((*d->mainmenu.mark_models[1])->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnMarkAnimProc, 1);
    mnAddAnim(jobj, *d->mainmenu.mark_models[1], 0.0f, 1.0f);
    mnAddElementData(gobj, 2);
    d->mainmenu.mark_gobj = gobj;
}

void mnCreateMarkCt(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    if (d->mainmenu.mark_gobj != NULL) {
        HSD_GObjFree(d->mainmenu.mark_gobj);
        d->mainmenu.mark_gobj = NULL;
    }
    gobj = mnCreateElementGObj((*d->mainmenu.mark_models[2])->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnMarkAnimProc, 1);
    mnAddAnim(jobj, *d->mainmenu.mark_models[2], 0.0f, 1.0f);
    mnAddElementData(gobj, 2);
    d->mainmenu.mark_gobj = gobj;
}

void mnDestroyModeMark(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->mainmenu.mark_gobj != NULL) {
        HSD_GObjFree(d->mainmenu.mark_gobj);
        d->mainmenu.mark_gobj = NULL;
    }
}
