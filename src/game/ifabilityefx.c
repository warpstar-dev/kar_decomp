#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/ifwork.h"
#include "game/lbarchive.h"
#include "game/plclearchecker.h"
#include "game/gmglobal.h"
#include "game/mnmenu.h"

void ifShowAbilityEfx(s32 i) {
    IfWork* w = ifGetWork();
    if (w->abilityefx.gobj[i] != NULL) {
        ifSetVisible(w->abilityefx.gobj[i]);
    }
}

void ifHideAbilityEfx(s32 i) {
    IfWork* w = ifGetWork();
    if (w->abilityefx.gobj[i] != NULL) {
        ifSetHidden(w->abilityefx.gobj[i]);
    }
}

void ifAbilityEfxThink(HSD_GObj* gobj) {
    ifGetWork();
    HSD_JObjAnimAll(gobj->hsd_obj);
}

void ifLoadAbilityEfxSceneModels(void) {
    IfPlyCharSceneSet2* p;
    struct HSD_Archive** arch;
    p = &ifGetWork()->abilityefx;
    arch = ifGetScreenArchive();
    switch (gmGetPlyViewNum()) {
    case 1:
        lbArchive_LoadSections(*arch, &p->scene_models[0][0], "ScInfAbilityefx_scene_models", 0);
        break;
    case 2:
        lbArchive_LoadSections(*arch, &p->scene_models[0][1], "ScInfAbilityefx2_scene_models", 0);
        break;
    default:
        lbArchive_LoadSections(*arch, &p->scene_models[0][2], "ScInfAbilityefx4_scene_models", 0);
        break;
    }
    if (gmGetCurrentMajor() != 6 || CityTrial_GetCityMode() != 0 ||
        gmIsInCity() != 1)
    {
        switch (gmGetPlyViewNum()) {
        case 1:
            lbArchive_LoadSections(*arch, &p->scene_models[1][0], "ScInfAbilityefxd_scene_models", 0);
            break;
        case 2:
            lbArchive_LoadSections(*arch, &p->scene_models[1][1], "ScInfAbilityefxd2_scene_models", 0);
            break;
        default:
            lbArchive_LoadSections(*arch, &p->scene_models[1][2], "ScInfAbilityefxd4_scene_models", 0);
            break;
        }
    }
}

void ifCreateAbilityEfx(s32 player, s32 view_player) {
    IfWork* w = ifGetWork();
    IfPlyCharSceneSet2* s = &w->abilityefx;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    DynamicModelDesc** desc;
    IfData* ud;

    if (gmGetPlyRiderKind(player) == 1) {
        if (gmGetPlyViewNum() == 1) {
            desc = s->scene_models[1][0];
        } else if (gmGetPlyViewNum() == 2) {
            desc = s->scene_models[1][1];
        } else {
            desc = s->scene_models[1][2];
        }
    } else {
        if (gmGetPlyViewNum() == 1) {
            desc = s->scene_models[0][0];
        } else if (gmGetPlyViewNum() == 2) {
            desc = s->scene_models[0][1];
        } else {
            desc = s->scene_models[0][2];
        }
    }
    if (player >= 4 || view_player >= 4) {
        return;
    }
    if (s->gobj[view_player] != NULL) {
        ifDestroyAbilityEfx(view_player);
    }
    gobj = ifCreatePlayerElementAtPos(view_player, (*desc)->joint, ifRender, 2);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, ifAbilityEfxThink, 0x14);
    JObj_ReplaceMatAnimAll(jobj, *desc, 0.0f, 1.0f);
    ud = ifAddData(gobj, 7, player, view_player);
    ud->shown = ((IfData*) w->citystats_gobj[view_player]->user_data)->shown;
    s->gobj[view_player] = gobj;
}

void ifDestroyAbilityEfx(s8 i) {
    IfWork* w = (IfWork*)((u8*)ifGetWork() + i * 4);
    if (w->abilityefx.gobj[0] != NULL) {
        ifDestroyGObj(w->abilityefx.gobj[0]);
        w->abilityefx.gobj[0] = NULL;
    }
}

void ifDestroyAllAbilityEfx(void) {
    s32 i;
    ifGetWork();
    for (i = 0; i < 4; i++) {
        ifDestroyAbilityEfx(i);
    }
}
