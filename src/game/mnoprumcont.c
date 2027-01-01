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

void mnStartOprumcontRumble(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->mainmenu.oprumcont.gobj[i];
    if (gobj != NULL) {
        MnMainMenuOprumcontPanel* w = gobj->user_data;
        JObj_SetFrameAndRate(w->rumble_jobj, 0, 1.0f);
        JObj_SetFrameAndRate(w->port_jobj, w->port, 0.0f);
    }
}

static void mnOprumcontThink(HSD_GObj* gobj) {
    MnMainMenuOprumcontPanel* w;
    HSD_JObj* jobj;
    Vec3 pos;
    jobj = gobj->hsd_obj;
    w = gobj->user_data;
    HSD_JObjAnimAll(jobj);
    mnGetOprumpanelPos(w->port, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
}

void mnLoadOprumcontSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetMainMenuArchive(), &d->mainmenu.oprumcont, "ScMenOprumcont_scene_models", 0);
}

static inline void setAnim(MnMainMenuOprumcontPanel* w, s8 f) { JObj_SetFrameAndRate(w->port_jobj, f, 0.0f); }

void mnCreateOprumcont(s8 port) {
    MnMainMenuOprumcontPanel* w;
    MnPlySceneSet* s = &mnGetGlobal()->mainmenu.oprumcont;
    HSD_GObj* gobj = mnCreateElementGObj((*s->scene_models)->joint);
    HSD_JObj* jobj = gobj->hsd_obj;
    Vec3 pos;

    HSD_GObj_SetupProc(gobj, mnOprumcontThink, 1);
    mnAddAnim(jobj, *s->scene_models, 0.0f, 0.0f);
    w = mnAddElementData(gobj, 14);
    w->port = port;
    w->rumble_jobj = GObj_GetJObjAtIndex(gobj, 1);
    w->port_jobj = GObj_GetJObjAtIndex(gobj, 2);
    setAnim(w, port);
    mnGetOprumpanelPos(w->port, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    s->gobj[(s8)port] = gobj;
}

void mnDestroyOprumcont(s8 i) {
    MnGlobal* d = (MnGlobal*)((u8*)mnGetGlobal() + i * 4);
    if (d->mainmenu.oprumcont.gobj[0] != NULL) {
        HSD_GObjFree(d->mainmenu.oprumcont.gobj[0]);
        d->mainmenu.oprumcont.gobj[0] = NULL;
    }
}

void mnDestroyAllOprumcont(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        mnDestroyOprumcont(i);
    }
}
