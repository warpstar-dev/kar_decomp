#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/ifwork.h"
#include "game/plwork.h"
#include "game/lbarchive.h"
#include "game/lbairride.h"
#include "game/plclearchecker.h"
#include "game/iflib.h"

void ifShowKeyPla(s32 idx) {
    IfWork* w = ifGetWork();
    if (w->keypla.gobj[idx] != NULL) {
        ifSetVisible(w->keypla.gobj[idx]);
    }
}

void ifHideKeyPla(s32 idx) {
    IfWork* w = ifGetWork();
    if (w->keypla.gobj[idx] != NULL) {
        ifSetHidden(w->keypla.gobj[idx]);
    }
}

void ifKeyPlaThink(HSD_GObj* gobj) {
    HSD_JObj* jobj;
    IfData* ud;
    IfWork* w;
    s32 a;
    s32 b;
    f32 f;
    s32 n;
    HSD_MObj* mobj;

    w = ifGetWork();
    ud = gobj->user_data;
    jobj = gobj->hsd_obj;
    a = ud->player;
    b = ud->view_player;
    if (plGetCopyKind(a) == 5) {
        f = plGetPlasmaChargeRatio(a);
        HSD_JObjReqAnimAll(ud->u.keypla.gauge_jobj, 100.0f * f);
        if (ud->u.keypla.charge > f) {
            mobj = ud->u.keypla.gauge_jobj->u.dobj->mobj;
            mobj->mat->diffuse.r = 0xFF;
            mobj->mat->diffuse.g = 0xFF;
            mobj->mat->diffuse.b = 0xFF;
            ud->u.keypla.level = 0;
        } else {
            mobj = ud->u.keypla.gauge_jobj->u.dobj->mobj;
            mobj->mat->diffuse.r = 0;
            mobj->mat->diffuse.g = 0;
            mobj->mat->diffuse.b = 0;
        }
        ud->u.keypla.charge = f;
        n = 5.0f * f;
        if (ud->u.keypla.level != n) {
            ud->u.keypla.level = n;
            ud->u.keypla.blink = 0;
            HSD_JObjReqAnimAll(ud->u.keypla.level_jobj, n * 20 - 20);
        } else {
            if (++ud->u.keypla.blink >= 20) {
                ud->u.keypla.blink = 10;
                HSD_JObjReqAnimAll(ud->u.keypla.level_jobj, n * 20 - 10);
            }
        }
    } else {
        ifDestroyKeyPla(b);
        return;
    }
    ud->shown = ((IfData*) w->citystats_gobj[b]->user_data)->shown;
    HSD_JObjAnimAll(jobj);
}

void ifLoadKeyPlaSceneModels(void) {
    IfWork* w = ifGetWork();
    lbArchive_LoadSections(*ifGetCommonArchive(), &w->keypla, "ScInfKeyPla_scene_models", 0);
}

f32 STRUCT_FLOAT_COUNT_1805DD778;

void ifCreateKeyPla(s32 player, s32 idx) {
    IfWork* w = ifGetWork();
    IfPlySceneSet* s = &w->keypla;
    HSD_GObj** slot = (HSD_GObj**)s + idx;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    IfData* ud;
    Vec3 scale;

    if (slot[1] != NULL) {
        ifDestroyKeyPla(idx);
    }
    if (player >= 4 || idx >= 4) {
        return;
    }
    {
    gobj = ifCreatePlayerGObj(idx, (*s->scene_models)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, ifKeyPlaThink, 0x14);
    JObj_ReplaceMatAnimAll(jobj, *s->scene_models, 0.0f, 1.0f);
    ud = ifAddData(gobj, 0x1D, player, idx);
    ud->u.keypla.level = ud->u.keypla.blink = 0;
    STRUCT_FLOAT_COUNT_1805DD778 = ud->u.keypla.charge = 0.0f;
    ud->u.keypla.gauge_jobj = GObj_GetJObjAtIndex(gobj, 1);
    ud->u.keypla.level_jobj = GObj_GetJObjAtIndex(gobj, 2);
    HSD_JObjGetScale(jobj, &scale);
    if (gmGetPlyViewNum() == 2) {
        scale.x *= 1.8f;
        scale.y *= 1.8f;
        scale.z *= 1.8f;
    } else if (gmGetPlyViewNum() >= 3) {
        scale.x *= 1.6f;
        scale.y *= 1.6f;
        scale.z *= 1.6f;
    }
    HSD_JObjSetScale(jobj, &scale);
    slot[1] = gobj;
    }
}

void ifDestroyKeyPla(s32 idx) {
    IfWork* w = (IfWork*)((u8*)ifGetWork() + idx * 4);
    if (w->keypla.gobj[0] != NULL) {
        ifDestroyGObj(w->keypla.gobj[0]);
        w->keypla.gobj[0] = NULL;
        ifClearCityStatsKeyPlaShown(idx);
    }
}

void ifDestroyAllKeyPla(void) {
    s32 i;
    (u8*)ifGetWork();
    for (i = 0; i < 4; i++) {
        ifDestroyKeyPla(i);
    }
}
