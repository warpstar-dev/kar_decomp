#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/ifwork.h"
#include "game/gmglobal.h"
#include "game/lbarchive.h"
#include "game/plclearchecker.h"
#include "game/lbairride.h"

void ifShowWidth(s32 i) {
    IfWork* w = ifGetWork();
    if (w->width.gobj[i] != NULL) {
        ifSetVisible(w->width.gobj[i]);
    }
}

void ifHideWidth(s32 i) {
    IfWork* w = ifGetWork();
    if (w->width.gobj[i] != NULL) {
        ifSetHidden(w->width.gobj[i]);
    }
}

void ifWidthThink(HSD_GObj* gobj) {
    s32 v;
    f32 f;
    IfData* d;
    GmGlobal* g;
    g = gmGetGlobalP();
    d = gobj->user_data;
    f = g->race.dist[d->view_player] / 0.304788f;
    if (f < 0.0f) {
        f = 0.0f;
    }
    if (d->u.width.shown_dist != f) {
        d->u.width.shown_dist = f;
        v = f;
        JObj_PauseTOBJAnimOnFrame(d->u.width.jobj[0], (v / 1000) % 10);
        JObj_PauseTOBJAnimOnFrame(d->u.width.jobj[1], (v / 100) % 10);
        JObj_PauseTOBJAnimOnFrame(d->u.width.jobj[2], (v / 10) % 10);
        JObj_PauseTOBJAnimOnFrame(d->u.width.jobj[3], v % 10);
        JObj_PauseTOBJAnimOnFrame(d->u.width.jobj[4], (s32)(10.0f * f) % 10);
        JObj_PauseTOBJAnimOnFrame(d->u.width.jobj[5], (s32)(100.0f * f) % 10);
    }
}

void ifLoadWidthSceneModels(void) {
    GmGlobalEntryAC8* g;
    IfPlyStarSceneSet* p;
    s8 n;
    struct HSD_Archive** a;
    struct HSD_Archive** b;
    s32 i;

    g = gmGetGlobalP()->ply_desc;
    p = &ifGetWork()->width;
    n = 0;
    a = ifGetStadiumCommonArchive();
    b = ifGetStadiumScreenArchive();
    lbArchive_LoadSections(*a, &p->star_models, "ScInfStarIcon_scene_models", 0);
    switch (gmGetPlyViewNum()) {
    case 1:
        lbArchive_LoadSections(*b, p, "ScInfWidth1_scene_models", 0);
        break;
    case 2:
        lbArchive_LoadSections(*b, p, "ScInfWidth2_scene_models", 0);
        break;
    default:
        lbArchive_LoadSections(*b, p, "ScInfWidth4_scene_models", 0);
        break;
    }
    for (i = 0; i < 4; i++) {
        if (g[i].p_kind <= 1 && plIsViewOn(i) == 0) {
            p->star_slot[i] = n;
            n++;
        }
    }
}

f32 ifFlightDistancePosTable[][4] = {
    { -14.0f, 17.8f, -15.1f, 12.0f },
    { -14.0f, -4.9f, -15.1f, -10.7f },
    { 15.4f, 17.8f, 14.7f, 12.0f },
    { 15.4f, -4.9f, 14.7f, -10.7f },
};

void ifCreateFlightDistanceMachineIconElement(s32 player, s32 idx) {
    IfPlyStarSceneSet* s;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    HSD_JObj* jobj2;
    HSD_GObj* gobj2;
    IfData* d;

    gmGetGlobalP();
    s = &ifGetWork()->width;
    if (player >= 4 || idx >= 4) {
        return;
    }
    if (plIsViewOn(idx) != 0) {
        gobj = ifCreatePlayerElement(idx, (*s->scene_models)->joint);
        jobj = gobj->hsd_obj;
    } else {
        gobj2 = ifCreateGObj((*s->star_models)->joint);
        jobj2 = gobj2->hsd_obj;
        ifAddData(gobj2, 0x2F, player, idx);
        JObj_ReplaceMatAnimAll(jobj2, *s->star_models, ifGetMachineIconFrame(plGetIsBike(idx), plGetMachineKind(idx)), 0.0f);
        s->star_gobj[idx] = gobj2;
        gobj = ifCreateGObj((*s->scene_models)->joint);
        jobj = gobj->hsd_obj;
        HSD_JObjSetFlags(GObj_GetJObjAtIndex(gobj, 1), 0x10);
        if (ifGetWork()->screen_split < 3) {
            HSD_JObjSetScaleX(jobj2, 0.8f);
            HSD_JObjSetScaleY(jobj2, 0.8f);
            HSD_JObjSetScaleX(jobj, 0.8f);
            HSD_JObjSetScaleY(jobj, 0.8f);
        }
        if (ifGetWork()->screen_split == 1) {
            HSD_JObjSetTranslateX(jobj2, (-25.0f));
            HSD_JObjSetTranslateY(jobj2, (-6.0f) - 5.0f * s->star_slot[idx]);
            HSD_JObjSetTranslateX(jobj, (-36.0f));
            HSD_JObjSetTranslateY(jobj, (-22.0f) - 5.0f * s->star_slot[idx]);
        } else if (ifGetWork()->screen_split == 2) {
            HSD_JObjSetTranslateX(jobj2, 15.0f * s->star_slot[idx] + 2.5f);
            HSD_JObjSetTranslateY(jobj2, 0.0f);
            HSD_JObjSetTranslateX(jobj, 15.0f * s->star_slot[idx] + (-8.5f));
            HSD_JObjSetTranslateY(jobj, 1.5f);
        } else {
            HSD_JObjSetTranslateX(jobj2, ifFlightDistancePosTable[idx][0]);
            HSD_JObjSetTranslateY(jobj2, ifFlightDistancePosTable[idx][1]);
            HSD_JObjSetTranslateX(jobj, ifFlightDistancePosTable[idx][2]);
            HSD_JObjSetTranslateY(jobj, ifFlightDistancePosTable[idx][3]);
        }
    }
    s->gobj[idx] = gobj;
    HSD_GObj_SetupProc(gobj, ifWidthThink, 0x14);
    JObj_ReplaceMatAnimAll(jobj, *s->scene_models, 0.0f, 0.0f);
    d = ifAddData(gobj, 0x30, player, idx);
    d->u.width.shown_dist = (-1.0f);
    d->u.width.jobj[0] = GObj_GetJObjAtIndex(gobj, 7);
    d->u.width.jobj[1] = GObj_GetJObjAtIndex(gobj, 6);
    d->u.width.jobj[2] = GObj_GetJObjAtIndex(gobj, 5);
    d->u.width.jobj[3] = GObj_GetJObjAtIndex(gobj, 4);
    d->u.width.jobj[4] = GObj_GetJObjAtIndex(gobj, 3);
    d->u.width.jobj[5] = GObj_GetJObjAtIndex(gobj, 2);
}

void ifDestroyAllWidth(void) {
    s32 i;
    IfPlyStarSceneSet* s;
    IfWork* w = ifGetWork();
    s = &w->width;
    for (i = 0; i < 4; i++) {
        if (s->gobj[i] != NULL) {
            ifDestroyGObj(s->gobj[i]);
            s->gobj[i] = NULL;
        }
    }
}
