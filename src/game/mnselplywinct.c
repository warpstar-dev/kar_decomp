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
#include "game/mnpanel.h"

void mnSetSelplyWinCtMachineText(s8 idx, s8 machine) {
    Vec3 v;
    s8 name;
    s8 desc;
    CitySelect_GetCursorPos(idx, 0, &v);
    name = mnSelplyCtMachineNameTextIds[machine];
    desc = mnSelplyCtMachineDescriptionTextIds[machine];
    mnCreateSelplyWinCtMachineText(idx, name, desc, &v);
}

void mnSelplyWinCtThink(HSD_GObj* gobj) {
    HSD_JObjAnimAll(gobj->hsd_obj);
}

void mnLoadSelplyWinCtSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplyCtArchive(), &d->selplyct.win, "ScMenSelplyWinCt_scene_models", 0);
}

void mnCreateSelplyWinCt(s8 idx, s8 arg1) {
    Vec3 pos;
    MnPlySceneSet* s;
    HSD_GObj** g;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnObj* mn;

    s = &mnGetGlobal()->selplyct.win;
    g = s->gobj;
    if (g[idx] == NULL) {
        gobj = mnCreateGObj((*s->scene_models)->joint, 2, 0x3C);
        jobj = gobj->hsd_obj;
        HSD_GObj_SetupProc(gobj, mnSelplyWinCtThink, 1);
        mnAddAnim(jobj, *s->scene_models, 0.0f, 0.0f);
        mn = mnAddElementData(gobj, 0x60);
        mn->var_slot = idx;
        mn->var_port = arg1;
        CitySelect_GetCursorPos(idx, 0, &pos);
        HSD_JObjSetTranslate(jobj, &pos);
        if (idx >= 2) {
            HSD_JObjSetRotationY(jobj, 3.1415927f);
        } else {
            HSD_JObjSetRotationY(jobj, 0.0f);
        }
        g[idx] = gobj;
    }
}

void mnDestroySelplyWinCt(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selplyct.win.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroyAllSelplyWinCt(void) {
    s32 i;

    for (i = 0; i < 4; i++) {
        mnDestroySelplyWinCt(i);
    }
}
