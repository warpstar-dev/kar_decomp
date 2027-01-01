#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/mnmenu.h"
#include "game/lbarchive.h"

/* Result-screen board2 panel (mnGetGlobal()->resultct.board2, two MnResultCtBoard2Entry). playAnim / holdAnim are plain statics:
   -inline auto expands them, their literals are pooled at the definition. */

void mnSetResultBoard2CtKind(s8 kind) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->resultct.board2.gobj[0];
    if (gobj != NULL) {
        ((MnResultCtBoard2Panel*)gobj->user_data)->kind = kind;
    }
}

void mnSetResultBoard2CtTime(s8 i, s8 time_min, s8 time_sec, s8 time_csec) {
    HSD_GObj* o = mnGetGlobal()->resultct.board2.gobj[0];
    if (o != NULL) {
        MnResultCtBoard2Panel* w = o->user_data;
        w->e[i].time_min = time_min;
        w->e[i].time_sec = time_sec;
        w->e[i].time_csec = time_csec;
    }
}

void mnSetResultBoard2CtWinCount(s8 i, s8 win_count) {
    HSD_GObj* o = mnGetGlobal()->resultct.board2.gobj[0];
    if (o != NULL) {
        MnResultCtBoard2Panel* w = o->user_data;
        w->e[i].win_count = win_count;
    }
}

void mnSetResultBoard2CtValue(s8 i, s32 ival, f32 fval) {
    HSD_GObj* o = mnGetGlobal()->resultct.board2.gobj[0];
    if (o != NULL) {
        MnResultCtBoard2Panel* w = o->user_data;
        w->e[i].ival = ival;
        w->e[i].fval = fval;
    }
}

void mnCreateResultBoard2CtText(HSD_GObj* gobj, s8 idx)
{
    MnResultCtBoard2Panel* d = gobj->user_data;

    switch (d->kind) {
    case 0: {
        s8 min = d->e[idx].time_min;
        s8 sec = d->e[idx].time_sec;
        s8 csec = d->e[idx].time_csec;

        mnCreateResultBoard2CtTimeText(idx, &d->e[idx].pos[3], min, sec, csec);
        break;
    }
    case 8: {
        s32 num = d->e[idx].ival;

        mnCreateResultBoard2CtEnemyCountText(idx, &d->e[idx].pos[3], num, 3);
        break;
    }
    case 6: {
        s32 num = d->e[idx].ival;

        mnCreateResultBoard2CtEnemyCountText(idx, &d->e[idx].pos[3], num, 3);
        break;
    }
    case 7: {
        s32 num = d->e[idx].ival;

        mnCreateResultBoard2CtEnemyCountText(idx, &d->e[idx].pos[3], num, 3);
        break;
    }
    case 1: {
        f32 dist = d->e[idx].fval;

        mnCreateResultBoard2CtDistText(idx, &d->e[idx].pos[3], 3, 1, dist);
        break;
    }
    case 2: {
        f32 dist = d->e[idx].fval;

        mnCreateResultBoard2CtDistText(idx, &d->e[idx].pos[3], 4, 1, dist);
        break;
    }
    case 3: {
        f32 dist = d->e[idx].fval;

        mnCreateResultBoard2CtDistText(idx, &d->e[idx].pos[3], 4, 0, dist);
        break;
    }
    case 4: {
        s32 points = d->e[idx].ival;

        mnCreateResultBoard2CtPointsText(idx, &d->e[idx].pos[3], points, 3);
        break;
    }
    case 5: {
        s32 points = d->e[idx].ival;

        mnCreateResultBoard2CtPointsText(idx, &d->e[idx].pos[3], points, 4);
        break;
    }
    }
}

void mnStartResultBoard2CtIntro(void) {
    HSD_GObj* o = mnGetGlobal()->resultct.board2.gobj[0];
    if (o != NULL) {
        MnResultCtBoard2Panel* w = o->user_data;
        w->timer = 8;
    }
}

