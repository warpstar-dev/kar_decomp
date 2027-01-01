#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/ifwork.h"
#include "game/lbairride.h"
#include "game/lbarchive.h"
#include "game/plclearchecker.h"
#include "game/cmlib.h"
#include "game/lbaudio.h"
#include "game/lbcamera.h"
#include "game/iflib.h"
#include "game/plwork.h"

void ifShowIgetCt(s32 i) {
    IfWork* w = ifGetWork();
    if (w->igetct.gobj[i] != NULL) {
        ifSetVisible(w->igetct.gobj[i]);
    }
}

void ifHideIgetCt(s32 i) {
    IfWork* w = ifGetWork();
    if (w->igetct.gobj[i] != NULL) {
        ifSetHidden(w->igetct.gobj[i]);
    }
}

void ifIgetCtThink(HSD_GObj* gobj) {
    HSD_JObj* jobj = gobj->hsd_obj;
    IfData* d = gobj->user_data;
    HSD_JObjAnimAll(jobj);
    if (lbIsMatAnimPlaying(jobj) == 0 && JObj_IsAnimPlaying(jobj) == 0) {
        ifDestroyIgetCt(d->view_player);
    }
}

void ifLoadIgetCtSceneModels(void) {
    IfIgetSceneSet* out = &ifGetWork()->igetct;
    struct HSD_Archive** arch = ifGetCityCommonArchive();
    lbArchive_LoadSections(*arch, &out->scene_models[0][0], "ScInfIgetAttackct_scene_models", 0);
    lbArchive_LoadSections(*arch, &out->scene_models[0][1], "ScInfIgetMaxspct_scene_models", 0);
    lbArchive_LoadSections(*arch, &out->scene_models[0][2], "ScInfIgetAccelct_scene_models", 0);
    lbArchive_LoadSections(*arch, &out->scene_models[0][3], "ScInfIgetTurnct_scene_models", 0);
    lbArchive_LoadSections(*arch, &out->scene_models[0][4], "ScInfIgetChargect_scene_models", 0);
    lbArchive_LoadSections(*arch, &out->scene_models[0][5], "ScInfIgetWaitct_scene_models", 0);
    lbArchive_LoadSections(*arch, &out->scene_models[0][6], "ScInfIgetDefensect_scene_models", 0);
    lbArchive_LoadSections(*arch, &out->scene_models[0][7], "ScInfIgetFlightct_scene_models", 0);
    lbArchive_LoadSections(*arch, &out->scene_models[0][8], "ScInfIgetHpct_scene_models", 0);
    lbArchive_LoadSections(*arch, &out->scene_models[0][9], "ScInfIgetAllct_scene_models", 0);
    lbArchive_LoadSections(*arch, &out->scene_models[1][0], "ScInfIgetAttackdwnct_scene_models", 0);
    lbArchive_LoadSections(*arch, &out->scene_models[1][1], "ScInfIgetMaxspdwnct_scene_models", 0);
    lbArchive_LoadSections(*arch, &out->scene_models[1][2], "ScInfIgetAcceldwnct_scene_models", 0);
    lbArchive_LoadSections(*arch, &out->scene_models[1][3], "ScInfIgetTurndwnct_scene_models", 0);
    lbArchive_LoadSections(*arch, &out->scene_models[1][4], "ScInfIgetChargedwnct_scene_models", 0);
    lbArchive_LoadSections(*arch, &out->scene_models[1][5], "ScInfIgetWaitdwnct_scene_models", 0);
    lbArchive_LoadSections(*arch, &out->scene_models[1][6], "ScInfIgetDefensedwnct_scene_models", 0);
    lbArchive_LoadSections(*arch, &out->scene_models[1][7], "ScInfIgetFlightdwnct_scene_models", 0);
    lbArchive_LoadSections(*arch, &out->scene_models[1][8], "ScInfIgetHpdwnct_scene_models", 0);
    lbArchive_LoadSections(*arch, &out->scene_models[1][9], "ScInfIgetAlldwnct_scene_models", 0);
}

static void ifIgetCtGX(HSD_GObj* gobj, u32 pass)
{
    IfData* d;
    HSD_JObj* jobj;
    u8* p;
    s32 id;
    Vec3 pos;
    Vec3 scr;
    Vec3 tmp;
    Vec3 ofs;

    p = (u8*)ifGetWork();
    d = gobj->user_data;
    jobj = gobj->hsd_obj;
    if (!d->shown) {
        return;
    }
    if (pass == 0) {
        d->u.igetct.active = 0;
    } else {
        if (d->u.igetct.active != 0) {
            goto link;
        }
        return;
    }
    plGetPosition(d->player, &pos);
    id = d->view_player;
    if ((s8)*p <= 2) {
        id = d->player;
    }
    plGetForwardAndUpVector(d->player, &tmp, &ofs);
    pos.x += ofs.x;
    pos.y += ofs.y;
    pos.z += ofs.z;
    if (!lbcamera_ProjectWorldToScreenChecked(camGetCObj(id), &pos, &scr, 1)) {
        return;
    }
    if (!ifIndicatorIsInView(*p, id, &scr, 50.0f, -5.0f, 10.0f, 30.0f)) {
        return;
    }
    scr.x *= 0.1f;
    scr.y *= 0.1f;
    HSD_JObjSetTranslateX(jobj, scr.x);
    HSD_JObjSetTranslateY(jobj, -scr.y);
    HSD_JObjSetTranslateZ(jobj, 0.0f);
    d->u.igetct.active = 1;
link:
    HSD_GObj_JObjCallback(gobj, pass);
}

