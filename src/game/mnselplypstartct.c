#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnpanel.h"
#include "game/mnglobal.h"
#include "game/lbairride.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

static void mnSelplyPstartCtThink(HSD_GObj* gobj) {
    MnGlobal* d;
    HSD_JObj* jobj;
    MnSelplyCtPstartPanel* mn;

    d = mnGetGlobal();
    mn = gobj->user_data;
    jobj = gobj->hsd_obj;

    if (mn->intro_done == 0 && JObj_IsAnimPlaying(jobj) == 0) {
        mn->intro_done = 1;
        JObj_AddAnimSetFrameAndRate(jobj, 1, *d->selplyct.pstart.scene_models, 0.0f, 1.0f);
        JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
    }
    HSD_JObjAnimAll(jobj);
}

void mnLoadSelplyPstartCtSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplyCtArchive(), &d->selplyct.pstart, "ScMenSelplyPstartCt_scene_models", 0);
}

void mnLoadSelplyPstart2CtSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplyCtArchive(), &d->selplyct.pstart, "ScMenSelplyPstart2Ct_scene_models", 0);
}

void mnCreateSelplyPstartCt(void) {
    MnGlobal* d;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnSelplyCtPstartPanel* mn;

    d = mnGetGlobal();
    gobj = mnCreateGObj((*d->selplyct.pstart.scene_models)->joint, 4, 0x50);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnSelplyPstartCtThink, 1);
    JObj_AddAnimSetFrameAndRate(jobj, 0, *d->selplyct.pstart.scene_models, 0.0f, 1.0f);
    mn = mnAddElementData(gobj, 0x61);
    mn->intro_done = 0;
    d->selplyct.pstart.gobj[0] = gobj;
}

void mnDestroySelplyPstartCt(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selplyct.pstart.gobj[0] != NULL) {
        HSD_GObjFree(d->selplyct.pstart.gobj[0]);
        d->selplyct.pstart.gobj[0] = NULL;
    }
}
