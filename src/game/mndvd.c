#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnlib.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/lbairride.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

void mnStartDvdIntro(void) {
    HSD_GObj* gobj = mnGetGlobal()->mainmenu.dvd.gobj[0];
    if (gobj != NULL) {
        MnMainMenuDvdPanel* p = gobj->user_data;
        if (!p->state) {
            p->state = 1;
            p->timer = 0;
            JObj_SetFrameAndRate(p->var_state_jobj, p->timer, 1.0f);
        }
    }
}

void mnSetDvdActive(s8 a) {
    HSD_GObj* gobj = mnGetGlobal()->mainmenu.dvd.gobj[0];
    if (gobj != NULL) {
        MnMainMenuDvdPanel* p = gobj->user_data;
        JObj_SetAllAOBJRateByFlags(p->var_loop_jobj, 0xFFFF, 0.0f);
        if (p->state == 4) {
            if (a == 1) {
                p->state = 2;
            } else {
                p->state = 3;
            }
            p->timer = 10;
            JObj_SetFrameAndRate(p->var_state_jobj, p->timer, 1.0f);
        } else if (a == 1) {
            p->state = 1;
            p->timer = 0;
            JObj_SetFrameAndRate(p->var_state_jobj, p->timer, 1.0f);
        } else if (p->state != 3) {
            p->state = 0;
            p->timer = 0;
            JObj_SetFrameAndRate(p->var_state_jobj, p->timer, 0.0f);
        }
    }
}

static void mnDvdThink(HSD_GObj* gobj) {
    MnMainMenuDvdPanel* p = gobj->user_data;
    HSD_JObjAnimAll(gobj->hsd_obj);
    switch (p->state) {
    case 0:
        break;
    case 1:
        p->timer++;
        if (p->timer >= 9) {
            JObj_SetAllAOBJRateByFlags(p->var_state_jobj, 0xFFFF, 0.0f);
            p->state = 4;
            p->timer = 0;
            JObj_SetAllAOBJRateByFlags(p->var_loop_jobj, 0xFFFF, 1.0f);
        }
        break;
    case 2:
        p->timer++;
        if (p->timer >= 19) {
            p->state = 1;
            p->timer = 0;
            JObj_SetFrameAndRate(p->var_state_jobj, p->timer, 1.0f);
        }
        break;
    case 3:
        p->timer++;
        if (p->timer >= 19) {
            JObj_SetAllAOBJRateByFlags(p->var_state_jobj, 0xFFFF, 0.0f);
            p->state = 0;
            p->timer = 0;
        }
        break;
    case 4:
        break;
    }
}

void mnLoadDvdSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetMainMenuArchive(), &d->mainmenu.dvd, "ScMenDvd_scene_models", 0);
}

void mnCreateDvd(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = mnCreateElementGObj((*d->mainmenu.dvd.scene_models)->joint);
    HSD_JObj* jobj = gobj->hsd_obj;
    MnMainMenuDvdPanel* p;
    HSD_GObj_SetupProc(gobj, mnDvdThink, 1);
    mnAddAnim(jobj, *d->mainmenu.dvd.scene_models, 0.0f, 0.0f);
    p = mnAddElementData(gobj, 8);
    p->var_state_jobj = GObj_GetJObjAtIndex(gobj, 1);
    p->var_loop_jobj = GObj_GetJObjAtIndex(gobj, 2);
    p->state = 0;
    p->timer = 0;
    JObj_SetFrameAndRate(p->var_state_jobj, 0, 0.0f);
    JObj_SetFrameAndRate(p->var_loop_jobj, 0, 0.0f);
    JObj_SetAllAOBJLoopByFlags(p->var_loop_jobj, 0xFFFF);
    d->mainmenu.dvd.gobj[0] = gobj;
}

void mnDestroyDvd(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->mainmenu.dvd.gobj[0] != NULL) {
        HSD_GObjFree(d->mainmenu.dvd.gobj[0]);
        d->mainmenu.dvd.gobj[0] = NULL;
    }
}