void ifCreateIgetCt(s32 player, s32 idx, s8 stat, s8 type) {
    IfIgetSceneSet* ct;
    IfData* d;
    HSD_GObj* gobj;
    DynamicModelDesc** desc;
    IfWork* w;
    HSD_JObj* jobj;
    s32 id;
    Vec3 scale;

    w = ifGetWork();
    ct = &w->igetct;
    if (ct->gobj[idx] != NULL) {
        ifDestroyIgetCt(idx);
    }
    if (plIsViewOn(idx) == 0) {
        return;
    }
    if (type == 1) {
        switch (stat) {
        case PLSTAT_ATTACK:
            desc = ct->scene_models[0][0];
            id = SFX_city_item_atk_up;
            break;
        case PLSTAT_SPEEDMAX:
            desc = ct->scene_models[0][1];
            id = SFX_city_item_sp_up;
            break;
        case PLSTAT_ACCEL:
            desc = ct->scene_models[0][2];
            id = SFX_city_item_sp_up_more;
            break;
        case PLSTAT_TURN:
            desc = ct->scene_models[0][3];
            id = SFX_city_item_turn_up;
            break;
        case PLSTAT_CHARGE:
            desc = ct->scene_models[0][4];
            id = SFX_city_item_charge_up;
            break;
        case PLSTAT_WEIGHT:
            desc = ct->scene_models[0][5];
            id = SFX_city_item_weight_up;
            break;
        case PLSTAT_DEFENSE:
            desc = ct->scene_models[0][6];
            id = SFX_city_item_defense_up;
            break;
        case PLSTAT_FLY:
            desc = ct->scene_models[0][7];
            id = SFX_city_item_fly_up;
            break;
        case PLSTAT_HPMAX:
            desc = ct->scene_models[0][8];
            id = SFX_city_item_hpmax_up;
            break;
        case PLSTAT_ALL:
            desc = ct->scene_models[0][9];
            id = SFX_city_item_all_up;
            break;
        default:
            return;
        }
    } else {
        switch (stat) {
        case PLSTAT_ATTACK:
            desc = ct->scene_models[1][0];
            id = SFX_city_item_atk_down;
            break;
        case PLSTAT_SPEEDMAX:
            desc = ct->scene_models[1][1];
            id = SFX_city_item_sp_down;
            break;
        case PLSTAT_ACCEL:
            desc = ct->scene_models[1][2];
            id = SFX_city_item_sp_down_more;
            break;
        case PLSTAT_TURN:
            desc = ct->scene_models[1][3];
            id = SFX_city_item_turn_down;
            break;
        case PLSTAT_CHARGE:
            desc = ct->scene_models[1][4];
            id = SFX_city_item_charge_down;
            break;
        case PLSTAT_WEIGHT:
            desc = ct->scene_models[1][5];
            id = SFX_city_item_weight_down;
            break;
        case PLSTAT_DEFENSE:
            desc = ct->scene_models[1][6];
            id = SFX_city_item_defense_down;
            break;
        case PLSTAT_FLY:
            desc = ct->scene_models[1][7];
            id = SFX_city_item_fly_down;
            break;
        case PLSTAT_HPMAX:
            desc = ct->scene_models[1][8];
            id = -1;
            break;
        case PLSTAT_ALL:
            desc = ct->scene_models[1][9];
            id = SFX_city_item_all_down;
            break;
        default:
            return;
        }
    }
    gobj = ifCreateGObjCustomGX(idx, (*desc)->joint, ifIgetCtGX);
    jobj = gobj->hsd_obj;
    JObj_ReplaceMatAnimAll(jobj, *desc, 0.0f, 1.0f);
    HSD_GObj_SetupProc(gobj, ifIgetCtThink, 0x14);
    d = ifAddData(gobj, 0x27, player, idx);
    d->u.igetct.active = 0;
    if (gmGetPlyViewNum() <= 1) {
        scale.x = 1.0f;
    } else if (gmGetPlyViewNum() == 2) {
        scale.x = 0.8f;
    } else if (gmGetPlyViewNum() >= 3) {
        scale.x = 0.5f;
    }
    scale.y = scale.x;
    scale.z = scale.x;
    HSD_JObjSetScale(jobj, &scale);
    d->shown = ((IfData*)w->citystats_gobj[idx]->user_data)->shown;
    lbaudio_PlaySFXFullVolume(id);
    ct->gobj[idx] = gobj;
}

void ifDestroyIgetCt(s8 i) {
    IfWork* w = (IfWork*)((u8*)ifGetWork() + i * 4);
    if (w->igetct.gobj[0] != NULL) {
        ifDestroyGObj(w->igetct.gobj[0]);
        w->igetct.gobj[0] = NULL;
    }
}

void ifDestroyAllIgetCt(void) {
    s32 i;
    (u8*)ifGetWork();
    for (i = 0; i < 4; i++) {
        ifDestroyIgetCt(i);
    }
}
