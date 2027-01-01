#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnlib.h"
#include "game/mnglobal.h"
#include "game/lbairride.h"
#include "game/mnpanel.h"
#include "game/mnmenu.h"
#include "game/lbarchive.h"

/* Result-screen board panel (mnGetGlobal()->resultct.board). playAnim / holdAnim are plain statics: -inline auto expands them,
   their literals are pooled at the definition. */

void mnSetResultBoardCtKind(s8 kind) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->resultct.board.gobj[0];
    if (gobj != NULL) {
        ((MnResultCtBoardPanel*)gobj->user_data)->kind = kind;
    }
}

void mnSetResultBoardCtTime(s8 time_min, s8 time_sec, s8 time_csec) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->resultct.board.gobj[0];
    if (g != NULL) {
        MnResultCtBoardPanel* w = g->user_data;
        w->time_min = time_min;
        w->time_sec = time_sec;
        w->time_csec = time_csec;
    }
}

void mnSetResultBoardCtValue(s32 ival, f32 fval) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->resultct.board.gobj[0];
    if (g != NULL) {
        MnResultCtBoardPanel* w = g->user_data;
        w->ival = ival;
        w->fval = fval;
    }
}

void mnCreateResultBoardCtText(HSD_GObj* o) {
    MnResultCtBoardPanel* w = o->user_data;
    switch (w->kind) {
    case 0: {
        s8 min = w->time_min;
        s8 sec = w->time_sec;
        s8 csec = w->time_csec;

        mnCreateResultBoardCtTimeText(&w->pos[3], min, sec, csec);
        break;
    }
    case 8: {
        s32 num = w->ival;

        mnCreateResultBoardCtEnemyCountText(&w->pos[3], num, 3);
        break;
    }
    case 6: {
        s32 num = w->ival;

        mnCreateResultBoardCtEnemyCountText(&w->pos[3], num, 3);
        break;
    }
    case 7: {
        s32 num = w->ival;

        mnCreateResultBoardCtEnemyCountText(&w->pos[3], num, 3);
        break;
    }
    case 1: {
        f32 dist = w->fval;

        mnCreateResultBoardCtDistText(&w->pos[3], 3, 1, dist);
        break;
    }
    case 2: {
        f32 dist = w->fval;

        mnCreateResultBoardCtDistText(&w->pos[3], 4, 1, dist);
        break;
    }
    case 3: {
        f32 dist = w->fval;

        mnCreateResultBoardCtDistText(&w->pos[3], 4, 0, dist);
        break;
    }
    case 4: {
        s32 points = w->ival;

        mnCreateResultBoardCtPointsText(&w->pos[3], points, 3);
        break;
    }
    case 5: {
        s32 points = w->ival;

        mnCreateResultBoardCtPointsText(&w->pos[3], points, 4);
        break;
    }
    }
}

void mnSetResultBoardCtWinCount(s8 win_count) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->resultct.board.gobj[0];
    if (gobj != NULL) {
        ((MnResultCtBoardPanel*)gobj->user_data)->win_count = win_count;
    }
}

void mnSetResultBoardCtRetired(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->resultct.board.gobj[0];
    if (g != NULL) {
        MnResultCtBoardPanel* w = g->user_data;
        w->status = 1;
    }
}

/* the board's animated joints (jobj 0 / 4 and the jobj 8 tree): play from frame */
static void playAnim(MnResultCtBoardPanel* w, f32 frame)
{
    HSD_JObjReqAnim(w->jobj[0], frame);
    HSD_JObjReqAnim(w->jobj[4], frame);
    HSD_JObjReqAnimAll(w->jobj[8], frame);
    HSD_AObjSetRate(w->jobj[0]->aobj, 1.0f);
    HSD_AObjSetRate(w->jobj[4]->aobj, 1.0f);
    JObj_SetAllAOBJRateByFlags(w->jobj[8], 0xffff, 1.0f);
    HSD_JObjAnim(w->jobj[0]);
    HSD_JObjAnim(w->jobj[4]);
    HSD_JObjAnimAll(w->jobj[8]);
}

/* ... stopped on frame 129 */
static void holdAnim(MnResultCtBoardPanel* w)
{
    HSD_JObjReqAnim(w->jobj[0], 129.0f);
    HSD_JObjReqAnim(w->jobj[4], 129.0f);
    HSD_JObjReqAnimAll(w->jobj[8], 129.0f);
    HSD_AObjSetRate(w->jobj[0]->aobj, 0.0f);
    HSD_AObjSetRate(w->jobj[4]->aobj, 0.0f);
    JObj_SetAllAOBJRateByFlags(w->jobj[8], 0xFFFF, 0.0f);
    HSD_JObjAnim(w->jobj[0]);
    HSD_JObjAnim(w->jobj[4]);
    HSD_JObjAnimAll(w->jobj[8]);
}

void mnSetResultBoardCtPlayer(s8 player) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->resultct.board.gobj[0];
    if (g != NULL) {
        MnResultCtBoardPanel* w = g->user_data;
        w->player = player;
        JObj_SetFrameAndRateTOBJ(w->jobj[6], player, 0.0f);
    }
}

