#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/ifwork.h"
#include "game/gmglobal.h"
#include "game/lbarchive.h"
#include "game/plclearchecker.h"
#include "game/lbairride.h"

void ifShowDistance(s32 i) {
    IfWork* w = ifGetWork();
    if (w->distance.gobj[i] != NULL) {
        ifSetVisible(w->distance.gobj[i]);
    }
}

void ifHideDistance(s32 i) {
    IfWork* w = ifGetWork();
    if (w->distance.gobj[i] != NULL) {
        ifSetHidden(w->distance.gobj[i]);
    }
}

void ifDistanceThink(HSD_GObj* gobj) {
    GmGlobal* g;
    f32 v;
    s32 n;
    IfData* d;
    s32 shown;
    s32 digit;

    g = gmGetGlobalP();
    d = gobj->user_data;
    shown = 0;
    v = g->race.dist[d->player] / 0.3047879934310913f;
    if (v < 0.0f) {
        v = 0.0f;
    }
    if (d->u.distance.shown_dist != v) {
        d->u.distance.shown_dist = v;
        n = v;
        digit = n / 100000 % 10;
        if (digit != 0) {
            shown++;
            HSD_JObjClearFlags(d->u.distance.jobj[0], 0x10);
            JObj_PauseTOBJAnimOnFrame(d->u.distance.jobj[0], digit);
        } else {
            HSD_JObjSetFlags(d->u.distance.jobj[0], 0x10);
        }
        digit = n / 10000 % 10;
        if ((digit | shown) != 0) {
            shown++;
            HSD_JObjClearFlags(d->u.distance.jobj[1], 0x10);
            JObj_PauseTOBJAnimOnFrame(d->u.distance.jobj[1], digit);
        } else {
            HSD_JObjSetFlags(d->u.distance.jobj[1], 0x10);
        }
        digit = n / 1000 % 10;
        if ((digit | shown) != 0) {
            shown++;
            HSD_JObjClearFlags(d->u.distance.jobj[2], 0x10);
            JObj_PauseTOBJAnimOnFrame(d->u.distance.jobj[2], digit);
        } else {
            HSD_JObjSetFlags(d->u.distance.jobj[2], 0x10);
        }
        digit = n / 100 % 10;
        if ((digit | shown) != 0) {
            shown++;
            HSD_JObjClearFlags(d->u.distance.jobj[3], 0x10);
            JObj_PauseTOBJAnimOnFrame(d->u.distance.jobj[3], digit);
        } else {
            HSD_JObjSetFlags(d->u.distance.jobj[3], 0x10);
        }
        digit = n / 10 % 10;
        if ((digit | shown) != 0) {
            HSD_JObjClearFlags(d->u.distance.jobj[4], 0x10);
            JObj_PauseTOBJAnimOnFrame(d->u.distance.jobj[4], digit);
        } else {
            HSD_JObjSetFlags(d->u.distance.jobj[4], 0x10);
        }
        JObj_PauseTOBJAnimOnFrame(d->u.distance.jobj[5], n % 10);
    }
}

void ifLoadDistanceSceneModels(void)
{
    IfPlySceneSet* base = &ifGetWork()->distance;
    struct HSD_Archive** p = ifGetScreenArchive();

    switch (gmGetPlyViewNum()) {
    case 1:
        lbArchive_LoadSections(*p, base, "ScInfDistance1_scene_models", 0);
        break;
    case 2:
        lbArchive_LoadSections(*p, base, "ScInfDistance2_scene_models", 0);
        break;
    default:
        lbArchive_LoadSections(*p, base, "ScInfDistance4_scene_models\0\0\0\0", 0);
        break;
    }
}

#undef HSD_JObjSetMtxDirty

void ifCreateDistance(s32 player, s32 idx) {
    Vec3 scale;
    IfPlySceneSet* s;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    IfData* d;

    s = &(ifGetWork())->distance;
    if (player >= 4 || idx >= 4) {
        return;
    }
    gobj = ifCreatePlayerElement(idx, (*s->scene_models)->joint);
    jobj = gobj->hsd_obj;
    switch (gmGetPlyViewNum()) {
    case 1:
        scale.x = scale.y = scale.z = 0.65f;
        HSD_JObjSetScale(jobj, &scale);
        HSD_JObjSetTranslateX(jobj, 32.0f);
        break;
    case 2:
        scale.x = scale.y = scale.z = 1.1f;
        HSD_JObjSetScale(jobj, &scale);
        HSD_JObjSetTranslateX(jobj, 47.0f);
        break;
    default:
        scale.x = scale.y = scale.z = 0.8f;
        HSD_JObjSetScale(jobj, &scale);
        HSD_JObjSetTranslateX(jobj, 19.0f + HSD_JObjGetTranslationX(jobj));
        break;
    }
    HSD_GObj_SetupProc(gobj, ifDistanceThink, 0x14);
    JObj_ReplaceMatAnimAll(jobj, *s->scene_models, 0.0f, 0.0f);
    d = ifAddData(gobj, 0x31, player, idx);
    s->gobj[idx] = gobj;
    d->u.distance.shown_dist = (-1.0f);
    d->u.distance.jobj[0] = GObj_GetJObjAtIndex(gobj, 6);
    d->u.distance.jobj[1] = GObj_GetJObjAtIndex(gobj, 5);
    d->u.distance.jobj[2] = GObj_GetJObjAtIndex(gobj, 4);
    d->u.distance.jobj[3] = GObj_GetJObjAtIndex(gobj, 3);
    d->u.distance.jobj[4] = GObj_GetJObjAtIndex(gobj, 2);
    d->u.distance.jobj[5] = GObj_GetJObjAtIndex(gobj, 1);
}

void ifDestroyAllDistance(void) {
    s32 i;
    IfPlySceneSet* s;
    IfWork* w = ifGetWork();
    s = &w->distance;
    for (i = 0; i < 4; i++) {
        if (s->gobj[i] != NULL) {
            ifDestroyGObj(s->gobj[i]);
            s->gobj[i] = NULL;
        }
    }
}