void mnSkipAllResultBoard2CtIntro(void) {
    HSD_GObj* o = mnGetGlobal()->resultct.board2.gobj[0];
    s32 i;
    if (o == NULL) {
        return;
    }
    ((MnResultCtBoard2Panel*)o->user_data)->timer = 0;
    for (i = 0; i < 2; i++) {
        mnSkipResultBoard2CtIntro(i);
    }
}

void mnSetResultBoard2CtRetired(s8 i) {
    HSD_GObj* o = mnGetGlobal()->resultct.board2.gobj[0];
    if (o != NULL) {
        MnResultCtBoard2Panel* w = o->user_data;
        w->e[i].status = 1;
    }
}

/* an entry's animated joints (jobj 0 / 4 and the jobj 8 tree): play from frame */
static void playAnim(MnResultCtBoard2Entry* e, f32 frame)
{
    HSD_JObjReqAnim(e->jobj[0], frame);
    HSD_JObjReqAnim(e->jobj[4], frame);
    HSD_JObjReqAnimAll(e->jobj[8], frame);
    HSD_AObjSetRate(e->jobj[0]->aobj, 1.0f);
    HSD_AObjSetRate(e->jobj[4]->aobj, 1.0f);
    JObj_SetAllAOBJRateByFlags(e->jobj[8], 0xFFFF, 1.0f);
    HSD_JObjAnim(e->jobj[0]);
    HSD_JObjAnim(e->jobj[4]);
    HSD_JObjAnimAll(e->jobj[8]);
}

/* ... stopped on frame 129 */
static void holdAnim(MnResultCtBoard2Entry* e)
{
    HSD_JObjReqAnim(e->jobj[0], 129.0f);
    HSD_JObjReqAnim(e->jobj[4], 129.0f);
    HSD_JObjReqAnimAll(e->jobj[8], 129.0f);
    HSD_AObjSetRate(e->jobj[0]->aobj, 0.0f);
    HSD_AObjSetRate(e->jobj[4]->aobj, 0.0f);
    JObj_SetAllAOBJRateByFlags(e->jobj[8], 0xFFFF, 0.0f);
    HSD_JObjAnim(e->jobj[0]);
    HSD_JObjAnim(e->jobj[4]);
    HSD_JObjAnimAll(e->jobj[8]);
}

void mnSetResultBoard2CtPlayer(s8 i, s8 player) {
    HSD_GObj* o = mnGetGlobal()->resultct.board2.gobj[0];
    if (o != NULL) {
        MnResultCtBoard2Panel* w = o->user_data;
        w->e[i].player = player;
        JObj_SetFrameAndRateTOBJ(w->e[i].jobj[6], player, 0.0f);
    }
}

void mnSetResultBoard2CtColor(s8 i, s8 color) {
    HSD_GObj* o = mnGetGlobal()->resultct.board2.gobj[0];
    if (o != NULL) {
        MnResultCtBoard2Panel* base = o->user_data;
        base->e[i].color = color;
        JObj_SetFrameAndRateMOBJ(base->e[i].jobj[1], color, 0.0f);
        JObj_SetFrameAndRateMOBJ(base->e[i].jobj[5], color, 0.0f);
        JObj_SetFrameAndRateMOBJ(base->e[i].jobj[6], color, 0.0f);
    }
}

