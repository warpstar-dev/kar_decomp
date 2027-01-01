#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/gxcolor.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/ifwork.h"
#include "game/lbarchive.h"
#include "game/gmglobal.h"
#include "game/grlib.h"
#include "game/iflib.h"
#include "game/lbairride.h"
#include "game/lbaudio.h"
#include "game/gmlib.h"
#include "game/plclearchecker.h"
#include "game/mnmenu.h"
#include "game/plwork.h"
#include "game/rider.h"

void ifShowHp(s32 i) {
    IfWork* w = ifGetWork();
    if (w->hp.gobj[i] != NULL) {
        ifSetVisible(w->hp.gobj[i]);
    }
}

void ifHideHp(s32 i) {
    IfWork* w = ifGetWork();
    if (w->hp.gobj[i] != NULL) {
        ifSetHidden(w->hp.gobj[i]);
    }
}

static inline f32 absf(f32 x)
{
    if (x < 0.0f) {
        x = -x;
    }
    return x;
}

static inline void approach(f32* v, f32 target, f32 step)
{
    if (absf(target - *v) <= step) {
        *v = target;
    } else if (*v < target) {
        *v += step;
    } else {
        *v -= step;
    }
}

static void ifHPThink(HSD_GObj* gobj) {
    f32 cur;
    f32 ratio;
    f32 diff;
    s32 idx;
    f32 max;
    s32 frame;
    IfData* d = gobj->user_data;
    HSD_MObj* mat;
    HSD_JObj* jobj = gobj->hsd_obj;
    s8 col;
    s32 flag;
    s32 anim;

    HSD_JObjAnimAll(jobj);
    idx = d->player;
    if (RiderGObj_IsOnMachine(plGetRiderGObj(idx)) == 0) {
        d->u.hp.var_snap_timer = 1;
        d->u.hp.visible = 0;
    } else {
        d->u.hp.visible = 1;
    }
    cur = plGetHp(idx);
    max = plGetHpMax(idx);
    if (0.0f == max) {
        ratio = 0.0f;
    } else {
        ratio = cur / max;
    }
    if (d->u.hp.var_snap_timer >= 0) {
        d->u.hp.var_snap_timer--;
        d->u.hp.hp = cur;
        d->u.hp.hp_max = max;
        d->u.hp.hp_trail = cur;
        d->u.hp.prev_hp = cur;
    } else {
        flag = 0;
        if (max <= d->u.hp.hp_max && cur > d->u.hp.hp) {
            flag = 1;
        }
        approach(&d->u.hp.hp, cur, 5.0f);
        approach(&d->u.hp.hp_max, max, 5.0f);
        if (d->u.hp.hp_trail < cur) {
            diff = cur - d->u.hp.hp_trail;
            if (diff < 0.0f) {
                diff = -diff;
            }
            if (diff <= 4.0f) {
                d->u.hp.hp_trail = cur;
            } else {
                d->u.hp.hp_trail += 4.0f;
            }
        } else {
            diff = cur - d->u.hp.hp_trail;
            if (diff < 0.0f) {
                diff = -diff;
            }
            if (diff <= 0.25f) {
                d->u.hp.hp_trail = cur;
            } else {
                d->u.hp.hp_trail -= 0.25f;
            }
        }
        if (d->u.hp.hp_trail > d->u.hp.hp_max) {
            d->u.hp.hp_trail = d->u.hp.hp_max;
        }
    }
    HSD_JObjSetTranslateY(d->u.hp.hp_jobj, 0.05f * d->u.hp.hp);
    HSD_JObjSetTranslateY(d->u.hp.max_jobj, 0.05f * d->u.hp.hp_max);
    HSD_JObjSetTranslateY(d->u.hp.trail_jobj, 0.05f * d->u.hp.hp_trail);
    if (d->u.hp.damaged != 0) {
        d->u.hp.damage_timer--;
        if (d->u.hp.damage_timer <= 0) {
            d->u.hp.damaged = 0;
            HSD_JObjReqAnimAll(jobj, 0.0f);
            JObj_SetAllAOBJRateByFlags(jobj, 0xFFFF, 0.0f);
        }
    } else if (cur < d->u.hp.prev_hp) {
        d->u.hp.damaged = 1;
        d->u.hp.damage_timer = 15;
        HSD_JObjReqAnimAll(jobj, 0.0f);
        JObj_SetAllAOBJRateByFlags(jobj, 0xFFFF, 1.0f);
        HSD_JObjAnimAll(jobj);
    }
    d->u.hp.prev_hp = cur;
    frame = gmGetPlyColor(idx);
    if (d->u.hp.damaged != 0) {
        d->u.hp.blink++;
        if (d->u.hp.blink > 1) {
            frame = 20;
            if (d->u.hp.blink > 2) {
                d->u.hp.blink = 0;
            }
        }
    } else if (ratio <= 0.25f) {
        d->u.hp.blink++;
        if (d->u.hp.blink > 5) {
            frame = 20;
            if (d->u.hp.blink > 10) {
                d->u.hp.blink = 0;
            }
        }
    }
    if (frame == 20) {
        anim = frame;
    } else {
        anim = gmGetColorAnimFrame(frame);
    }
    ifUpdateElement(d->u.hp.color_jobj, anim);
    JObj_SetMObjAnimFrameAndRate(d->u.hp.color_jobj, anim, 0.0f);
    JObj_PauseTOBJAnimOnFrame(d->u.hp.color_jobj, anim);
    {
        /* bar colour by remaining hp: > 75 %, > 50 %, > 25 %, the rest */
        GXColor pal[4] = { { 0x2E, 0x87, 0xFF, 0x00 }, { 0x00, 0xCF, 0x00, 0x00 },
                           { 0xFF, 0xC3, 0x00, 0x00 }, { 0xFF, 0x00, 0x00, 0x00 } };
        if (ratio > 0.75f) {
            col = 0;
        } else if (ratio > 0.5f) {
            col = 1;
        } else if (ratio > 0.25f) {
            col = 2;
        } else {
            col = 3;
        }
        {
            u8 r = pal[col].r;
            u8 g = pal[col].g;
            u8 b = pal[col].b;
            mat = d->u.hp.bar_jobj->u.dobj->mobj;
            mat->mat->diffuse.r = r;
            mat->mat->diffuse.g = g;
            mat->mat->diffuse.b = b;
        }
    }
    if (gmCheckFreezeGameFlag(3)) {
        flag = 0;
    }
    if (flag == 1) {
        if (d->u.hp.sfx_track == -1) {
            d->u.hp.sfx_track = lbaudio_PlaySFXFullVolume(SFX_city_kaifuku_lp);
            d->u.hp.sfx_timer = 12;
        } else if (d->u.hp.sfx_timer > 0) {
            d->u.hp.sfx_timer--;
        }
    } else if (flag == 0) {
        if (d->u.hp.sfx_track != -1) {
            if (d->u.hp.sfx_timer <= 0) {
                lbaudio_StopTrackHandleChain(d->u.hp.sfx_track);
                d->u.hp.sfx_track = -1;
            } else if (d->u.hp.sfx_timer > 0) {
                d->u.hp.sfx_timer--;
            }
        }
    }
}

