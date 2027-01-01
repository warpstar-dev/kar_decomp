#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnmenu.h"
#include "game/mnpanel.h"
#include "game/mnglobal.h"
#include "game/lbairride.h"
#include "game/lbarchive.h"
#include "game/mnlib.h"

/* City Trial result all-rank panels. */

void mnCreateResultAllrankCtText(HSD_GObj* o) {
    Vec3 buf;
    MnResultCtAllrankPanel* s = o->user_data;

    mnGetResultRposCtPos(s->player, &buf);
    switch (s->kind) {
    case 0: {
        s8 min = s->time_min;
        s8 sec = s->time_sec;
        s8 csec = s->time_csec;

        mnCreateResultAllrankCtTimeText(s->player, &buf, min, sec, csec, s->blank);
        break;
    }
    case 8: {
        s16 num = s->ival;

        mnCreateResultAllrankCtEnemyCountText(s->player, &buf, num, 3, s->blank);
        break;
    }
    case 6: {
        s16 num = s->ival;

        mnCreateResultAllrankCtEnemyCountText(s->player, &buf, num, 3, s->blank);
        break;
    }
    case 7: {
        s16 num = s->ival;

        mnCreateResultAllrankCtEnemyCountText(s->player, &buf, num, 3, s->blank);
        break;
    }
    case 1: {
        f32 dist = s->fval;

        mnCreateResultAllrankCtDistText(s->player, &buf, dist, 3, 1, s->blank);
        break;
    }
    case 2: {
        f32 dist = s->fval;

        mnCreateResultAllrankCtDistText(s->player, &buf, dist, 4, 1, s->blank);
        break;
    }
    case 3: {
        f32 dist = s->fval;

        mnCreateResultAllrankCtDistText(s->player, &buf, dist, 4, 0, s->blank);
        break;
    }
    case 4: {
        s32 points = s->ival;

        mnCreateResultAllrankCtPointsText(s->player, &buf, points, 3, s->blank);
        break;
    }
    case 5: {
        s32 points = s->ival;

        mnCreateResultAllrankCtPointsText(s->player, &buf, points, 4, s->blank);
        break;
    }
    }
}

static inline void updPos(HSD_GObj* gobj)
{
    MnResultCtAllrankPanel* d = gobj->user_data;
    JObj_GetWorldPosition(d->jobj[0], NULL, &d->pos[0]);
    JObj_GetWorldPosition(d->jobj[1], NULL, &d->pos[1]);
}

/* Plain static: compiled here, so its "jobj.h", "jobj", "scale" open the .sdata pool ahead of
   the aobj strings of the functions below; auto-inlined into its callers, the out-of-line copy is stripped. */
static void updScale(HSD_GObj* gobj)
{
    MnResultCtAllrankPanel* d = gobj->user_data;
    HSD_JObjGetScale(d->jobj[0], &d->scale[0]);
    HSD_JObjGetScale(d->jobj[1], &d->scale[1]);
}

void mnSkipResultAllrankCtIntro(s8 idx)
{
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->resultct.allrank.gobj[(s8)idx];
    if (gobj != NULL) {
        HSD_JObj* jobj = gobj->hsd_obj;
        MnResultCtAllrankPanel* w = gobj->user_data;
        Vec3 v;

        HSD_JObjReqAnim(w->jobj[3], HSD_AObjGetEndFrame(w->jobj[3]->aobj));
        HSD_AObjSetRate(w->jobj[3]->aobj, 0.0f);
        HSD_JObjAnim(w->jobj[3]);
        HSD_JObjReqAnim(w->jobj[5], HSD_AObjGetEndFrame(w->jobj[5]->aobj));
        HSD_AObjSetRate(w->jobj[5]->aobj, 0.0f);
        HSD_JObjAnim(w->jobj[5]);
        w->timer = 0;
        mnGetResultRposCtPos(w->player, &v);
        HSD_JObjSetTranslate(jobj, &v);
        {
            MnResultCtAllrankPanel* w2 = gobj->user_data;
            JObj_GetWorldPosition(w2->jobj[0], 0, &w2->pos[0]);
            JObj_GetWorldPosition(w2->jobj[1], 0, &w2->pos[1]);
        }
        {
            MnResultCtAllrankPanel* w2 = gobj->user_data;
            { HSD_JObj* j0 = w2->jobj[0]; Vec3* d0 = &w2->scale[0]; HSD_JObjGetScale(j0, d0); }
            { HSD_JObj* j1 = w2->jobj[1]; Vec3* d1 = &w2->scale[1]; HSD_JObjGetScale(j1, d1); }
        }
        mnCreateResultAllrankCtText(gobj);
        mnShowResultSiconCt(w->player);
        mnShowResultKiconCt(w->player);
    }
}

void mnSetResultAllrankCtKind(s8 i, s8 kind) {
    MnGlobal* m = mnGetGlobal();
    HSD_GObj* g = m->resultct.allrank.gobj[i];
    if (g != NULL) {
        ((MnResultCtAllrankPanel*) g->user_data)->kind = kind;
    }
}

