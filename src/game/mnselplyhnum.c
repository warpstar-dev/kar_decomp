#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnpanel.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"
#include "game/mnlib.h"
#include "game/mnmenu.h"

void mnSelplyHnumThink(HSD_GObj* e) {
    MnPlyDigitSet* s = &mnGetGlobal()->selply.hnum;
    MnSelplyHnumPanel* d = e->user_data;
    if (d->timer > 0) {
        if (--d->timer <= 0) {
            HSD_GObjFree(s->gobj[d->port][d->digit]);
            s->gobj[d->port][d->digit] = NULL;
        }
    }
}

void mnLoadSelplyHnumSceneModels(void) {
    MnGlobal* g = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplyArchive(), &g->selply.hnum, "ScMenSelplyHnum_scene_models", 0);
}

void mnCreateSelplyHnum(s8 port, s8 digit, s8 c) {
    HSD_GObj* (*t)[2];
    MnPlyDigitSet* s;
    HSD_GObj* e;
    HSD_JObj* jobj;
    MnSelplyHnumPanel* d;
    Vec3 pos;

    s = &mnGetGlobal()->selply.hnum;
    t = s->gobj;
    if (t[port][digit] != NULL) {
        HSD_GObjFree(t[port][digit]);
        t[port][digit] = NULL;
    }
    e = mnCreateGObj((*s->scene_models)->joint, 2, 0x28);
    jobj = e->hsd_obj;
    HSD_GObj_SetupProc(e, mnSelplyHnumThink, 1);
    mnAddAnim(jobj, *s->scene_models, c, 0.0f);
    d = mnAddElementData(e, 0x50);
    d->digit = digit;
    d->port = port;
    d->value = c;
    d->timer = 30;
    if (digit == 0) {
        AirRideSelect_GetCursorPos(port, 8, &pos);
    } else {
        AirRideSelect_GetCursorPos(port, 12, &pos);
    }
    HSD_JObjSetTranslate(jobj, &pos);
    t[port][digit] = e;
}

void mnDestroySelplyHnum(s8 port, s8 digit) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* (*g)[2] = d->selply.hnum.gobj;
    if (g[port][digit] != NULL) {
        HSD_GObjFree(g[port][digit]);
        g[port][digit] = NULL;
    }
}

void mnDestroyAllSelplyHnum(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        mnDestroySelplyHnum(i, 0);
        mnDestroySelplyHnum(i, 1);
    }
}