void ifInitHPHUD(void) {
    IfWork* w = ifGetWork();
    IfPlyCharSceneSet* out = &ifGetWork()->hp;
    struct HSD_Archive** arch = ifGetScreenArchive();

    switch (gmGetPlyViewNum()) {
    case 1:
        lbArchive_LoadSections(*arch, &out->scene_models[0][0], "ScInfHp_scene_models", 0);
        break;
    case 2:
        lbArchive_LoadSections(*arch, &out->scene_models[0][1], "ScInfHp2_scene_models", 0);
        break;
    default:
        lbArchive_LoadSections(*arch, &out->scene_models[0][2], "ScInfHp4_scene_models", 0);
        break;
    }
    if (gmGetCurrentMajor() == 6 && !CityTrial_GetCityMode() && gmIsInCity() == 1) {
        return;
    }
    switch (gmGetPlyViewNum()) {
    case 1:
        lbArchive_LoadSections(*arch, &out->scene_models[1][0], "ScInfHpd_scene_models", 0);
        lbArchive_LoadSections(*arch, &out->scene_models[2][0], "ScInfHpm_scene_models", 0);
        break;
    case 2:
        lbArchive_LoadSections(*arch, &out->scene_models[1][1], "ScInfHpd2_scene_models", 0);
        lbArchive_LoadSections(*arch, &out->scene_models[2][1], "ScInfHpm2_scene_models", 0);
        break;
    default:
        lbArchive_LoadSections(*arch, &out->scene_models[1][2], "ScInfHpd4_scene_models", 0);
        lbArchive_LoadSections(*arch, &out->scene_models[2][2], "ScInfHpm4_scene_models", 0);
        break;
    }
}

