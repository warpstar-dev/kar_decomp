#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/mnmenu.h"
#include "game/lbarchive.h"

void mnSetOprumonoff(s8 i, s8 rumble) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->mainmenu.oprumonoff.gobj[i];
    if (gobj != NULL) {
        MnMainMenuOprumonoffPanel* w = gobj->user_data;
        w->rumble = rumble;
        JObj_SetFrameAndRate(gobj->hsd_obj, w->rumble, 0.0f);
    }
}

static void mnOprumonoffThink(HSD_GObj* gobj) {
    MnMainMenuOprumonoffPanel* w;
    HSD_JObj* jobj;
    Vec3 pos;
    jobj = gobj->hsd_obj;
    w = gobj->user_data;
    HSD_JObjAnimAll(jobj);
    mnGetOprumpanelPos(w->port, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
}

void mnLoadOprumonoffSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetMainMenuArchive(), &d->mainmenu.oprumonoff, "ScMenOprumonoff_scene_models", 0);
}

void mnCreateOprumonoff(s8 port) {
    MnMainMenuOprumonoffPanel* w;
    MnPlySceneSet* s = &mnGetGlobal()->mainmenu.oprumonoff;
    HSD_GObj* gobj = mnCreateElementGObj((*s->scene_models)->joint);
    HSD_JObj* jobj = gobj->hsd_obj;
    Vec3 pos;

    HSD_GObj_SetupProc(gobj, mnOprumonoffThink, 1);
    mnAddAnim(jobj, *s->scene_models, 0.0f, 0.0f);
    w = mnAddElementData(gobj, 16);
    w->port = port;
    mnGetOprumpanelPos(w->port, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    s->gobj[port] = gobj;
}

static inline void freeOne(s8 i) {
    MnGlobal* d = (MnGlobal*)((u8*)mnGetGlobal() + i * 4);
    if (d->mainmenu.oprumonoff.gobj[0] != NULL) {
        HSD_GObjFree(d->mainmenu.oprumonoff.gobj[0]);
        d->mainmenu.oprumonoff.gobj[0] = NULL;
    }
}

void mnDestroyOprumonoff(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        freeOne(i);
    }
}
