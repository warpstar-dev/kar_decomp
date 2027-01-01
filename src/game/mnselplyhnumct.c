#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnpanel.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

void mnSelplyHnumCtThink(HSD_GObj* gobj) {
    MnPlyDigitSet* s = &mnGetGlobal()->selplyct.hnum;
    MnSelplyCtHnumPanel* d = gobj->user_data;
    if (d->timer > 0) {
        if (--d->timer <= 0) {
            HSD_GObjFree(s->gobj[d->port][d->digit]);
            s->gobj[d->port][d->digit] = NULL;
        }
    }
}

void mnLoadSelplyHnumCtSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplyCtArchive(), &d->selplyct.hnum, "ScMenSelplyHnumCt_scene_models", 0);
}

void mnCreateSelplyHnumCt(s8 port, s8 digit, s8 c) {
    Vec3 pos;
    MnPlyDigitSet* s;
    HSD_GObj* (*g)[2];
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnSelplyCtHnumPanel* mn;

    s = &mnGetGlobal()->selplyct.hnum;
    g = s->gobj;
    if (g[port][digit] != NULL) {
        HSD_GObjFree(g[port][digit]);
        g[port][digit] = NULL;
    }
    gobj = mnCreateGObj((*s->scene_models)->joint, 2, 0x28);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnSelplyHnumCtThink, 1);
    mnAddAnim(jobj, *s->scene_models, c, 0.0f);
    mn = mnAddElementData(gobj, 0x64);
    mn->digit = digit;
    mn->port = port;
    mn->value = c;
    mn->timer = 30;
    if (digit == 0) {
        CitySelect_GetCursorPos(port, 8, &pos);
    } else {
        CitySelect_GetCursorPos(port, 12, &pos);
    }
    HSD_JObjSetTranslate(jobj, &pos);
    g[port][digit] = gobj;
}

void mnDestroySelplyHnumCt(s8 port, s8 digit) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* (*g)[2] = d->selplyct.hnum.gobj;
    if (g[port][digit] != NULL) {
        HSD_GObjFree(g[port][digit]);
        g[port][digit] = NULL;
    }
}

void mnDestroyAllSelplyHnumCt(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        mnDestroySelplyHnumCt(i, 0);
        mnDestroySelplyHnumCt(i, 1);
    }
}
