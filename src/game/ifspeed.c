#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/ifwork.h"
#include "game/lbairride.h"
#include "game/plclearchecker.h"
#include "game/gmglobal.h"
#include "game/plwork.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

void ifShowSpeed(s32 i) {
    IfWork* w = ifGetWork();
    if (w->speed.gobj[i] != NULL) {
        ifSetVisible(w->speed.gobj[i]);
    }
}

void ifHideSpeed(s32 i) {
    IfWork* w = ifGetWork();
    if (w->speed.gobj[i] != NULL) {
        ifSetHidden(w->speed.gobj[i]);
    }
}

static inline void setDigit(HSD_GObj* gobj, s32 idx, s32 v) {
    IfData* ud = gobj->user_data;
    s32 val = v;
    if (ud->u.speed.digits[idx] != val) {
        ud->u.speed.digits[idx] = val;
        if (ud->u.speed.jobjs[idx] != NULL) {
            ifUpdateElement(ud->u.speed.jobjs[idx], val);
        }
    }
}

void ifSpeedometerInnerThink(HSD_GObj* gobj) {
    s32 id;
    IfData* ud;
    s32 i;
    f32 speed;
    s32 v;
    HSD_JObj* jobj;

    ud = gobj->user_data;
    id = ud->player;

    if (plCheckIsWalking(id) != 0 || plIsKO(id) != 0) {
        if (ud->u.speed.hidden == 0) {
            ud->u.speed.hidden = 1;
            for (i = 0; i < 5; i++) {
                HSD_JObjSetFlagsAll(ud->u.speed.jobjs[i], 0x10);
            }
            return;
        }
    } else if (ud->u.speed.hidden != 0) {
        ud->u.speed.hidden = 0;
        for (i = 0; i < 5; i++) {
            HSD_JObjClearFlagsAll(ud->u.speed.jobjs[i], 0x10);
        }
    }
    if (gmGetLanguage() == 0) {
        speed = gmGetRaceSpeed(id);
    } else {
        speed = 100000.0f * gmGetRaceSpeed(id) / 160934.4f;
    }
    v = speed;
    if (v > 999) {
        v = 999;
    }
    if (gmGetPlyViewNum() <= 2) {
        setDigit(gobj, 4, (s32)(10.0f * speed) % 10);
        setDigit(gobj, 3, (s32)(100.0f * speed) % 10);
    }
    setDigit(gobj, 2, (v / 100) % 10);
    setDigit(gobj, 1, (v / 10) % 10);
    setDigit(gobj, 0, v % 10);
    if (ud->u.speed.needle != NULL) {
        f32 lim;
        if (v > (lim = 5.0f + ud->u.speed.needle_speed)) {
            v = lim;
        }
        lim = ud->u.speed.needle_speed - 5.0f;
        if (v < lim) {
            v = lim;
        }
        ud->u.speed.needle_speed = v;
        HSD_JObjSetRotationZ(ud->u.speed.needle, 0.017453292f * (30.0f - v));
    }
    if (gmGetPlyRiderKind(id) == 1 || gmGetPlyRiderKind(id) == 2) {
        jobj = ud->u.speed.var_loop_jobj;
        ud->u.speed.timer++;
        if (ud->u.speed.timer > 60) {
            ud->u.speed.timer = 0;
            ifUpdateElement(jobj, 0);
            JObj_SetAllAOBJRateByFlags(jobj, 0xFFFF, 1.0f);
        }
        HSD_JObjAnimAll(jobj);
    }
}