void mnSetResultAllrankCtValue(s8 i, s32 ival, f32 fval) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->resultct.allrank.gobj[i];
    if (g != NULL) {
        MnResultCtAllrankPanel* w = g->user_data;
        w->ival = ival;
        w->fval = fval;
    }
}

void mnSetResultAllrankCtTime(s8 i, s8 time_min, s8 time_sec, s8 time_csec) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->resultct.allrank.gobj[i];
    if (g != NULL) {
        MnResultCtAllrankPanel* w = g->user_data;
        w->time_min = time_min;
        w->time_sec = time_sec;
        w->time_csec = time_csec;
    }
}

void mnSetResultAllrankCtBlank(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->resultct.allrank.gobj[i];
    if (g != NULL) {
        MnResultCtAllrankPanel* w = g->user_data;
        w->blank = 1;
    }
}

void mnGetResultAllrankCtSiconScale(s8 i, Vec3* out) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->resultct.allrank.gobj[i];
    if (g != NULL) {
        *out = ((MnResultCtAllrankPanel*)g->user_data)->scale[0];
    }
}

void mnGetResultAllrankCtKiconScale(s8 i, Vec3* out) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->resultct.allrank.gobj[i];
    if (g != NULL) {
        *out = ((MnResultCtAllrankPanel*)g->user_data)->scale[1];
    }
}

void mnGetResultAllrankCtSiconPos(s8 i, Vec3* out) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->resultct.allrank.gobj[i];
    if (g != NULL) {
        *out = ((MnResultCtAllrankPanel*)g->user_data)->pos[0];
    }
}

void mnGetResultAllrankCtKiconPos(s8 i, Vec3* out) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->resultct.allrank.gobj[i];
    if (g != NULL) {
        *out = ((MnResultCtAllrankPanel*)g->user_data)->pos[1];
    }
}

static void mnResultAllrankCtThink(HSD_GObj* gobj)
{
    HSD_JObj* jobj;
    MnResultCtAllrankPanel* d;
    Vec3 v;

    d = gobj->user_data;
    jobj = gobj->hsd_obj;

    if (d->start_delay > 0) {
        if (--d->start_delay <= 0) {
            HSD_AObjSetRate(d->jobj[3]->aobj, 1.0f);
            HSD_AObjSetRate(d->jobj[5]->aobj, 1.0f);
            d->timer = 0xAC;
        }
    }
    HSD_JObjAnimAll(jobj);
    mnGetResultRposCtPos(d->player, &v);
    HSD_JObjSetTranslate(jobj, &v);
    updPos(gobj);
    updScale(gobj);
    if (d->timer > 0) {
        d->timer--;
        if (d->timer <= 0) {
            mnCreateResultAllrankCtText(gobj);
            mnShowResultSiconCt(d->player);
            mnShowResultKiconCt(d->player);
        }
    }
}

void mnLoadResultAllrankCtSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResultCtArchive(), &d->resultct.allrank, "ScMenResultAllrankCt_scene_models", 0);
}

void mnCreateResultAllrankCt(s8 player, s8 a, s8 color, s8 placement) {
    MnPlySceneSet* s = &mnGetGlobal()->resultct.allrank;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnResultCtAllrankPanel* w;
    Vec3 pos;

    gobj = mnCreateGObj((*s->scene_models)->joint, 2, 0);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnResultAllrankCtThink, 1);
    mnAddAnim(jobj, *s->scene_models, 0.0f, 0.0f);
    w = mnAddElementData(gobj, 0x8E);
    w->player = player;
    w->var_player = a;
    w->color = color;
    w->placement = placement;
    w->start_delay = player * 7 + 1;
    w->timer = 0;
    w->blank = 0;
    w->jobj[3] = GObj_GetJObjAtIndex(gobj, 1);
    w->jobj[0] = GObj_GetJObjAtIndex(gobj, 4);
    w->jobj[1] = GObj_GetJObjAtIndex(gobj, 3);
    w->jobj[2] = GObj_GetJObjAtIndex(gobj, 2);
    w->jobj[5] = GObj_GetJObjAtIndex(gobj, 5);
    w->jobj[4] = GObj_GetJObjAtIndex(gobj, 6);
    if (a < 4) {
        JObj_SetFrameAndRateMOBJ(w->jobj[2], color, 0.0f);
    } else {
        JObj_SetFrameAndRateMOBJ(w->jobj[2], 0xA, 0.0f);
    }
    JObj_SetFrameAndRateTOBJ(w->jobj[2], a, 0.0f);
    JObj_SetFrameAndRate(w->jobj[4], placement, 0.0f);
    mnGetResultRposCtPos(player, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    updPos(gobj);
    updScale(gobj);
    s->gobj[player] = gobj;
}

static inline void destroy(s8 i) {
    MnGlobal* m = mnGetGlobal();
    HSD_GObj** g = m->resultct.allrank.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroyResultAllrankCt(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        destroy(i);
    }
}
