#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnmenu.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"
#include "game/mnlib.h"
#include "game/mnpanel.h"

void mnSetSelplyWinMachineText(s8 idx, s8 machine) {
    Vec3 v;
    s8 name;
    s8 desc;

    AirRideSelect_GetCursorPos(idx, 0, &v);
    name = mnSelplyMachineNameTextIds[machine];
    desc = mnSelplyMachineDescriptionTextIds[machine];
    mnCreateSelplyWinMachineText(idx, name, desc, &v);
}

void mnSelplyWinThink(HSD_GObj* gobj) {
    HSD_JObjAnimAll(gobj->hsd_obj);
}

/* Player-select window (ScMenSelplyWin). */

void mnLoadSelplyWinSceneModels(void) {
    MnGlobal* g = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplyArchive(), &g->selply.win, "ScMenSelplyWin_scene_models", 0);
}

void mnCreateSelplyWin(s8 a, s8 b) {
    MnPlySceneSet* s = &mnGetGlobal()->selply.win;
    HSD_GObj* e;
    HSD_JObj* jobj;
    MnObj* d;
    Vec3 pos;

    if (s->gobj[a] == NULL) {
        e = mnCreateGObj((*s->scene_models)->joint, 2, 0x3C);
        jobj = e->hsd_obj;
        HSD_GObj_SetupProc(e, mnSelplyWinThink, 1);
        mnAddAnim(jobj, *s->scene_models, 0.0f, 0.0f);
        d = mnAddElementData(e, 0x4C);
        d->var_slot = a;
        d->var_port = b;
        AirRideSelect_GetCursorPos(a, 0, &pos);
        HSD_JObjSetTranslate(jobj, &pos);
        if (a >= 2) {
            HSD_JObjSetRotationY(jobj, 3.1415927f);
        } else {
            HSD_JObjSetRotationY(jobj, 0.0f);
        }
        s->gobj[a] = e;
    }
}

void mnDestroySelplyWin(s8 a) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selply.win.gobj;
    if (g[a] != NULL) {
        HSD_GObjFree(g[a]);
        g[a] = NULL;
    }
}

void mnDestroyAllSelplyWin(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        mnDestroySelplyWin(i);
    }
}
