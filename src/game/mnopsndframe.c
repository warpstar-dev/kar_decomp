#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnpanel.h"
#include "game/lbairride.h"
#include "game/mnglobal.h"
#include "game/mnlib.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

void mnCloseSoundOptionSelection(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->mainmenu.opsndframe.gobj[0];
    if (g != NULL) {
        MnMainMenuOpsndframePanel* m = g->user_data;
        JObj_AddAnimSetFrameAndRate(g->hsd_obj, 1, *d->mainmenu.opsndframe.scene_models, 0.0f, 1.0f);
        m->state = 2;
    }
}

static void mnSoundOptionSelectionThink(HSD_GObj* g) {
    MnGlobal* d = mnGetGlobal();
    HSD_JObj* j = g->hsd_obj;
    MnMainMenuOpsndframePanel* m = g->user_data;

    HSD_JObjAnimAll(j);
    if (m->state != 0 && JObj_IsAnimPlaying(j) == 0) {
        if (m->state == 2) {
            m->state = 0;
            HSD_GObjFree(d->mainmenu.opsndframe.gobj[0]);
            d->mainmenu.opsndframe.gobj[0] = NULL;
        } else {
            m->state = 0;
        }
    }
}

void mnLoadOpsndframeSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetMainMenuArchive(), &d->mainmenu.opsndframe, "ScMenOpsndframe_scene_models", 0);
}

void mnCreateSoundOptionSelection(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g;
    HSD_JObj* j;
    MnMainMenuOpsndframePanel* m;

    if (d->mainmenu.opsndframe.gobj[0] != NULL) {
        HSD_GObjFree(d->mainmenu.opsndframe.gobj[0]);
        d->mainmenu.opsndframe.gobj[0] = NULL;
    }
    g = mnCreateGObj((*d->mainmenu.opsndframe.scene_models)->joint, 2, 0x50);
    j = g->hsd_obj;
    HSD_GObj_SetupProc(g, mnSoundOptionSelectionThink, 1);
    mnAddAnim(j, *d->mainmenu.opsndframe.scene_models, 0.0f, 0.0f);
    m = mnAddElementData(g, 0x13);
    JObj_AddAnimSetFrameAndRate(j, 0, *d->mainmenu.opsndframe.scene_models, 0.0f, 1.0f);
    m->state = 1;
    d->mainmenu.opsndframe.gobj[0] = g;
}

void mnDestroySoundOptionSelection(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->mainmenu.opsndframe.gobj[0] != NULL) {
        HSD_GObjFree(d->mainmenu.opsndframe.gobj[0]);
        d->mainmenu.opsndframe.gobj[0] = NULL;
    }
}
