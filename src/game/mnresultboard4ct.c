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

/* Result-screen board4 panel (mnGetGlobal()->resultct.board4, MnResultCtBoard4Entry e[4]). playAnim / holdAnim are plain statics:
   -inline auto expands them, their literals are pooled at the definition. */

void mnSetResultBoard4CtKind(s8 kind) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->resultct.board4.gobj[0];
    if (gobj != NULL) {
        ((MnResultCtBoard4Panel*)gobj->user_data)->kind = kind;
    }
}

void mnSetResultBoard4CtTime(s8 i, s8 time_min, s8 time_sec, s8 time_csec) {
    HSD_GObj* o = mnGetGlobal()->resultct.board4.gobj[0];
    if (o != NULL) {
        MnResultCtBoard4Panel* w = o->user_data;
        w->e[i].time_min = time_min;
        w->e[i].time_sec = time_sec;
        w->e[i].time_csec = time_csec;
    }
}

void mnSetResultBoard4CtWinCount(s8 i, s8 win_count) {
    HSD_GObj* o = mnGetGlobal()->resultct.board4.gobj[0];
    if (o != NULL) {
        MnResultCtBoard4Panel* w = o->user_data;
        w->e[i].win_count = win_count;
    }
}

void mnSetResultBoard4CtValue(s8 i, s32 ival, f32 fval) {
    HSD_GObj* o = mnGetGlobal()->resultct.board4.gobj[0];
    if (o != NULL) {
        MnResultCtBoard4Panel* w = o->user_data;
        w->e[i].ival = ival;
        w->e[i].fval = fval;
    }
}

void mnCreateResultBoard4CtText(HSD_GObj* gobj, s8 slot)
{
    MnResultCtBoard4Panel* sub = gobj->user_data;
    switch (sub->kind) {
    case 0: {
        s8 min = sub->e[slot].time_min;
        s8 sec = sub->e[slot].time_sec;
        s8 csec = sub->e[slot].time_csec;

        mnCreateResultBoard4CtTimeText(slot, &sub->e[slot].pos[3], min, sec, csec);
        break;
    }
    case 8: {
        s32 num = sub->e[slot].ival;

        mnCreateResultBoard4CtEnemyCountText(slot, &sub->e[slot].pos[3], num, 3);
        break;
    }
    case 6: {
        s32 num = sub->e[slot].ival;

        mnCreateResultBoard4CtEnemyCountText(slot, &sub->e[slot].pos[3], num, 3);
        break;
    }
    case 7: {
        s32 num = sub->e[slot].ival;

        mnCreateResultBoard4CtEnemyCountText(slot, &sub->e[slot].pos[3], num, 3);
        break;
    }
    case 1: {
        f32 dist = sub->e[slot].fval;

        mnCreateResultBoard4CtDistText(slot, &sub->e[slot].pos[3], 3, 1, dist);
        break;
    }
    case 2: {
        f32 dist = sub->e[slot].fval;

        mnCreateResultBoard4CtDistText(slot, &sub->e[slot].pos[3], 4, 1, dist);
        break;
    }
    case 3: {
        f32 dist = sub->e[slot].fval;

        mnCreateResultBoard4CtDistText(slot, &sub->e[slot].pos[3], 4, 0, dist);
        break;
    }
    case 4: {
        s32 points = sub->e[slot].ival;

        mnCreateResultBoard4CtPointsText(slot, &sub->e[slot].pos[3], points, 3);
        break;
    }
    case 5: {
        s32 points = sub->e[slot].ival;

        mnCreateResultBoard4CtPointsText(slot, &sub->e[slot].pos[3], points, 4);
        break;
    }
    }
}

void mnStartResultBoard4CtIntro(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->resultct.board4.gobj[0];
    if (g != NULL) {
        ((MnResultCtBoard4Panel*)g->user_data)->timer = 0x16;
    }
}

