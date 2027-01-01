#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/ifwork.h"
#include "game/lbairride.h"
#include "game/gmglobal.h"
#include "game/greventlighthouse.h"
#include "game/iflib.h"
#include "game/plclearchecker.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

void ifShowBoost(s32 i) {
    IfWork* w = ifGetWork();
    if (w->boost.gobj[i] != NULL) {
        ifSetVisible(w->boost.gobj[i]);
    }
}

void ifHideBoost(s32 i) {
    IfWork* w = ifGetWork();
    if (w->boost.gobj[i] != NULL) {
        ifSetHidden(w->boost.gobj[i]);
    }
}

void ifUpdateBoostCharge(HSD_GObj* gobj) {
    s32 idx;
    HSD_JObj* j0;
    HSD_JObj* j1;
    HSD_JObj* j2;
    IfData* data;
    s32 sub;
    s32 val;

    ifGetWork();
    data = gobj->user_data;
    j0 = data->u.boost.charge_jobjs[0];
    idx = data->player;
    j1 = data->u.boost.charge_jobjs[1];
    j2 = data->u.boost.var_loop_jobj;
    sub = data->view_player;
    val = 100.0f * plGetCharge(idx);
    if (val < 0) {
        val = 0;
    } else if (val >= 99) {
        val = 99;
    }
    if (plIsChargeMax(idx) != 0) {
        val = 99;
    }
    if (val < 99) {
        ifDestroyAbilityEfx(sub);
        if (data->u.boost.frame != val) {
            data->u.boost.frame = val;
            ifUpdateElement(j0, data->u.boost.frame);
            ifUpdateElement(j1, data->u.boost.frame);
            JObj_SetAllAOBJRateByFlags(j0, 0xFFFF, 0.0f);
            JObj_SetAllAOBJRateByFlags(j1, 0xFFFF, 0.0f);
        }
    } else if (val == 99) {
        if (data->u.boost.frame < 99) {
            data->u.boost.frame = 99;
        }
        data->u.boost.frame++;
        if (data->u.boost.frame == 100) {
            ifUpdateElement(j0, data->u.boost.frame);
            ifUpdateElement(j1, data->u.boost.frame);
            JObj_SetAllAOBJRateByFlags(j0, 0xFFFF, 1.0f);
            JObj_SetAllAOBJRateByFlags(j1, 0xFFFF, 1.0f);
            ifCreateAbilityEfx(idx, sub);
        } else if (data->u.boost.frame >= 0x80) {
            data->u.boost.frame = 100;
            ifUpdateElement(j0, data->u.boost.frame);
            ifUpdateElement(j1, data->u.boost.frame);
            JObj_SetAllAOBJRateByFlags(j0, 0xFFFF, 1.0f);
            JObj_SetAllAOBJRateByFlags(j1, 0xFFFF, 1.0f);
        }
        HSD_JObjAnimAll(j0);
        HSD_JObjAnimAll(j1);
    }
    if (gmGetPlyRiderKind(idx) == 1) {
        data->u.boost.timer++;
        if (data->u.boost.timer > 60) {
            data->u.boost.timer = 0;
            ifUpdateElement(j2, 0);
            JObj_SetAllAOBJRateByFlags(j2, 0xFFFF, 1.0f);
        }
        HSD_JObjAnimAll(j2);
    }
}

void ifLoadBoostSceneModels(void)
{
    IfPlyCharSceneSet2* out = &ifGetWork()->boost;
    struct HSD_Archive** arch = ifGetScreenArchive();

    switch (gmGetPlyViewNum()) {
    case 1:
        lbArchive_LoadSections(*arch, &out->scene_models[0][0], "ScInfBoost_scene_models", 0);
        break;
    case 2:
        lbArchive_LoadSections(*arch, &out->scene_models[0][1], "ScInfBoost2_scene_models", 0);
        break;
    default:
        lbArchive_LoadSections(*arch, &out->scene_models[0][2], "ScInfBoost4_scene_models", 0);
        break;
    }
    if (gmGetCurrentMajor() == 6 && !CityTrial_GetCityMode() && gmIsInCity() == 1) {
        return;
    }
    switch (gmGetPlyViewNum()) {
    case 1:
        lbArchive_LoadSections(*arch, &out->scene_models[1][0], "ScInfBoostd_scene_models", 0);
        break;
    case 2:
        lbArchive_LoadSections(*arch, &out->scene_models[1][1], "ScInfBoostd2_scene_models", 0);
        break;
    default:
        lbArchive_LoadSections(*arch, &out->scene_models[1][2], "ScInfBoostd4_scene_models", 0);
        break;
    }
}

