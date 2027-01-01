#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnpanel.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/mnmenu.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"

void mnOprumnoconThink(HSD_GObj* gobj) {
    MnMainMenuOprumnoconPanel* w;
    HSD_JObj* jobj;
    Vec3 pos;
    jobj = gobj->hsd_obj;
    w = gobj->user_data;
    HSD_JObjAnimAll(jobj);
    mnGetOprumpanelPos(w->port, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
}

void mnLoadOprumnoconSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetMainMenuArchive(), &d->mainmenu.oprumnocon, "ScMenOprumnocon_scene_models", 0);
}

void mnCreateOprumnocon(s8 port) {
    MnMainMenuOprumnoconPanel* w;
    MnPlySceneSet* s = &mnGetGlobal()->mainmenu.oprumnocon;
    HSD_GObj* gobj = mnCreateElementGObj((*s->scene_models)->joint);
    HSD_JObj* jobj = gobj->hsd_obj;
    Vec3 pos;

    HSD_GObj_SetupProc(gobj, mnOprumnoconThink, 1);
    mnAddAnim(jobj, *s->scene_models, 0.0f, 0.0f);
    w = mnAddElementData(gobj, 15);
    w->port = port;
    mnGetOprumpanelPos(w->port, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    s->gobj[port] = gobj;
}

void mnDestroyOprumnocon(s8 i) {
    MnGlobal* d = (MnGlobal*)((u8*)mnGetGlobal() + i * 4);
    if (d->mainmenu.oprumnocon.gobj[0] != NULL) {
        HSD_GObjFree(d->mainmenu.oprumnocon.gobj[0]);
        d->mainmenu.oprumnocon.gobj[0] = NULL;
    }
}

void mnDestroyAllOprumnocon(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        mnDestroyOprumnocon(i);
    }
}