void mnSkipAllResultBoard4CtIntro(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->resultct.board4.gobj[0];
    if (g != NULL) {
        s32 i;
        ((MnResultCtBoard4Panel*)g->user_data)->timer = 0;
        for (i = 0; i < 4; i++) {
            mnSkipResultBoard4CtIntro(i);
        }
    }
}

void mnSetResultBoard4CtNa(s8 idx) {
    HSD_GObj* g = mnGetGlobal()->resultct.board4.gobj[0];
    if (g != NULL) {
        MnResultCtBoard4Panel* w = g->user_data;
        w->e[idx].status = 2;
    }
}

void mnSetResultBoard4CtRetired(s8 idx) {
    HSD_GObj* g = mnGetGlobal()->resultct.board4.gobj[0];
    if (g != NULL) {
        MnResultCtBoard4Panel* w = g->user_data;
        w->e[idx].status = 1;
    }
}

/* an entry's animated joints (jobj 0 / 4 and the jobj 8 tree): play from frame */
static void playAnim(MnResultCtBoard4Entry* e, f32 frame)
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
static void holdAnim(MnResultCtBoard4Entry* e)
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

void mnSetResultBoard4CtPlayer(s8 idx, s8 val) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->resultct.board4.gobj[0];
    if (g != NULL) {
        MnResultCtBoard4Panel* p = g->user_data;
        p->e[idx].player = val;
        JObj_SetFrameAndRateTOBJ(p->e[idx].jobj[6], val, 0.0f);
    }
}

void mnSetResultBoard4CtColor(s8 idx, s8 val) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->resultct.board4.gobj[0];
    if (g != NULL) {
        MnResultCtBoard4Panel* s = g->user_data;
        s->e[idx].color = val;
        JObj_SetFrameAndRateMOBJ(s->e[idx].jobj[1], val, 0.0f);
        JObj_SetFrameAndRateMOBJ(s->e[idx].jobj[5], val, 0.0f);
        JObj_SetFrameAndRateMOBJ(s->e[idx].jobj[6], val, 0.0f);
    }
}

void fn_mnReopenResultBoard4Ct(s8 idx)
{
    HSD_GObj* m = mnGetGlobal()->resultct.board4.gobj[0];
    if (m != NULL) {
        MnResultCtBoard4Panel* p = m->user_data;
        switch (p->e[idx].status) {
        case 0:
            p->e[idx].state = 2;
            p->e[idx].timer = 0x80;
            playAnim(&p->e[idx], 0.0f);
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
        case 2:
            break;
        }
    }
}

static inline void updatePos(HSD_GObj* obj)
{
    MnResultCtBoard4Panel* p;
    s32 i;
    p = obj->user_data;
    for (i = 0; i < 4; i++) {
        JObj_GetWorldPosition(p->e[i].jobj[2], NULL, &p->e[i].pos[1]);
        JObj_GetWorldPosition(p->e[i].jobj[3], NULL, &p->e[i].pos[2]);
        JObj_GetWorldPosition(p->e[i].jobj[4], NULL, &p->e[i].pos[0]);
        JObj_GetWorldPosition(p->e[i].jobj[0], NULL, &p->e[i].pos[3]);
        HSD_JObjGetScale(p->e[i].jobj[2], &p->e[i].scale);
    }
}

void mnSkipResultBoard4CtIntro(s8 idx)
{
    HSD_GObj* obj;
    MnResultCtBoard4Panel* arr;
    obj = mnGetGlobal()->resultct.board4.gobj[0];
    if (obj == NULL) {
        return;
    }
    arr = obj->user_data;
    switch (arr->e[idx].status) {
    case 0:
        arr->e[idx].timer = 0;
        arr->e[idx].state = 0;
        holdAnim(&arr->e[idx]);
        updatePos(obj);
        mnSkipResultRankCtIntro(idx);
        mnShowResultSiconbigCt(idx);
        mnShowResultKiconCtBoard(idx);
        if (arr->e[idx].win_count > 0) {
            HSD_JObjClearFlagsAll(arr->e[idx].jobj[7], 0x10);
            mnCreateResultBoard4CtWinCountText(idx, &arr->e[idx].pos[0], arr->e[idx].win_count);
        }
        mnCreateResultBoard4CtText(obj, idx);
        break;
    case 1:
        arr->e[idx].state = 0;
        arr->e[idx].timer = 0;
        mnSkipResultRetireCtIntro(idx);
        break;
    case 2:
        mnSkipResultNaCtIntro(idx);
        break;
    }
}