void fn_mnReopenResultBoard2Ct(s8 idx)
{
    HSD_GObj* m = mnGetGlobal()->resultct.board2.gobj[0];
    if (m != NULL) {
        MnResultCtBoard2Panel* p = m->user_data;
        switch (p->e[idx].status) {
        case 0:
            p->e[idx].state = 2;
            p->e[idx].timer = 0x80;
            HSD_JObjReqAnim(p->e[idx].jobj[0], 0.0f);
            HSD_JObjReqAnim(p->e[idx].jobj[4], 0.0f);
            HSD_JObjReqAnimAll(p->e[idx].jobj[8], 0.0f);
            HSD_AObjSetRate(p->e[idx].jobj[0]->aobj, 1.0f);
            HSD_AObjSetRate(p->e[idx].jobj[4]->aobj, 1.0f);
            JObj_SetAllAOBJRateByFlags(p->e[idx].jobj[8], 0xFFFF, 1.0f);
            HSD_JObjAnim(p->e[idx].jobj[0]);
            HSD_JObjAnim(p->e[idx].jobj[4]);
            HSD_JObjAnimAll(p->e[idx].jobj[8]);
            mnOpenResultRankCt(idx);
            mnHideResultSiconbigCt(idx);
            mnHideResultKiconCtBoard(idx);
            HSD_JObjSetFlagsAll(p->e[idx].jobj[7], 0x10);
            mnDestroyResultBoardCtTexts(idx);
            mnDestroySisWinCountText(idx);
            break;
        case 1:
            mnShowResultRetireCt(idx);
            break;
        }
    }
}

static inline void updatePos(HSD_GObj* obj)
{
    MnResultCtBoard2Panel* p;
    s32 i;
    p = obj->user_data;
    for (i = 0; i < 2; i++) {
        JObj_GetWorldPosition(p->e[i].jobj[2], NULL, &p->e[i].pos[1]);
        JObj_GetWorldPosition(p->e[i].jobj[3], NULL, &p->e[i].pos[2]);
        JObj_GetWorldPosition(p->e[i].jobj[4], NULL, &p->e[i].pos[0]);
        JObj_GetWorldPosition(p->e[i].jobj[0], NULL, &p->e[i].pos[3]);
        HSD_JObjGetScale(p->e[i].jobj[2], &p->e[i].scale);
    }
}

void mnSkipResultBoard2CtIntro(s8 idx)
{
    HSD_GObj* obj;
    MnResultCtBoard2Panel* arr;
    obj = mnGetGlobal()->resultct.board2.gobj[0];
    if (obj == NULL) {
        return;
    }
    arr = obj->user_data;
    switch (arr->e[idx].status) {
    case 0:
        arr->e[idx].timer = 0;
        arr->e[idx].state = 0;
        HSD_JObjReqAnim(arr->e[idx].jobj[0], 129.0f);
        HSD_JObjReqAnim(arr->e[idx].jobj[4], 129.0f);
        HSD_JObjReqAnimAll(arr->e[idx].jobj[8], 129.0f);
        HSD_AObjSetRate(arr->e[idx].jobj[0]->aobj, 0.0f);
        HSD_AObjSetRate(arr->e[idx].jobj[4]->aobj, 0.0f);
        JObj_SetAllAOBJRateByFlags(arr->e[idx].jobj[8], 0xFFFF, 0.0f);
        HSD_JObjAnim(arr->e[idx].jobj[0]);
        HSD_JObjAnim(arr->e[idx].jobj[4]);
        HSD_JObjAnimAll(arr->e[idx].jobj[8]);
        updatePos(obj);
        mnSkipResultRankCtIntro(idx);
        mnShowResultSiconbigCt(idx);
        mnShowResultKiconCtBoard(idx);
        if (arr->e[idx].win_count > 0) {
            HSD_JObjClearFlagsAll(arr->e[idx].jobj[7], 0x10);
            mnCreateResultBoard2CtWinCountText(idx, &arr->e[idx].pos[0], arr->e[idx].win_count);
        }
        mnCreateResultBoard2CtText(obj, idx);
        break;
    case 1:
        arr->e[idx].state = 0;
        arr->e[idx].timer = 0;
        mnSkipResultRetireCtIntro(idx);
        break;
    }
}

