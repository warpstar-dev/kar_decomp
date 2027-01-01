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

void ifShowStIcon(s32 i) {
    IfPlyStarSceneSet* s;
    IfWork* w = ifGetWork();
    s = &w->sticon;
    if (s->gobj[i] != NULL) {
        ifSetVisible(s->gobj[i]);
    }
    if (s->star_gobj[i] != NULL) {
        ifSetVisible(s->star_gobj[i]);
    }
}

void ifHideStIcon(s32 i) {
    IfPlyStarSceneSet* s;
    IfWork* w = ifGetWork();
    s = &w->sticon;
    if (s->star_gobj[i] != NULL) {
        ifSetHidden(s->star_gobj[i]);
    }
    if (s->gobj[i] != NULL) {
        ifSetHidden(s->gobj[i]);
    }
}

void ifStIconThink(HSD_GObj* gobj) {
    GmGlobal* g = gmGetGlobalP();
    IfData* d = gobj->user_data;
    s32 v;
    v = g->race.score[d->view_player];
    if (d->u.sticon.shown_score != v) {
        d->u.sticon.shown_score = v;
        JObj_PauseTOBJAnimOnFrame(d->u.sticon.jobj[0], (v / 100) % 10);
        JObj_PauseTOBJAnimOnFrame(d->u.sticon.jobj[1], (v / 10) % 10);
        JObj_PauseTOBJAnimOnFrame(d->u.sticon.jobj[2], v % 10);
    }
}

void ifLoadStIconSceneModels(void)
{
    GmGlobalEntryAC8* g = gmGetGlobalP()->ply_desc;
    IfPlyStarSceneSet* out = &ifGetWork()->sticon;
    s8 n = 0;
    struct HSD_Archive** a1 = ifGetStadiumCommonArchive();
    struct HSD_Archive** a2 = ifGetStadiumScreenArchive();
    s32 i;

    lbArchive_LoadSections(*a1, &out->star_models, "ScInfStarIcon_scene_models", 0);
    switch (gmGetPlyViewNum()) {
    case 1:
        lbArchive_LoadSections(*a2, out, "ScInfStIcon1_scene_models", 0);
        break;
    case 2:
        lbArchive_LoadSections(*a2, out, "ScInfStIcon2_scene_models", 0);
        break;
    default:
        lbArchive_LoadSections(*a2, out, "ScInfStIcon4_scene_models", 0);
        break;
    }
    for (i = 0; i < 4; i++) {
        if (g[i].p_kind <= 1 && plIsViewOn(i) == 0) {
            out->star_slot[i] = n++;
        }
    }
}

f32 ifStIconPosTable[][4] = {
    { -9.0f, 18.5f, -15.1f, 12.0f },
    { -9.0f, -4.1f, -15.1f, -10.7f },
    { 20.4f, 18.5f, 14.7f, 12.0f },
    { 20.4f, -4.1f, 14.7f, -10.7f },
};