void mnSetResultBoardCtColor(s8 color) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->resultct.board.gobj[0];
    if (g != NULL) {
        MnResultCtBoardPanel* w = g->user_data;
        w->color = color;
        JObj_SetFrameAndRateMOBJ(w->jobj[1], color, 0.0f);
        JObj_SetFrameAndRateMOBJ(w->jobj[5], color, 0.0f);
        JObj_SetFrameAndRateMOBJ(w->jobj[6], color, 0.0f);
    }
}

void fn_mnStartResultBoardCtIntro(void) {
    HSD_GObj* o = mnGetGlobal()->resultct.board.gobj[0];
    MnResultCtBoardPanel* w;
    if (o == NULL) {
        return;
    }
    w = o->user_data;
    switch (w->status) {
    case 0:
        w->state = 1;
        w->timer = 0x80;
        playAnim(w, 0.0f);
        mnOpenResultRankCt(0);
        mnHideResultSiconbigCt(0);
        mnHideResultKiconCtBoard(0);
        mnDestroyResultBoardCtTexts(0);
        HSD_JObjSetFlagsAll(w->jobj[7], 0x10);
        mnDestroySisWinCountText(0);
        break;
    case 1:
        w->state = 1;
        w->timer = 0x11;
        break;
    }
}

void fn_mnReopenResultBoardCt(void) {
    HSD_GObj* o = mnGetGlobal()->resultct.board.gobj[0];
    MnResultCtBoardPanel* w;
    if (o == NULL) {
        return;
    }
    w = o->user_data;
    switch (w->status) {
    case 0:
        w->state = 2;
        w->timer = 0x80;
        playAnim(w, 0.0f);
        mnOpenResultRankCt(0);
        mnHideResultSiconbigCt(0);
        mnHideResultKiconCtBoard(0);
        mnDestroyResultBoardCtTexts(0);
        HSD_JObjSetFlagsAll(w->jobj[7], 0x10);
        mnDestroySisWinCountText(0);
        break;
    case 1:
        mnShowResultRetireCt(0);
        break;
    }
}

/* jobj.h's HSD_JObjGetScale, kept as a copy */

static inline void updatePos(HSD_GObj* obj)
{
    MnResultCtBoardPanel* d2 = obj->user_data;

    JObj_GetWorldPosition(d2->jobj[2], NULL, &d2->pos[1]);
    JObj_GetWorldPosition(d2->jobj[3], NULL, &d2->pos[2]);
    JObj_GetWorldPosition(d2->jobj[4], NULL, &d2->pos[0]);
    JObj_GetWorldPosition(d2->jobj[0], NULL, &d2->pos[3]);
    HSD_JObjGetScale(d2->jobj[2], &d2->scale);
}

void mnSkipResultBoardCtIntro(void)
{
    HSD_GObj* obj;
    MnResultCtBoardPanel* d;

    obj = mnGetGlobal()->resultct.board.gobj[0];
    if (obj == NULL) {
        return;
    }
    d = obj->user_data;
    switch (d->status) {
    case 0:
        d->timer = 0;
        d->state = 0;
        holdAnim(d);
        updatePos(obj);
        mnSkipResultRankCtIntro(0);
        mnShowResultSiconbigCt(0);
        mnShowResultKiconCtBoard(0);
        if (d->win_count > 0) {
            HSD_JObjClearFlagsAll(d->jobj[7], 0x10);
            mnCreateResultBoardCtWinCountText(&d->pos[0], d->win_count);
        }
        mnCreateResultBoardCtText(obj);
        break;
    case 1:
        d->state = 0;
        d->timer = 0;
        mnSkipResultRetireCtIntro(0);
        break;
    }
}

void fn_mnCloseResultBoardCt(void) {
    HSD_GObj* o = mnGetGlobal()->resultct.board.gobj[0];
    MnResultCtBoardPanel* w;
    if (o == NULL) {
        return;
    }
    w = o->user_data;
    switch (w->status) {
    case 0:
        w->state = 3;
        w->timer = 0xa;
        playAnim(w, 130.0f);
        mnCloseResultRankCt(0);
        mnHideResultSiconbigCt(0);
        mnHideResultKiconCtBoard(0);
        mnDestroyResultBoardCtTexts(0);
        HSD_JObjSetFlagsAll(w->jobj[7], 0x10);
        mnDestroySisWinCountText(0);
        break;
    case 1:
        mnHideResultRetireCt(0);
        break;
    }
}

void mnGetResultBoardCtSiconbigScale(Vec3* out) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->resultct.board.gobj[0];
    if (gobj != NULL) {
        *out = ((MnResultCtBoardPanel*)gobj->user_data)->scale;
    }
}

void mnGetResultBoardCtSiconbigPos(Vec3* out) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->resultct.board.gobj[0];
    if (gobj != NULL) {
        *out = ((MnResultCtBoardPanel*)gobj->user_data)->pos[1];
    }
}