void fn_mnCloseResultBoard2Ct(s8 idx)
{
    HSD_GObj* m = mnGetGlobal()->resultct.board2.gobj[0];
    if (m != NULL) {
        MnResultCtBoard2Panel* p = m->user_data;
        switch (p->e[idx].status) {
        case 0:
            p->e[idx].state = 3;
            p->e[idx].timer = 0xA;
            HSD_JObjReqAnim(p->e[idx].jobj[0], 130.0f);
            HSD_JObjReqAnim(p->e[idx].jobj[4], 130.0f);
            HSD_JObjReqAnimAll(p->e[idx].jobj[8], 130.0f);
            HSD_AObjSetRate(p->e[idx].jobj[0]->aobj, 1.0f);
            HSD_AObjSetRate(p->e[idx].jobj[4]->aobj, 1.0f);
            JObj_SetAllAOBJRateByFlags(p->e[idx].jobj[8], 0xFFFF, 1.0f);
            HSD_JObjAnim(p->e[idx].jobj[0]);
            HSD_JObjAnim(p->e[idx].jobj[4]);
            HSD_JObjAnimAll(p->e[idx].jobj[8]);
            mnCloseResultRankCt(idx);
            mnHideResultSiconbigCt(idx);
            mnHideResultKiconCtBoard(idx);
            HSD_JObjSetFlagsAll(p->e[idx].jobj[7], 0x10);
            mnDestroyResultBoardCtTexts(idx);
            mnDestroySisWinCountText(idx);
            break;
        case 1:
            mnHideResultRetireCt(idx);
            break;
        }
    }
}

void mnGetResultBoard2CtSiconbigScale(s8 i, Vec3* out) {
    HSD_GObj* o = mnGetGlobal()->resultct.board2.gobj[0];
    if (o != NULL) {
        MnResultCtBoard2Panel* w = o->user_data;
        *out = w->e[i].scale;
    }
}

void mnGetResultBoard2CtSiconbigPos(s8 i, Vec3* out) {
    HSD_GObj* o = mnGetGlobal()->resultct.board2.gobj[0];
    if (o != NULL) {
        MnResultCtBoard2Panel* w = o->user_data;
        *out = w->e[i].pos[1];
    }
}

void mnGetResultBoard2CtKiconPos(s8 i, Vec3* out) {
    HSD_GObj* o = mnGetGlobal()->resultct.board2.gobj[0];
    if (o != NULL) {
        MnResultCtBoard2Panel* w = o->user_data;
        *out = w->e[i].pos[2];
    }
}

static inline void startEnt(s8 idx)
{
    HSD_GObj* m = mnGetGlobal()->resultct.board2.gobj[0];
    if (m != NULL) {
        MnResultCtBoard2Panel* ents = m->user_data;
        switch (ents->e[idx].status) {
        case 0:
            ents->e[idx].state = 1;
            ents->e[idx].timer = 0x80;
            playAnim(&ents->e[idx], 0.0f);
            mnOpenResultRankCt(idx);
            mnHideResultSiconbigCt(idx);
            mnHideResultKiconCtBoard(idx);
            HSD_JObjSetFlagsAll(ents->e[idx].jobj[7], 0x10);
            mnDestroyResultBoardCtTexts(idx);
            mnDestroySisWinCountText(idx);
            break;
        case 1:
            mnShowResultRetireCt(idx);
            break;
        }
    }
}

static inline void stopEnt(MnResultCtBoard2Panel* ents, MnResultCtBoard2Entry* e, s8 idx)
{
    e->state = 0;
    HSD_AObjSetRate(ents->e[idx].jobj[0]->aobj, 0.0f);
    HSD_AObjSetRate(ents->e[idx].jobj[4]->aobj, 0.0f);
    JObj_SetAllAOBJRateByFlags(ents->e[idx].jobj[8], 0xFFFF, 0.0f);
    mnShowResultSiconbigCt(idx);
    mnShowResultKiconCtBoard(idx);
    if (e->win_count > 0) {
        HSD_JObjClearFlagsAll(e->jobj[7], 0x10);
        mnCreateResultBoard2CtWinCountText(idx, &e->pos[0], e->win_count);
    }
}

