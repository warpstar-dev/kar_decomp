#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/lbairride.h"
#include "game/mnglobal.h"
#include "game/mnlib.h"
#include "game/mnpanel.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

void mnCloseOpsndpanel(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->mainmenu.opsndpanel.gobj[0];
    if (gobj != NULL) {
        MnMainMenuOpsndPanel* w = gobj->user_data;
        JObj_AddAnimSetFrameAndRate(gobj->hsd_obj, 1, *d->mainmenu.opsndpanel.scene_models, 0.0f, 1.0f);
        w->state = 2;
        mnDestroySoundCursor();
        mnDestroyOpsndcursor1();
        mnDestroyOpsndcursor2();
        mnDestroyOpsndcursor3();
    }
}

static void mnOpsndpanelThink(HSD_GObj* gobj) {
    HSD_JObj* jobj;
    MnGlobal* d;
    MnMainMenuOpsndPanel* w;
    d = mnGetGlobal();
    jobj = gobj->hsd_obj;
    w = gobj->user_data;
    HSD_JObjAnimAll(jobj);
    if (w->state != 0 && JObj_IsAnimPlaying(jobj) == 0) {
        if (w->state == 2) {
            w->state = 0;
            HSD_GObjFree(d->mainmenu.opsndpanel.gobj[0]);
            d->mainmenu.opsndpanel.gobj[0] = NULL;
        } else {
            w->state = 0;
            mnShowOpsndcursor0();
            mnShowOpsndcursor1();
            mnShowOpsndcursor2();
            mnShowOpsndcursor3();
        }
    }
}

void mnLoadOpsndpanelSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetMainMenuArchive(), &d->mainmenu.opsndpanel, "ScMenOpsndpanel_scene_models", 0);
}

void mnCreateOpsndpanel(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnMainMenuOpsndPanel* w;
    if (d->mainmenu.opsndpanel.gobj[0] != NULL) {
        HSD_GObjFree(d->mainmenu.opsndpanel.gobj[0]);
        d->mainmenu.opsndpanel.gobj[0] = NULL;
    }
    gobj = mnCreateElementGObj((*d->mainmenu.opsndpanel.scene_models)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnOpsndpanelThink, 1);
    mnAddAnim(jobj, *d->mainmenu.opsndpanel.scene_models, 0.0f, 0.0f);
    w = mnAddElementData(gobj, 17);
    JObj_AddAnimSetFrameAndRate(jobj, 0, *d->mainmenu.opsndpanel.scene_models, 0.0f, 1.0f);
    w->state = 1;
    mnHideOpsndcursor0();
    mnHideOpsndcursor1();
    mnHideOpsndcursor2();
    mnHideOpsndcursor3();
    d->mainmenu.opsndpanel.gobj[0] = gobj;
}

void mnDestroyOpsndpanel(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->mainmenu.opsndpanel.gobj[0] != NULL) {
        HSD_GObjFree(d->mainmenu.opsndpanel.gobj[0]);
        d->mainmenu.opsndpanel.gobj[0] = NULL;
    }
}