void mnGetResultBoardCtKiconPos(Vec3* out) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->resultct.board.gobj[0];
    if (gobj != NULL) {
        *out = ((MnResultCtBoardPanel*)gobj->user_data)->pos[2];
    }
}

static inline void tickWinCount(HSD_GObj* gobj, MnResultCtBoardPanel* s)
{
    s->timer = s->timer - 1;
    if (s->timer <= 0) {
        s->state = 0;
        HSD_AObjSetRate(s->jobj[0]->aobj, 0.0f);
        HSD_AObjSetRate(s->jobj[4]->aobj, 0.0f);
        JObj_SetAllAOBJRateByFlags(s->jobj[8], 0xFFFF, 0.0f);
        mnShowResultSiconbigCt(0);
        mnShowResultKiconCtBoard(0);
        if (s->win_count > 0) {
            HSD_JObjClearFlagsAll(s->jobj[7], 0x10);
            mnCreateResultBoardCtWinCountText(&s->pos[0], s->win_count);
        }
    } else {
        if (s->timer == 0x67) {
            mnCreateResultBoardCtText(gobj);
        }
    }
}

void mnResultBoardCtThink(HSD_GObj* gobj)
{
    MnResultCtBoardPanel* s;
    MnResultCtBoardPanel* p;
    HSD_JObj* q;
    Vec3* d;

    s = gobj->user_data;
    HSD_JObjAnimAll(gobj->hsd_obj);
    p = gobj->user_data;
    JObj_GetWorldPosition(p->jobj[2], NULL, &p->pos[1]);
    JObj_GetWorldPosition(p->jobj[3], NULL, &p->pos[2]);
    JObj_GetWorldPosition(p->jobj[4], NULL, &p->pos[0]);
    JObj_GetWorldPosition(p->jobj[0], NULL, &p->pos[3]);
    q = p->jobj[2];
    d = &p->scale;
    HSD_JObjGetScale(q, d);
    switch (s->status) {
    case 0:
        switch (s->state) {
        case 0:
            break;
        case 1:
            tickWinCount(gobj, s);
            break;
        case 2:
            tickWinCount(gobj, s);
            break;
        case 3:
            s->timer = s->timer - 1;
            if (s->timer <= 0) {
                s->state = 0;
                HSD_AObjSetRate(s->jobj[0]->aobj, 0.0f);
                HSD_AObjSetRate(s->jobj[4]->aobj, 0.0f);
                JObj_SetAllAOBJRateByFlags(s->jobj[8], 0xFFFF, 0.0f);
            }
            break;
        }
        break;
    case 1:
        switch (s->state) {
        case 0:
            break;
        case 1:
            s->timer = s->timer - 1;
            if (s->timer <= 0) {
                s->state = 0;
                mnShowResultRetireCt(0);
            }
            break;
        case 2:
            break;
        }
        break;
    }
}

void mnLoadResultBoardCtSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResultCtArchive(), &d->resultct.board, "ScMenResultBoardCt_scene_models", 0);
}

static inline void initWorkRefs(HSD_GObj* gobj) {
    MnResultCtBoardPanel* p = gobj->user_data;
    HSD_JObj* q;
    Vec3* dd;
    JObj_GetWorldPosition(p->jobj[2], NULL, &p->pos[1]);
    JObj_GetWorldPosition(p->jobj[3], NULL, &p->pos[2]);
    JObj_GetWorldPosition(p->jobj[4], NULL, &p->pos[0]);
    JObj_GetWorldPosition(p->jobj[0], NULL, &p->pos[3]);
    q = p->jobj[2];
    dd = &p->scale;
    HSD_JObjGetScale(q, dd);
}
void mnCreateResultBoardCt(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnResultCtBoardPanel* w;

    gobj = mnCreateGObj((*d->resultct.board.scene_models)->joint, 1, 0x1e);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnResultBoardCtThink, 1);
    mnAddAnim(jobj, *d->resultct.board.scene_models, 0.0f, 0.0f);
    w = mnAddElementData(gobj, 0x94);
    w->timer = 0;
    w->status = 0;
    w->jobj[0] = GObj_GetJObjAtIndex(gobj, 7);
    w->jobj[1] = GObj_GetJObjAtIndex(gobj, 8);
    w->jobj[2] = GObj_GetJObjAtIndex(gobj, 9);
    w->jobj[3] = GObj_GetJObjAtIndex(gobj, 6);
    w->jobj[8] = GObj_GetJObjAtIndex(gobj, 10);
    w->jobj[4] = GObj_GetJObjAtIndex(gobj, 2);
    w->jobj[7] = GObj_GetJObjAtIndex(gobj, 5);
    w->jobj[5] = GObj_GetJObjAtIndex(gobj, 3);
    w->jobj[6] = GObj_GetJObjAtIndex(gobj, 4);
    d->resultct.board.gobj[0] = gobj;
    initWorkRefs(gobj);
}

void mnDestroyResultBoardCt(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->resultct.board.gobj[0] != NULL) {
        HSD_GObjFree(d->resultct.board.gobj[0]);
        d->resultct.board.gobj[0] = NULL;
    }
}
