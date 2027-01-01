#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnlib.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/lbairride.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

static void mnSelstadiumBgThink(HSD_GObj* gobj) {
    MnGlobal* p = mnGetGlobal();
    HSD_JObj* jobj = gobj->hsd_obj;
    MnSelstadiumBgPanel* d = gobj->user_data;

    if (d->state == 0 && JObj_IsAnimPlaying(jobj) == 0) {
        JObj_AddAnimSetFrameAndRate(jobj, 1, *p->selstadium.bg.scene_models, 0.0f, 1.0f);
        d->state = 1;
        JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
    }
    HSD_JObjAnimAll(jobj);
}

void mnLoadSelstadiumBgSceneModels(void) {
    MnGlobal* p = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelstadiumArchive(), &p->selstadium.bg, "ScMenSelstadiumBg_scene_models", 0);
}

void mnCreateSelstadiumBg(void) {
    MnGlobal* p;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    u8* d;

    p = mnGetGlobal();
    gobj = mnCreateElementGObj((*p->selstadium.bg.scene_models)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnSelstadiumBgThink, 1);
    JObj_AddAnimSetFrameAndRate(jobj, 0, *p->selstadium.bg.scene_models, 0.0f, 1.0f);
    d = mnAddElementData(gobj, 0x19);
    d[0xC] = 0;
    p->selstadium.bg.gobj[0] = gobj;
}

void mnDestroySelstadiumBg(void) {
    MnGlobal* p = mnGetGlobal();
    if (p->selstadium.bg.gobj[0] != NULL) {
        HSD_GObjFree(p->selstadium.bg.gobj[0]);
        p->selstadium.bg.gobj[0] = NULL;
    }
}