void ifLoadSpeedSceneModels(void) {
    IfPlyCharSceneSet* p;
    struct HSD_Archive** arch;
    ifGetWork();
    p = &ifGetWork()->speed;
    arch = ifGetScreenArchive();
    switch (gmGetPlyViewNum()) {
    case 1:
        lbArchive_LoadSections(*arch, &p->scene_models[0][0], "ScInfSpeed_scene_models", 0);
        break;
    case 2:
        lbArchive_LoadSections(*arch, &p->scene_models[0][1], "ScInfSpeed2_scene_models", 0);
        break;
    default:
        lbArchive_LoadSections(*arch, &p->scene_models[0][2], "ScInfSpeed4_scene_models", 0);
        break;
    }
    if (gmGetCurrentMajor() != 6 || CityTrial_GetCityMode() != 0 ||
        gmIsInCity() != 1)
    {
        switch (gmGetPlyViewNum()) {
        case 1:
            lbArchive_LoadSections(*arch, &p->scene_models[1][0], "ScInfSpeedd_scene_models", 0);
            lbArchive_LoadSections(*arch, &p->scene_models[2][0], "ScInfSpeedm_scene_models", 0);
            break;
        case 2:
            lbArchive_LoadSections(*arch, &p->scene_models[1][1], "ScInfSpeedd2_scene_models", 0);
            lbArchive_LoadSections(*arch, &p->scene_models[2][1], "ScInfSpeedm2_scene_models", 0);
            break;
        default:
            lbArchive_LoadSections(*arch, &p->scene_models[1][2], "ScInfSpeedd4_scene_models", 0);
            lbArchive_LoadSections(*arch, &p->scene_models[2][2], "ScInfSpeedm4_scene_models", 0);
            break;
        }
    }
}

