#include "types.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/lbairride.h"
#include "game/mnglobal.h"
#include "game/mnlib.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

void mnSetSelplyPanelMode(s8 a) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->selply.panel.gobj[0];
    if (gobj != NULL) {
        if (a == 0) {
            HSD_JObjClearFlagsAll(GObj_GetJObjAtIndex(gobj, 1), 0x10);
            HSD_JObjSetFlagsAll(GObj_GetJObjAtIndex(gobj, 2), 0x10);
        } else {
            HSD_JObjSetFlagsAll(GObj_GetJObjAtIndex(gobj, 1), 0x10);
            HSD_JObjClearFlagsAll(GObj_GetJObjAtIndex(gobj, 2), 0x10);
        }
    }
}

static void mnSelplyPanelThink(HSD_GObj* gobj) {
    MnGlobal* d = mnGetGlobal();
    HSD_JObj* jobj;
    s8* user;
    user = gobj->user_data;
    jobj = gobj->hsd_obj;

    if (user[0xC] == 0 && JObj_IsAnimPlaying(jobj) == 0) {
        user[0xC] = 1;
        JObj_AddAnimSetFrameAndRate(jobj, 1, *d->selply.panel.scene_models, 0.0f, 1.0f);
        JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
    }
    HSD_JObjAnimAll(jobj);
}

void mnLoadSelplyPanelSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplyArchive(), &d->selply.panel, "ScMenSelplyPanel_scene_models", 0);
}

void mnCreateSelplyPanel(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = mnCreateGObj((*d->selply.panel.scene_models)->joint, 1, 0);
    HSD_JObj* jobj = gobj->hsd_obj;
    u8* user;

    HSD_GObj_SetupProc(gobj, mnSelplyPanelThink, 1);
    JObj_AddAnimSetFrameAndRate(jobj, 0, *d->selply.panel.scene_models, 0.0f, 1.0f);
    user = mnAddElementData(gobj, 0x3F);
    user[0xC] = 0;
    d->selply.panel.gobj[0] = gobj;
}

void mnDestroySelplyPanel(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selply.panel.gobj[0] != NULL) {
        HSD_GObjFree(d->selply.panel.gobj[0]);
        d->selply.panel.gobj[0] = NULL;
    }
}