void ifCreateStIcon(s32 player, s32 idx) {
    IfPlyStarSceneSet* s;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    HSD_JObj* jobj2;
    HSD_GObj* gobj2;
    IfData* d;
    GmGlobalEntryAC8* pl;

    pl = gmGetGlobalP()->ply_desc;
    s = &ifGetWork()->sticon;
    if (player >= 4 || idx >= 4) {
        return;
    }
    if (pl[idx].p_kind > 1) {
        return;
    }
    if (plIsViewOn(idx) != 0) {
        gobj = ifCreatePlayerElement(idx, (*s->scene_models)->joint);
        jobj = gobj->hsd_obj;
    } else {
        gobj2 = ifCreateGObj((*s->star_models)->joint);
        jobj2 = gobj2->hsd_obj;
        ifAddData(gobj2, 0x32, player, idx);
        JObj_ReplaceMatAnimAll(jobj2, *s->star_models, ifGetMachineIconFrame(plGetIsBike(idx), plGetMachineKind(idx)), 0.0f);
        s->star_gobj[idx] = gobj2;
        gobj = ifCreateGObj((*s->scene_models)->joint);
        jobj = gobj->hsd_obj;
        HSD_JObjSetFlagsAll(jobj, 0x10);
        if (ifGetWork()->screen_split < 3) {
            HSD_JObjSetScaleX(jobj2, 0.8f);
            HSD_JObjSetScaleY(jobj2, 0.8f);
            HSD_JObjSetScaleX(jobj, 0.8f);
            HSD_JObjSetScaleY(jobj, 0.8f);
        }
        if (ifGetWork()->screen_split == 1) {
            HSD_JObjSetTranslateX(jobj2, (-25.0f));
            HSD_JObjSetTranslateY(jobj2, (-6.0f) - 5.0f * s->star_slot[idx]);
            HSD_JObjSetTranslateX(jobj, (-41.0f));
            HSD_JObjSetTranslateY(jobj, (-22.5f) - 5.0f * s->star_slot[idx]);
        } else if (ifGetWork()->screen_split == 2) {
            HSD_JObjSetTranslateX(jobj2, 15.0f * s->star_slot[idx] + 2.5f);
            HSD_JObjSetTranslateY(jobj2, 0.0f);
            HSD_JObjSetTranslateX(jobj, 15.0f * s->star_slot[idx] + (-12.0f));
            HSD_JObjSetTranslateY(jobj, 0.5f);
        } else {
            HSD_JObjSetTranslateX(jobj2, ifStIconPosTable[idx][0]);
            HSD_JObjSetTranslateY(jobj2, ifStIconPosTable[idx][1]);
            HSD_JObjSetTranslateX(jobj, ifStIconPosTable[idx][2]);
            HSD_JObjSetTranslateY(jobj, ifStIconPosTable[idx][3]);
        }
    }
    s->gobj[idx] = gobj;
    HSD_GObj_SetupProc(gobj, ifStIconThink, 0x14);
    JObj_ReplaceMatAnimAll(jobj, *s->scene_models, 0.0f, 0.0f);
    d = ifAddData(gobj, 0x32, player, idx);
    d->u.sticon.shown_score = -1;
    d->u.sticon.jobj[0] = GObj_GetJObjAtIndex(gobj, 6);
    d->u.sticon.jobj[1] = GObj_GetJObjAtIndex(gobj, 5);
    d->u.sticon.jobj[2] = GObj_GetJObjAtIndex(gobj, 4);
    HSD_JObjSetFlags(GObj_GetJObjAtIndex(gobj, 1), 0x10);
    HSD_JObjSetFlags(GObj_GetJObjAtIndex(gobj, 3), 0x10);
    HSD_JObjSetFlags(GObj_GetJObjAtIndex(gobj, 2), 0x10);
    if (player < 0) {
        HSD_JObjClearFlags(d->u.sticon.jobj[0], 0x10);
        HSD_JObjClearFlags(d->u.sticon.jobj[1], 0x10);
        HSD_JObjClearFlags(d->u.sticon.jobj[2], 0x10);
        return;
    }
    switch (gmGetRule()) {
    case 0x11:
        HSD_JObjClearFlags(GObj_GetJObjAtIndex(gobj, 1), 0x10);
        break;
    case 0xD:
        HSD_JObjClearFlags(GObj_GetJObjAtIndex(gobj, 3), 0x10);
        break;
    case 0x15:
        HSD_JObjClearFlags(GObj_GetJObjAtIndex(gobj, 2), 0x10);
        break;
    }
}

void ifDestroyAllStIcon(void) {
    s32 i;
    IfPlyStarSceneSet* s;
    IfWork* w = ifGetWork();
    s = &w->sticon;
    for (i = 0; i < 4; i++) {
        if (s->star_gobj[i] != NULL) {
            ifDestroyGObj(s->star_gobj[i]);
            s->star_gobj[i] = NULL;
        }
        if (s->gobj[i] != NULL) {
            ifDestroyGObj(s->gobj[i]);
            s->gobj[i] = NULL;
        }
    }
}