void ifCreateSpeedometerInner(s32 player, s32 view_player) {
    IfWork* w = ifGetWork();
    IfPlyCharSceneSet* s = &w->speed;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    DynamicModelDesc** desc;
    IfData* ud;

    if (gmGetPlyRiderKind(player) == 1) {
        if (w->screen_split == 1) {
            desc = s->scene_models[1][0];
        } else if (w->screen_split == 2) {
            desc = s->scene_models[1][1];
        } else {
            desc = s->scene_models[1][2];
        }
    } else if (gmGetPlyRiderKind(player) == 2) {
        if (w->screen_split == 1) {
            desc = s->scene_models[2][0];
        } else if (w->screen_split == 2) {
            desc = s->scene_models[2][1];
        } else {
            desc = s->scene_models[2][2];
        }
    } else {
        if (w->screen_split == 1) {
            desc = s->scene_models[0][0];
        } else if (w->screen_split == 2) {
            desc = s->scene_models[0][1];
        } else {
            desc = s->scene_models[0][2];
        }
    }
    gobj = ifCreatePlayerElement(view_player, (*desc)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, ifSpeedometerInnerThink, 0x14);
    JObj_ReplaceMatAnimAll(jobj, *desc, 0.0f, 0.0f);
    ud = ifAddData(gobj, 2, player, view_player);
    ud->u.speed.hidden = 0;
    ud->u.speed.timer = 60;
    ud->u.speed.digits[0] = 0;
    ud->u.speed.digits[1] = 0;
    ud->u.speed.digits[2] = 0;
    ud->u.speed.digits[3] = 0;
    ud->u.speed.digits[4] = 0;
    if (gmGetPlyRiderKind(player) == 1) {
        if (w->screen_split <= 1) {
            ud->u.speed.jobjs[4] = GObj_GetJObjAtIndex(gobj, 14);
            ud->u.speed.jobjs[3] = GObj_GetJObjAtIndex(gobj, 13);
            ud->u.speed.jobjs[2] = GObj_GetJObjAtIndex(gobj, 12);
            ud->u.speed.jobjs[1] = GObj_GetJObjAtIndex(gobj, 11);
            ud->u.speed.jobjs[0] = GObj_GetJObjAtIndex(gobj, 10);
            ud->u.speed.var_loop_jobj = GObj_GetJObjAtIndex(gobj, 1);
        } else if (w->screen_split == 2) {
            ud->u.speed.jobjs[4] = GObj_GetJObjAtIndex(gobj, 10);
            ud->u.speed.jobjs[3] = GObj_GetJObjAtIndex(gobj, 9);
            ud->u.speed.jobjs[2] = GObj_GetJObjAtIndex(gobj, 8);
            ud->u.speed.jobjs[1] = GObj_GetJObjAtIndex(gobj, 7);
            ud->u.speed.jobjs[0] = GObj_GetJObjAtIndex(gobj, 6);
            ud->u.speed.var_loop_jobj = GObj_GetJObjAtIndex(gobj, 1);
        } else {
            ud->u.speed.jobjs[4] = NULL;
            ud->u.speed.jobjs[3] = NULL;
            ud->u.speed.jobjs[2] = GObj_GetJObjAtIndex(gobj, 8);
            ud->u.speed.jobjs[1] = GObj_GetJObjAtIndex(gobj, 7);
            ud->u.speed.jobjs[0] = GObj_GetJObjAtIndex(gobj, 6);
            ud->u.speed.var_loop_jobj = GObj_GetJObjAtIndex(gobj, 1);
        }
        if (w->screen_split <= 1) {
            ud->u.speed.needle = GObj_GetJObjAtIndex(gobj, 8);
        } else {
            ud->u.speed.needle = NULL;
        }
    } else if (gmGetPlyRiderKind(player) == 2) {
        if (w->screen_split <= 1) {
            ud->u.speed.jobjs[4] = GObj_GetJObjAtIndex(gobj, 12);
            ud->u.speed.jobjs[3] = GObj_GetJObjAtIndex(gobj, 11);
            ud->u.speed.jobjs[2] = GObj_GetJObjAtIndex(gobj, 10);
            ud->u.speed.jobjs[1] = GObj_GetJObjAtIndex(gobj, 9);
            ud->u.speed.jobjs[0] = GObj_GetJObjAtIndex(gobj, 8);
            ud->u.speed.var_loop_jobj = GObj_GetJObjAtIndex(gobj, 1);
        } else if (w->screen_split == 2) {
            ud->u.speed.jobjs[4] = GObj_GetJObjAtIndex(gobj, 9);
            ud->u.speed.jobjs[3] = GObj_GetJObjAtIndex(gobj, 8);
            ud->u.speed.jobjs[2] = GObj_GetJObjAtIndex(gobj, 7);
            ud->u.speed.jobjs[1] = GObj_GetJObjAtIndex(gobj, 6);
            ud->u.speed.jobjs[0] = GObj_GetJObjAtIndex(gobj, 5);
            ud->u.speed.var_loop_jobj = GObj_GetJObjAtIndex(gobj, 1);
        } else {
            ud->u.speed.jobjs[4] = NULL;
            ud->u.speed.jobjs[3] = NULL;
            ud->u.speed.jobjs[2] = GObj_GetJObjAtIndex(gobj, 7);
            ud->u.speed.jobjs[1] = GObj_GetJObjAtIndex(gobj, 6);
            ud->u.speed.jobjs[0] = GObj_GetJObjAtIndex(gobj, 5);
            ud->u.speed.var_loop_jobj = GObj_GetJObjAtIndex(gobj, 1);
        }
    } else {
        if (w->screen_split <= 1) {
            ud->u.speed.jobjs[4] = GObj_GetJObjAtIndex(gobj, 9);
            ud->u.speed.jobjs[3] = GObj_GetJObjAtIndex(gobj, 8);
            ud->u.speed.jobjs[2] = GObj_GetJObjAtIndex(gobj, 7);
            ud->u.speed.jobjs[1] = GObj_GetJObjAtIndex(gobj, 6);
            ud->u.speed.jobjs[0] = GObj_GetJObjAtIndex(gobj, 5);
        } else if (w->screen_split == 2) {
            ud->u.speed.jobjs[4] = GObj_GetJObjAtIndex(gobj, 6);
            ud->u.speed.jobjs[3] = GObj_GetJObjAtIndex(gobj, 5);
            ud->u.speed.jobjs[2] = GObj_GetJObjAtIndex(gobj, 4);
            ud->u.speed.jobjs[1] = GObj_GetJObjAtIndex(gobj, 3);
            ud->u.speed.jobjs[0] = GObj_GetJObjAtIndex(gobj, 2);
        } else {
            ud->u.speed.jobjs[4] = NULL;
            ud->u.speed.jobjs[3] = NULL;
            ud->u.speed.jobjs[2] = GObj_GetJObjAtIndex(gobj, 4);
            ud->u.speed.jobjs[1] = GObj_GetJObjAtIndex(gobj, 3);
            ud->u.speed.jobjs[0] = GObj_GetJObjAtIndex(gobj, 2);
        }
        ud->u.speed.var_loop_jobj = NULL;
        if (w->screen_split <= 1) {
            ud->u.speed.needle = GObj_GetJObjAtIndex(gobj, 3);
        } else {
            ud->u.speed.needle = NULL;
        }
    }
    s->gobj[view_player] = gobj;
}

void ifDestroyAllSpeed(void) {
    IfWork* w = ifGetWork();
    IfPlyCharSceneSet* s = &w->speed;
    s32 i;
    for (i = 0; i < 4; i++) {
        if (s->gobj[i] != NULL) {
            ifDestroyGObj(s->gobj[i]);
            s->gobj[i] = NULL;
        }
    }
}