void fn_mnCloseResultBoard4Ct(s8 idx) {
    HSD_GObj* o = mnGetGlobal()->resultct.board4.gobj[0];
    MnResultCtBoard4Panel* t;
    if (o == NULL) {
        return;
    }
    t = o->user_data;
    switch (t->e[idx].status) {
    case 0:
        t->e[idx].state = 3;
        t->e[idx].timer = 0xa;
        playAnim(&t->e[idx], 130.0f);
        mnCloseResultRankCt(idx);
        mnHideResultSiconbigCt(idx);
        mnHideResultKiconCtBoard(idx);
        HSD_JObjSetFlagsAll(t->e[idx].jobj[7], 0x10);
        mnDestroyResultBoardCtTexts(idx);
        mnDestroySisWinCountText(idx);
        break;
    case 2:
        break;
    case 1:
        mnHideResultRetireCt(idx);
        break;
    }
}

void mnGetResultBoard4CtSiconbigScale(s8 idx, Vec3* out) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->resultct.board4.gobj[0];
    if (g != NULL) {
        MnResultCtBoard4Panel* base = g->user_data;
        *out = base->e[idx].scale;
    }
}

void mnGetResultBoard4CtSiconbigPos(s8 idx, Vec3* out) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->resultct.board4.gobj[0];
    if (g != NULL) {
        MnResultCtBoard4Panel* base = g->user_data;
        *out = base->e[idx].pos[1];
    }
}

void mnGetResultBoard4CtKiconPos(s8 idx, Vec3* out) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->resultct.board4.gobj[0];
    if (g != NULL) {
        MnResultCtBoard4Panel* base = g->user_data;
        *out = base->e[idx].pos[2];
    }
}

static inline void startEnt(s8 idx)
{
    HSD_GObj* m = mnGetGlobal()->resultct.board4.gobj[0];
    if (m != NULL) {
        MnResultCtBoard4Panel* ents = m->user_data;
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
        case 2:
            mnShowResultNaCt(idx);
            break;
        }
    }
}

static inline void stopEnt(MnResultCtBoard4Panel* ents, s8 idx)
{
    HSD_AObjSetRate(ents->e[idx].jobj[0]->aobj, 0.0f);
    HSD_AObjSetRate(ents->e[idx].jobj[4]->aobj, 0.0f);
    JObj_SetAllAOBJRateByFlags(ents->e[idx].jobj[8], 0xFFFF, 0.0f);
}

static inline void stopEntFull(MnResultCtBoard4Panel* ents, MnResultCtBoard4Entry* e, s8 idx)
{
    e->state = 0;
    stopEnt(ents, idx);
    mnShowResultSiconbigCt(idx);
    mnShowResultKiconCtBoard(idx);
    if (e->win_count > 0) {
        HSD_JObjClearFlagsAll(e->jobj[7], 0x10);
        mnCreateResultBoard4CtWinCountText(idx, &e->pos[0], e->win_count);
    }
}

