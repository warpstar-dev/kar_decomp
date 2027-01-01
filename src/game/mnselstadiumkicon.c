#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

void mnShowSelstadiumKicon(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->selstadium.kicon.gobj[0];
    if (gobj != NULL && ((MnSelstadiumKiconPanel*)gobj->user_data)->kind != -1) {
        mnShowElement(gobj);
    }
}

void mnSetSelstadiumKiconKind(s8 kind, s8 color) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->selstadium.kicon.gobj[0];
    if (gobj != NULL) {
        MnSelstadiumKiconPanel* u = gobj->user_data;
        u->kind = kind;
        u->color = color;
        if (kind == -1) {
            mnHideElement(gobj);
        } else {
            mnShowElement(gobj);
            mnAddAnim(gobj->hsd_obj, *d->selstadium.kicon.scene_models, kind * 10 + color, 0.0f);
        }
    }
}

void mnHideSelstadiumKicon(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selstadium.kicon.gobj[0] != NULL) {
        mnHideElement(d->selstadium.kicon.gobj[0]);
    }
}

static void mnSelstadiumKiconThink(HSD_GObj* gobj) {
    HSD_JObjAnimAll(gobj->hsd_obj);
}

void mnLoadSelstadiumKiconSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelstadiumArchive(), &d->selstadium.kicon, "ScMenSelstadiumKicon_scene_models", 0);
}

void mnCreateSelstadiumKicon(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnSelstadiumKiconPanel* u;
    gobj = mnCreateElementGObj((*d->selstadium.kicon.scene_models)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnSelstadiumKiconThink, 1);
    mnAddAnim(jobj, *d->selstadium.kicon.scene_models, 0.0f, 0.0f);
    u = mnAddElementData(gobj, 0xB6);
    u->kind = 0;
    u->color = 0;
    d->selstadium.kicon.gobj[0] = gobj;
}

void mnDestroySelstadiumKicon(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selstadium.kicon.gobj[0] != NULL) {
        HSD_GObjFree(d->selstadium.kicon.gobj[0]);
        d->selstadium.kicon.gobj[0] = NULL;
    }
}
