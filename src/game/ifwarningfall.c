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
#include "game/lbaudio.h"
#include "game/plclearchecker.h"

void ifShowWarningFall(s32 i) {
    IfWork* w = ifGetWork();
    if (w->warningfall.gobj[i] != NULL) {
        ifSetVisible(w->warningfall.gobj[i]);
    }
}

void ifHideWarningFall(s32 i) {
    IfWork* w = ifGetWork();
    if (w->warningfall.gobj[i] != NULL) {
        ifSetHidden(w->warningfall.gobj[i]);
    }
}

void ifWarningFallThink(HSD_GObj* gobj) {
    HSD_JObj* jobj;
    IfData* d;
    u8 kind;
    f32 f;
    f32 rate;

    ifGetWork();
    d = gobj->user_data;
    jobj = gobj->hsd_obj;
    kind = d->player;
    if (plIsFallDeath(kind) == 1) {
        ifDestroyWarningFall(kind);
        return;
    }
    f = plGetBoundsDist(kind);
    if (f > 100.0f) {
        ifDestroyWarningFall(kind);
        return;
    }
    if (f > 70.0f) {
        JObj_SetAllAOBJRateByFlags(jobj, 0xFFFF, 1.0f);
    } else {
        if (f <= 0.0f) {
            rate = 3.0f;
        } else {
            rate = 2.0f * ((70.0f - f) / 70.0f) + 1.0f;
        }
        if (rate >= 3.0f) {
            rate = 3.0f;
        }
        JObj_SetAllAOBJRateByFlags(jobj, 0xFFFF, rate);
    }
    HSD_JObjAnimAll(jobj);
    if (fn_JObj_IsMatAnimRewinded(jobj) == 1) {
        d->u.warningfall.loops--;
        if (d->u.warningfall.loops <= 0) {
            ifDestroyWarningFall(kind);
        }
    }
}

void ifIndexWarningFallSymbol(void) {
    IfWork* w = ifGetWork();
    lbArchive_LoadSections(*ifGetCommonArchive(), &w->warningfall, "ScInfWarningfall_scene_models", 0);
}

void ifCreateWarningFall(s32 player, s32 idx) {
    IfPlySceneSet* s;
    HSD_GObj** slot;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    IfData* d;
    Vec3 scale;

    s = &ifGetWork()->warningfall;
    if (player >= 4 || idx >= 4) {
        return;
    }
    slot = (HSD_GObj**)s + idx;
    if (slot[1] != NULL) {
        return;
    }
    gobj = ifCreatePlayerGObj(idx, (*s->scene_models)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, ifWarningFallThink, 0x14);
    JObj_ReplaceMatAnimAll(jobj, *s->scene_models, 0.0f, 1.0f);
    d = ifAddData(gobj, 0xE, player, idx);
    d->u.warningfall.loops = 3;
    d->u.warningfall.siren_sfx = 0;
    HSD_JObjGetScale(jobj, &scale);
    if (gmGetPlyViewNum() == 2) {
        scale.x *= 1.2f;
        scale.y *= 1.2f;
        scale.z *= 1.2f;
    }
    HSD_JObjSetScale(jobj, &scale);
    d->u.warningfall.siren_sfx = lbaudio_PlaySFXFullVolume(SFX_info_siren);
    slot[1] = gobj;
}

void ifDestroyWarningFall(s8 i) {
    IfWork* w = ifGetWork();
    IfData* d;
    if (w->warningfall.gobj[i] != NULL) {
        d = w->warningfall.gobj[i]->user_data;
        if (d->u.warningfall.siren_sfx != 0) {
            lbaudio_StopTrackHandleChain(d->u.warningfall.siren_sfx);
            d->u.warningfall.siren_sfx = 0;
        }
        ifDestroyGObj(w->warningfall.gobj[i]);
        w->warningfall.gobj[i] = NULL;
    }
}

static inline void release(s8 i) {
    IfData* d;
    IfWork* w = (IfWork*)((void**)ifGetWork() + i);
    if (w->warningfall.gobj[0] != NULL) {
        d = w->warningfall.gobj[0]->user_data;
        if (d->u.warningfall.siren_sfx != 0) {
            lbaudio_StopTrackHandleChain(d->u.warningfall.siren_sfx);
            d->u.warningfall.siren_sfx = 0;
        }
        ifDestroyGObj(w->warningfall.gobj[0]);
        w->warningfall.gobj[0] = NULL;
    }
}

void ifDestroyAllWarningFall(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        release(i);
    }
}