void ifCreateSpeedometerOuter(s32 idx, s32 sub) {
    IfPlyCharSceneSet2* s;
    HSD_JObj* jobj;
    HSD_GObj* gobj;
    DynamicModelDesc** e;
    IfData* data;
    IfWork* w = ifGetWork();
    s = &w->boost;

    if (gmGetPlyRiderKind(idx) == 1) {
        if (gmGetPlyViewNum() == 1) {
            e = s->scene_models[1][0];
        } else if (gmGetPlyViewNum() == 2) {
            e = s->scene_models[1][1];
        } else {
            e = s->scene_models[1][2];
        }
    } else {
        if (gmGetPlyRiderKind(idx) == 2) {
            return;
        }
        if (gmGetPlyViewNum() == 1) {
            e = s->scene_models[0][0];
        } else if (gmGetPlyViewNum() == 2) {
            e = s->scene_models[0][1];
        } else {
            e = s->scene_models[0][2];
        }
    }
    gobj = ifCreatePlayerElementAtPos(sub, (*e)->joint, ifRender, 2);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, ifUpdateBoostCharge, 0x14);
    JObj_ReplaceMatAnimAll(jobj, *e, 0.0f, 0.0f);
    data = ifAddData(gobj, 1, idx, sub);
    data->u.boost.frame = 0;
    data->u.boost.timer = 60;
    if (gmGetPlyRiderKind(idx) == 1) {
        if (gmGetPlyViewNum() == 1) {
            data->u.boost.charge_jobjs[0] = GObj_GetJObjAtIndex(gobj, 1);
            data->u.boost.charge_jobjs[1] = GObj_GetJObjAtIndex(gobj, 2);
            data->u.boost.var_loop_jobj = GObj_GetJObjAtIndex(gobj, 3);
        } else if (gmGetPlyViewNum() == 2) {
            data->u.boost.charge_jobjs[0] = GObj_GetJObjAtIndex(gobj, 1);
            data->u.boost.charge_jobjs[1] = GObj_GetJObjAtIndex(gobj, 2);
            data->u.boost.var_loop_jobj = GObj_GetJObjAtIndex(gobj, 3);
        } else {
            data->u.boost.charge_jobjs[0] = GObj_GetJObjAtIndex(gobj, 1);
            data->u.boost.charge_jobjs[1] = GObj_GetJObjAtIndex(gobj, 2);
            data->u.boost.var_loop_jobj = GObj_GetJObjAtIndex(gobj, 3);
        }
    } else {
        if (gmGetPlyViewNum() == 1) {
            data->u.boost.charge_jobjs[0] = GObj_GetJObjAtIndex(gobj, 2);
            data->u.boost.charge_jobjs[1] = GObj_GetJObjAtIndex(gobj, 3);
        } else if (gmGetPlyViewNum() == 2) {
            data->u.boost.charge_jobjs[0] = GObj_GetJObjAtIndex(gobj, 2);
            data->u.boost.charge_jobjs[1] = GObj_GetJObjAtIndex(gobj, 3);
        } else {
            data->u.boost.charge_jobjs[0] = GObj_GetJObjAtIndex(gobj, 1);
            data->u.boost.charge_jobjs[1] = GObj_GetJObjAtIndex(gobj, 2);
        }
        data->u.boost.var_loop_jobj = NULL;
    }
    s->gobj[sub] = gobj;
}

void ifDestroyAllBoost(void) {
    s32 i;
    IfPlyCharSceneSet2* s;
    IfWork* w = ifGetWork();
    s = &w->boost;
    for (i = 0; i < 4; i++) {
        if (s->gobj[i] != NULL) {
            ifDestroyGObj(s->gobj[i]);
            s->gobj[i] = NULL;
        }
    }
}