void mnResultBoard4CtThink(HSD_GObj* gobj)
{
    MnResultCtBoard4Entry* e;
    s32 i;
    HSD_JObj* jobj = gobj->hsd_obj;
    MnResultCtBoard4Panel* data = gobj->user_data;

    if (data->timer > 0) {
        s32 j;
        data->timer--;
        for (j = 0; j < 4; j++) {
            if (data->timer == (3 - j) * 7) {
                startEnt(j);
            }
        }
    }
    HSD_JObjAnimAll(jobj);
    updatePos(gobj);
    for (i = 0; i < 4; i++) {
        e = &data->e[i];
        switch (e->status) {
        case 0:
            switch (e->state) {
            case 0:
                break;
            case 1:
                e->timer--;
                if (e->timer <= 0) {
                    stopEntFull(data, e, i);
                } else if (e->timer == 0x67) {
                    mnCreateResultBoard4CtText(gobj, i);
                }
                break;
            case 2:
                e->timer--;
                if (e->timer <= 0) {
                    stopEntFull(data, e, i);
                } else if (e->timer == 0x67) {
                    mnCreateResultBoard4CtText(gobj, i);
                }
                break;
            case 3:
                e->timer--;
                if (e->timer <= 0) {
                    e->state = 0;
                    stopEnt(data, i);
                }
                break;
            }
            break;
        case 1:
            switch (e->state) {
            case 0:
                break;
            case 1:
                e->timer--;
                if (e->timer <= 0) {
                    e->state = 0;
                }
                break;
            case 2:
                break;
            }
            break;
        case 2:
            break;
        }
    }
}

void mnLoadResultBoard4CtSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResultCtArchive(), &d->resultct.board4, "ScMenResultBoard4Ct_scene_models", 0);
}

void mnCreateResultBoard4Ct(void)
{
    MnGlobal* data = mnGetGlobal();
    HSD_GObj* g;
    HSD_JObj* jobj;
    MnResultCtBoard4Panel* o;

    g = (HSD_GObj*)mnCreateGObj((*data->resultct.board4.scene_models)->joint, 1, 0x1E);
    jobj = g->hsd_obj;
    HSD_GObj_SetupProc((HSD_GObj*)g, mnResultBoard4CtThink, 1);
    mnAddAnim(jobj, *data->resultct.board4.scene_models, 0.0f,
                0.0f);
    o = mnAddElementData((HSD_GObj*)g, 0x96);
    o->e[0].timer = 0;
    o->e[0].status = 0;
    o->e[1].timer = 0;
    o->e[1].status = 0;
    o->e[2].timer = 0;
    o->e[2].status = 0;
    o->e[3].timer = 0;
    o->e[3].status = 0;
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
    o->e[2].jobj[0] = GObj_GetJObjAtIndex(g, 0x1B);
    o->e[2].jobj[1] = GObj_GetJObjAtIndex(g, 0x1C);
    o->e[2].jobj[2] = GObj_GetJObjAtIndex(g, 0x1D);
    o->e[2].jobj[3] = GObj_GetJObjAtIndex(g, 0x1A);
    o->e[2].jobj[8] = GObj_GetJObjAtIndex(g, 0x1E);
    o->e[2].jobj[4] = GObj_GetJObjAtIndex(g, 0x16);
    o->e[2].jobj[7] = GObj_GetJObjAtIndex(g, 0x19);
    o->e[2].jobj[5] = GObj_GetJObjAtIndex(g, 0x17);
    o->e[2].jobj[6] = GObj_GetJObjAtIndex(g, 0x18);
    o->e[3].jobj[0] = GObj_GetJObjAtIndex(g, 0x25);
    o->e[3].jobj[1] = GObj_GetJObjAtIndex(g, 0x26);
    o->e[3].jobj[2] = GObj_GetJObjAtIndex(g, 0x27);
    o->e[3].jobj[3] = GObj_GetJObjAtIndex(g, 0x24);
    o->e[3].jobj[8] = GObj_GetJObjAtIndex(g, 0x28);
    o->e[3].jobj[4] = GObj_GetJObjAtIndex(g, 0x20);
    o->e[3].jobj[7] = GObj_GetJObjAtIndex(g, 0x23);
    o->e[3].jobj[5] = GObj_GetJObjAtIndex(g, 0x21);
    o->e[3].jobj[6] = GObj_GetJObjAtIndex(g, 0x22);

    data->resultct.board4.gobj[0] = g;
    updatePos(g);
}

void mnDestroyResultBoard4Ct(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->resultct.board4.gobj[0] != NULL) {
        HSD_GObjFree(d->resultct.board4.gobj[0]);
        d->resultct.board4.gobj[0] = NULL;
    }
}
