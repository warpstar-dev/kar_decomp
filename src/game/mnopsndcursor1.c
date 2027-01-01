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

void mnSetOpsndcursor1Selected(s8 selected) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->mainmenu.opsndcursor1.gobj[0];
    if (g != NULL) {
        MnMainMenuOpsndcursor1Panel* m = g->user_data;
        s32 i;
        m->selected = selected;
        for (i = 0; i < 3; i++) {
            if (i == m->sound_mode) {
                JObj_SetFrameAndRate(m->jobj[i], (s8)(selected ? 1 : 2), 0.0f);
            }
        }
    }
}

void mnSetOpsndcursor1SoundMode(s8 sound_mode) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->mainmenu.opsndcursor1.gobj[0];
    if (g != NULL) {
        MnMainMenuOpsndcursor1Panel* m = g->user_data;
        s32 i;
        s8 v;
        m->sound_mode = sound_mode;
        for (i = 0; i < 3; i++) {
            if (i == sound_mode) {
                if (m->selected != 0) {
                    v = 1;
                } else {
                    v = 2;
                }
            } else {
                v = 0;
            }
            JObj_SetFrameAndRate(m->jobj[i], v, 0.0f);
        }
    }
}

void mnShowOpsndcursor1(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->mainmenu.opsndcursor1.gobj[0] != NULL) {
        mnShowElement(d->mainmenu.opsndcursor1.gobj[0]);
    }
}

void mnHideOpsndcursor1(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->mainmenu.opsndcursor1.gobj[0] != NULL) {
        mnHideElement(d->mainmenu.opsndcursor1.gobj[0]);
    }
}

static void mnOpsndcursor1Think(HSD_GObj* g) {
    (void*)mnGetGlobal();
    HSD_JObjAnimAll(g->hsd_obj);
}

void mnLoadOpsndcursor1SceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetMainMenuArchive(), &d->mainmenu.opsndcursor1, "ScMenOpsndcursor1_scene_models", 0);
}

void mnCreateOpsndcursor1(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g;
    HSD_JObj* j;
    MnMainMenuOpsndcursor1Panel* m;

    if (d->mainmenu.opsndcursor1.gobj[0] != NULL) {
        HSD_GObjFree(d->mainmenu.opsndcursor1.gobj[0]);
        d->mainmenu.opsndcursor1.gobj[0] = NULL;
    }
    g = mnCreateGObj((*d->mainmenu.opsndcursor1.scene_models)->joint, 2, 0x50);
    j = g->hsd_obj;
    HSD_GObj_SetupProc(g, mnOpsndcursor1Think, 1);
    mnAddAnim(j, *d->mainmenu.opsndcursor1.scene_models, 0.0f, 0.0f);
    m = mnAddElementData(g, 0x14);
    m->jobj[0] = GObj_GetJObjAtIndex(g, 2);
    m->jobj[1] = GObj_GetJObjAtIndex(g, 1);
    m->jobj[2] = GObj_GetJObjAtIndex(g, 3);
    d->mainmenu.opsndcursor1.gobj[0] = g;
}

void mnDestroyOpsndcursor1(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->mainmenu.opsndcursor1.gobj[0] != NULL) {
        HSD_GObjFree(d->mainmenu.opsndcursor1.gobj[0]);
        d->mainmenu.opsndcursor1.gobj[0] = NULL;
    }
}
