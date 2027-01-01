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
#include "game/plwork.h"

void ifShowKeyBom(s32 i) {
    IfWork* w = ifGetWork();
    if (w->keybom.gobj[i] != NULL) {
        ifSetVisible(w->keybom.gobj[i]);
    }
}

void ifHideKeyBom(s32 i) {
    IfWork* w = ifGetWork();
    if (w->keybom.gobj[i] != NULL) {
        ifSetHidden(w->keybom.gobj[i]);
    }
}

static inline void setColor(HSD_GObj* o, u8 v) {
    HSD_MObj* m = ((IfData*) o->user_data)->u.keybom.blink_jobj->u.dobj->mobj;
    m->mat->diffuse.r = v;
    m->mat->diffuse.g = v;
    m->mat->diffuse.b = v;
}

static void ifKeyBomThink(HSD_GObj* o) {
    IfWork* w;
    s32 idx;
    HSD_JObj* jobj;
    IfData* d;
    s8 st;
    s32 n;

    w = ifGetWork();
    d = o->user_data;
    jobj = o->hsd_obj;
    idx = d->player;
    st = plGetCopyKind(idx);

    if (st == 4) {
        n = (s32)(6.0f * plGetBombChargeRatio(idx)) * 10;
        if (n != d->u.keybom.frame) {
            d->u.keybom.frame = n;
            JObj_ReplaceMatAnimAll(jobj, *w->keybom.scene_models, (f32)d->u.keybom.frame, 0.0f);
        }
        if (n >= 60) {
            d->u.keybom.blink++;
            if (d->u.keybom.blink == 4) {
                setColor(o, 0xFF);
            } else if (d->u.keybom.blink >= 5) {
                d->u.keybom.blink = 0;
                setColor(o, 0);
            }
        }
    } else if (st == 5 || st == 2) {
        ifDestroyKeyBom(idx);
    } else {
        if (d->u.keybom.timer == 120) {
            setColor(o, 0xFF);
            JObj_SetAllAOBJRateByFlags(jobj, 0xFFFF, 0.0f);
        }
        d->u.keybom.timer--;
        if (d->u.keybom.timer <= 0) {
            ifDestroyKeyBom(idx);
        }
    }
    HSD_JObjAnimAll(jobj);
}

void ifLoadKeyBomSceneModels(void) {
    IfWork* w = ifGetWork();
    lbArchive_LoadSections(*ifGetCommonArchive(), &w->keybom, "ScInfKeyBom_scene_models", 0);
}

void ifCreateKeyBom(s32 player, s32 idx) {
    IfWork* w = ifGetWork();
    IfPlySceneSet* s = &w->keybom;
    HSD_GObj** slot = (HSD_GObj**)s + idx;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    IfData* ud;
    Vec3 scale;

    if (slot[1] != NULL) {
        ifDestroyKeyBom(idx);
    }
    if (player >= 4 || idx >= 4) {
        return;
    }
    {
    gobj = ifCreatePlayerGObj(idx, (*s->scene_models)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, ifKeyBomThink, 0x14);
    JObj_ReplaceMatAnimAll(jobj, *s->scene_models, 0.0f, 0.0f);
    ud = ifAddData(gobj, 0x1C, player, idx);
    ud->u.keybom.frame = 0;
    ud->u.keybom.blink = 0;
    ud->u.keybom.timer = 0x78;
    ud->u.keybom.blink_jobj = GObj_GetJObjAtIndex(gobj, 1);
    ud->shown = ((IfData*) w->citystats_gobj[idx]->user_data)->shown;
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

void ifDestroyKeyBom(s32 idx) {
    IfWork* w = (IfWork*)((u8*)ifGetWork() + idx * 4);
    if (w->keybom.gobj[0] != NULL) {
        ifDestroyGObj(w->keybom.gobj[0]);
        w->keybom.gobj[0] = NULL;
        ifClearCityStatsKeyBomShown(idx);
    }
}

void ifDestroyAllKeyBom(void) {
    s32 i;
    (u8*)ifGetWork();
    for (i = 0; i < 4; i++) {
        ifDestroyKeyBom(i);
    }
}