void mnResultBoard2CtThink(HSD_GObj* gobj)
{
    MnResultCtBoard2Entry* e;
    s32 i;
    HSD_JObj* jobj = gobj->hsd_obj;
    MnResultCtBoard2Panel* data = gobj->user_data;

    if (data->timer > 0) {
        s32 j;
        data->timer--;
        for (j = 0; j < 2; j++) {
            if (data->timer == (1 - j) * 7) {
                startEnt(j);
            }
        }
    }
    HSD_JObjAnimAll(jobj);
    updatePos(gobj);
    for (i = 0; i < 2; i++) {
        e = &data->e[i];
        switch (e->status) {
        case 0:
            switch (e->state) {
            case 0:
                break;
            case 1:
                e->timer--;
                if (e->timer <= 0) {
                    stopEnt(data, e, i);
                } else if (e->timer == 0x67) {
                    mnCreateResultBoard2CtText(gobj, i);
                }
                break;
            case 2:
                e->timer--;
                if (e->timer <= 0) {
                    stopEnt(data, e, i);
                } else if (e->timer == 0x67) {
                    mnCreateResultBoard2CtText(gobj, i);
                }
                break;
            case 3:
                e->timer--;
                if (e->timer <= 0) {
                    e->state = 0;
                }
                break;
            }
            break;
        case 1:
        case 2:
            break;
        }
    }
}

void mnLoadResultBoard2CtSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResultCtArchive(), &d->resultct.board2, "ScMenResultBoard2Ct_scene_models", 0);
}

void ResultScreen_CreateScore(void)
{
    MnGlobal* data = mnGetGlobal();
    HSD_GObj* g;
    HSD_JObj* jobj;
    MnResultCtBoard2Panel* o;

    g = (HSD_GObj*)mnCreateGObj((*data->resultct.board2.scene_models)->joint, 1, 0x1E);
    jobj = g->hsd_obj;
    HSD_GObj_SetupProc((HSD_GObj*)g, mnResultBoard2CtThink, 1);
    mnAddAnim(jobj, *data->resultct.board2.scene_models, 0.0f,
                0.0f);
    o = mnAddElementData((HSD_GObj*)g, 0x95);
    o->e[0].timer = 0;
    o->e[0].status = 0;
    o->e[1].timer = 0;
    o->e[1].status = 0;
    o->e[0].jobj[0] = GObj_GetJObjAtIndex(g, 7);
    o->e[0].jobj[1] = GObj_GetJObjAtIndex(g, 8);
    o->e[0].jobj[2] = GObj_GetJObjAtIndex(g, 9);
    o->e[0].jobj[3] = GObj_GetJObjAtIndex(g, 6);
    o->e[0].jobj[8] = GObj_GetJObjAtIndex(g, 10);
    o->e[0].jobj[4] = GObj_GetJObjAtIndex(g, 2);
    o->e[0].jobj[7] = GObj_GetJObjAtIndex(g, 5);
    o->e[0].jobj[5] = GObj_GetJObjAtIndex(g, 3);
    o->e[0].jobj[6] = GObj_GetJObjAtIndex(g, 4);
    o->e[1].jobj[0] = GObj_GetJObjAtIndex(g, 0x11);
    o->e[1].jobj[1] = GObj_GetJObjAtIndex(g, 0x12);
    o->e[1].jobj[2] = GObj_GetJObjAtIndex(g, 0x13);
    o->e[1].jobj[3] = GObj_GetJObjAtIndex(g, 0x10);
    o->e[1].jobj[8] = GObj_GetJObjAtIndex(g, 0x14);
    o->e[1].jobj[4] = GObj_GetJObjAtIndex(g, 0x0C);
    o->e[1].jobj[7] = GObj_GetJObjAtIndex(g, 0x0F);
    o->e[1].jobj[5] = GObj_GetJObjAtIndex(g, 0x0D);
    o->e[1].jobj[6] = GObj_GetJObjAtIndex(g, 0x0E);

    data->resultct.board2.gobj[0] = g;
    updatePos(g);
}

void mnDestroyResultBoard2Ct(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->resultct.board2.gobj[0] != NULL) {
        HSD_GObjFree(d->resultct.board2.gobj[0]);
        d->resultct.board2.gobj[0] = NULL;
    }
}