static void ifHpGX(HSD_GObj* gobj, s32 pass) {
    if (((IfData*) gobj->user_data)->u.hp.visible != 0) {
        ifRender(gobj, pass);
    }
}

#define GET_JOBJS(d, gobj)                                  \
    d->u.hp.hp_jobj = GObj_GetJObjAtIndex(gobj, 2);         \
    d->u.hp.max_jobj = GObj_GetJObjAtIndex(gobj, 5);         \
    d->u.hp.trail_jobj = GObj_GetJObjAtIndex(gobj, 3);         \
    d->u.hp.bar_jobj = GObj_GetJObjAtIndex(gobj, 8);         \
    d->u.hp.color_jobj = GObj_GetJObjAtIndex(gobj, 7);

void ifCreateHPBar(s32 idx, s32 slot) {
    IfPlyCharSceneSet* res = &ifGetWork()->hp;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    DynamicModelDesc** desc;
    IfData* d;

    if (gmGetPlyRiderKind(idx) == 1) {
        if (gmGetPlyViewNum() == 1) {
            desc = res->scene_models[1][0];
        } else if (gmGetPlyViewNum() == 2) {
            desc = res->scene_models[1][1];
        } else {
            desc = res->scene_models[1][2];
        }
    } else if (gmGetPlyRiderKind(idx) == 2) {
        if (gmGetPlyViewNum() == 1) {
            desc = res->scene_models[2][0];
        } else if (gmGetPlyViewNum() == 2) {
            desc = res->scene_models[2][1];
        } else {
            desc = res->scene_models[2][2];
        }
    } else {
        if (gmGetPlyViewNum() == 1) {
            desc = res->scene_models[0][0];
        } else if (gmGetPlyViewNum() == 2) {
            desc = res->scene_models[0][1];
        } else {
            desc = res->scene_models[0][2];
        }
    }
    gobj = ifCreatePlayerElementAtPos(slot, (*desc)->joint, ifHpGX, 1);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc((HSD_GObj*)gobj, ifHPThink, 0x14);
    JObj_ReplaceMatAnimAll(jobj, *desc, 0.0f, 0.0f);
    d = ifAddData(gobj, 0xC, idx, slot);
    d->u.hp.var_snap_timer = 5;
    d->u.hp.blink = 0;
    d->u.hp.damage_timer = 0;
    d->u.hp.damaged = 0;
    d->u.hp.visible = 0;
    d->u.hp.hp = plGetHp(idx);
    d->u.hp.hp_max = plGetHpMax(idx);
    d->u.hp.hp_trail = d->u.hp.hp;
    d->u.hp.prev_hp = plGetHp(idx);
    d->u.hp.sfx_track = -1;
    d->u.hp.sfx_timer = 0;
    if (gmGetPlyRiderKind(idx) == 1) {
        if (gmGetPlyViewNum() <= 1) {
            GET_JOBJS(d, gobj);
        } else if (gmGetPlyViewNum() == 2) {
            GET_JOBJS(d, gobj);
        } else {
            GET_JOBJS(d, gobj);
        }
    } else if (gmGetPlyRiderKind(idx) == 2) {
        if (gmGetPlyViewNum() <= 1) {
            GET_JOBJS(d, gobj);
        } else if (gmGetPlyViewNum() == 2) {
            GET_JOBJS(d, gobj);
        } else {
            GET_JOBJS(d, gobj);
        }
    } else {
        if (gmGetPlyViewNum() <= 1) {
            GET_JOBJS(d, gobj);
        } else if (gmGetPlyViewNum() == 2) {
            GET_JOBJS(d, gobj);
        } else {
            GET_JOBJS(d, gobj);
        }
    }
    res->gobj[slot] = gobj;
}

void ifStopHpSfx(s32 i) {
    IfWork* w = ifGetWork();
    HSD_GObj* gobj = w->hp.gobj[i];
    if (gobj != NULL) {
        IfData* d = gobj->user_data;
        if (d != NULL && d->u.hp.sfx_track != -1) {
            lbaudio_StopTrackHandleChain(d->u.hp.sfx_track);
            d->u.hp.sfx_track = -1;
        }
    }
}

void ifDestroyAllHp(void) {
    IfWork* w = ifGetWork();
    IfPlyCharSceneSet* res;
    s32 i;
    res = &w->hp;
    for (i = 0; i < 4; i++) {
        if (res->gobj[i] != NULL) {
            ifDestroyGObj(res->gobj[i]);
            res->gobj[i] = NULL;
        }
    }
}
