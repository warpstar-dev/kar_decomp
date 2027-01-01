#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/ifwork.h"
#include "game/iflib.h"
#include "game/lbairride.h"
#include "game/plwork.h"
#include "game/lbarchive.h"
#include "game/plclearchecker.h"
#include "game/gmglobal.h"

void ifShowAbility(s32 i) {
    IfWork* w = ifGetWork();
    if (w->ability.gobj[i] != NULL) {
        ifSetVisible(w->ability.gobj[i]);
    }
}

void ifHideAbility(s32 i) {
    IfWork* w = ifGetWork();
    if (w->ability.gobj[i] != NULL) {
        ifSetHidden(w->ability.gobj[i]);
    }
}

s32 ifGetEnemyAbilityAnimIndex(s32 x) {
    switch (x) {
    case 0:
        return 1;
    case 1:
        return 6;
    case 2:
        return 9;
    case 3:
        return 2;
    case 4:
        return 8;
    case 5:
        return 7;
    case 6:
        return 3;
    case 7:
        return 12;
    case 8:
        return 11;
    case 9:
        return 5;
    case 10:
        return 10;
    case -1:
    default:
        return 0;
    }
}

static inline void setState(HSD_GObj* gobj, s32 state) {
    HSD_JObj* jobj = gobj->hsd_obj;
    IfData* ud = gobj->user_data;
    ud->u.ability.state = state;
    JObj_ReplaceAnimAll(jobj, state, *ud->u.ability.models, 0.0f,
                1.0f);
}

void ifAbilityThink(HSD_GObj* gobj) {
    HSD_JObj* jobj = gobj->hsd_obj;
    IfData* ud = gobj->user_data;
    s32 id = ud->player;
    s32 slot = ud->view_player;
    HSD_JObjAnimAll(jobj);
    switch (ud->u.ability.state) {
    case 0:
        if (JObj_IsAnimPlaying(jobj) == 0) {
            setState(gobj, 1);
        }
        break;
    case 1:
        if (JObj_IsAnimPlaying(jobj) == 0) {
            setState(gobj, 1);
        }
        if (plGetCopyKind(id) == -1 && plGetCopyShuffleKind(id) == -1) {
            setState(gobj, 2);
        }
        break;
    case 2:
        if (JObj_IsAnimPlaying(jobj) == 0) {
            ifDestroyAbility(slot);
        }
        break;
    }
}

void ifIndexAbilitySymbols(void) {
    IfWork* w = ifGetWork();
    struct HSD_Archive** arch = ifGetCommonArchive();
    lbArchive_LoadSections(*arch, &w->ability.scene_models[0], "ScInfAbilityfir_scene_models", 0);
    lbArchive_LoadSections(*arch, &w->ability.scene_models[1], "ScInfAbilitywhl_scene_models", 0);
    lbArchive_LoadSections(*arch, &w->ability.scene_models[2], "ScInfAbilityslp_scene_models", 0);
    lbArchive_LoadSections(*arch, &w->ability.scene_models[3], "ScInfAbilityswd_scene_models", 0);
    lbArchive_LoadSections(*arch, &w->ability.scene_models[4], "ScInfAbilitybmb_scene_models", 0);
    lbArchive_LoadSections(*arch, &w->ability.scene_models[5], "ScInfAbilitypla_scene_models", 0);
    lbArchive_LoadSections(*arch, &w->ability.scene_models[6], "ScInfAbilityndl_scene_models", 0);
    lbArchive_LoadSections(*arch, &w->ability.scene_models[7], "ScInfAbilitymik_scene_models", 0);
    lbArchive_LoadSections(*arch, &w->ability.scene_models[8], "ScInfAbilityfrz_scene_models", 0);
    lbArchive_LoadSections(*arch, &w->ability.scene_models[9], "ScInfAbilitytrn_scene_models", 0);
    lbArchive_LoadSections(*arch, &w->ability.scene_models[9], "ScInfAbilitytrn_scene_models", 0);
    lbArchive_LoadSections(*arch, &w->ability.scene_models[10], "ScInfAbilitywin_scene_models", 0);
}

void ifCreateAbilityHUD(s32 player, s32 slot, s32 state) {
    IfWork* w = ifGetWork();
    s32 r;
    Vec3 pos;
    DynamicModelDesc** desc;
    IfData* ud;
    IfData* tbl;
    Vec3 scale;
    IfAbilitySceneSet* s = &w->ability;
    HSD_GObj* gobj;
    HSD_JObj* jobj;

    if (s->gobj[slot] != NULL) {
        ifDestroyAbility(slot);
    }
    if (state == 0) {
        r = plGetCopyKind(player);
    } else {
        r = plGetCopyShuffleKind(player);
    }
    switch (r) {
    case 0:
        desc = s->scene_models[0];
        break;
    case 1:
        desc = s->scene_models[1];
        break;
    case 2:
        desc = s->scene_models[2];
        break;
    case 3:
        desc = s->scene_models[3];
        break;
    case 4:
        desc = s->scene_models[4];
        break;
    case 5:
        desc = s->scene_models[5];
        break;
    case 6:
        desc = s->scene_models[6];
        break;
    case 7:
        desc = s->scene_models[7];
        break;
    case 8:
        desc = s->scene_models[8];
        break;
    case 9:
        desc = s->scene_models[9];
        break;
    case 10:
        desc = s->scene_models[10];
        break;
    case -1:
    default:
        return;
    }
    gobj = GObj_Create(0x1B, 0x1A, 0);
    jobj = HSD_JObjLoadJoint((*desc)->joint);
    GObj_AddObject(gobj, HSD_GObj_JObjKind, jobj);
    GObj_SetupGXLink(gobj, ifRender, 0x15, 0);
    JObj_SetAllMOBJFlags(jobj, 0x28000000);
    if (w->screen_split >= 2) {
        tbl = w->gpos.gobj->user_data;
        pos = tbl->u.gpos.pos[plGetViewIndex(slot)];
        if (w->screen_split >= 3) {
            pos.x += (-0.6f);
            pos.y += 1.0f;
        }
        HSD_JObjSetTranslate(jobj, &pos);
    }
    JObj_ReplaceAnimAll(jobj, state, *desc, 0.0f, 1.0f);
    HSD_GObj_SetupProc(gobj, ifAbilityThink, 0x14);
    ud = ifAddData(gobj, 6, player, slot);
    ud->u.ability.state = state;
    ud->u.ability.models = desc;
    HSD_JObjGetScale(jobj, &scale);
    if (gmGetPlyViewNum() == 2) {
        scale.x *= 0.8f;
        scale.y *= 0.8f;
        scale.z *= 0.8f;
    } else if (gmGetPlyViewNum() >= 3) {
        scale.x *= 0.5f;
        scale.y *= 0.5f;
        scale.z *= 0.5f;
    }
    HSD_JObjSetScale(jobj, &scale);
    ud->shown = ((IfData*) w->citystats_gobj[slot]->user_data)->shown;
    s->gobj[slot] = gobj;
}

void ifDestroyAbility(s8 i) {
    IfWork* w = (IfWork*)((u8*)ifGetWork() + i * 4);
    if (w->ability.gobj[0] != NULL) {
        ifDestroyGObj(w->ability.gobj[0]);
        w->ability.gobj[0] = NULL;
    }
}

void ifDestroyAllAbility(void) {
    s32 i;
    ifGetWork();
    for (i = 0; i < 4; i++) {
        ifDestroyAbility(i);
    }
}
