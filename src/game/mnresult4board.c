#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnglobal.h"
#include "game/lbairride.h"
#include "game/mnmenu.h"
#include "game/mnpanel.h"
#include "game/mnlib.h"
#include "game/lbarchive.h"

/* The 4-player result boards (ResultBoardA4 / ResultBoardB4). mnSkipResult4BoardIntro calls mnSkipResultBoardA4Intro /
 * mnSkipResultBoardB4Intro out of line: their definitions are kept out of auto-inlining. */

static inline void updatePos(HSD_GObj* g) {
    MnResultBoard4Panel* p;
    s32 j;
    p = g->user_data;
    for (j = 0; j < 2; j++) {
        JObj_GetWorldPosition(p->e[j].jobj[2], NULL, &p->e[j].pos[1]);
        JObj_GetWorldPosition(p->e[j].jobj[3], NULL, &p->e[j].pos[2]);
        JObj_GetWorldPosition(p->e[j].jobj[0], NULL, &p->e[j].pos[0]);
    }
}

/* start board A's entry i (mnResultBoardA4Think). A plain static compiled here: its 0.0f / 1.0f open the file's .sdata2
 * pool ahead of mnSkipResultBoardA4Intro's 60.0f. */
static void startEnt(s32 i) {
    HSD_GObj* g;
    MnResultBoard4Panel* o;
    g = mnGetGlobal()->result.boardA4.gobj[0];
    if (g == NULL) {
        return;
    }
    o = g->user_data;
    switch (o->e[i].status) {
    case 0:
        o->e[i].state = 1;
        o->e[i].timer = 0x46;
        HSD_JObjReqAnim(o->e[i].jobj[0], 0.0f);
        HSD_AObjSetRate(o->e[i].jobj[0]->aobj, 1.0f);
        HSD_JObjAnim(o->e[i].jobj[0]);
        mnOpenResultRank4(i);
        mnHideResultSiconbig4(i);
        mnHideResultKicon4(i);
        mnDestroyResult4BoardTexts(i);
        HSD_JObjSetFlagsAll(o->e[i].jobj[4], 0x10);
        break;
    case 1:
        o->e[i].state = 1;
        o->e[i].timer = 0x16;
        break;
    case 2:
        mnCreateResultNa4(i);
        break;
    }
}

void mnSkipResultBoardA4Intro(s8 i) {
    HSD_GObj* g;
    MnResultBoard4Panel* o;

    g = mnGetGlobal()->result.boardA4.gobj[0];
    if (g == NULL) {
        return;
    }
    o = g->user_data;
    switch (o->e[i].status) {
    case 1:
        if (o->e[i].state == 1) {
            o->e[i].timer = 0;
        o->e[i].state = 0;
            mnCreateResultRetire4(i);
        }
        mnSkipResultRetire4Intro(i);
        break;
    case 0:
        o->e[i].timer = 0;
        o->e[i].state = 0;
        HSD_JObjReqAnim(o->e[i].jobj[0], 60.0f);
        HSD_AObjSetRate(o->e[i].jobj[0]->aobj, 0.0f);
        HSD_JObjAnim(o->e[i].jobj[0]);
        mnSkipResultRank4Intro(i);
        updatePos(g);
        mnShowResultSiconbig4(i);
        mnShowResultKicon4(i);
        if (o->kind == 0) {
            mnCreateResult4BoardTimeText(i, &o->e[i].pos[0], o->e[i].min, o->e[i].sec, o->e[i].csec, o->e[i].show);
        } else {
            mnCreateResult4BoardDistText(i, &o->e[i].pos[0], o->e[i].dist, o->e[i].show);
        }
        if (o->e[i].count > 0) {
            mnCreateResult4BoardCountText(i, &o->e[i].pos[0], o->e[i].count);
            HSD_JObjClearFlagsAll(o->e[i].jobj[4], 0x10);
        }
        break;
    case 2:
        mnSkipResultNa4Intro(i);
        break;
    }
}

static inline void finishEnt(MnResultBoard4Panel* o, MnResultBoard4Entry* p, s8 i) {
    if (o->kind == 0) {
        mnCreateResult4BoardTimeText(i, &p->pos[0], p->min, p->sec, p->csec, p->show);
    } else {
        mnCreateResult4BoardDistText(i, &p->pos[0], p->dist, p->show);
    }
}

void mnResultBoardA4Think(HSD_GObj* gobj) {
    HSD_JObj* jobj;
    MnResultBoard4Panel* o;
    MnResultBoard4Entry* p;
    s32 i;

    o = gobj->user_data;
    jobj = gobj->hsd_obj;
    if (o->timer > 0) {
        o->timer--;
        if (o->timer == 5) {
            startEnt(0);
        } else if (o->timer <= 0) {
            startEnt(1);
        }
    }
    HSD_JObjAnimAll(jobj);
    updatePos(gobj);
    for (i = 0; i < 2; i++) {
        p = &o->e[i];
        switch (p->status) {
        case 0:
            switch (p->state) {
            case 0:
                break;
            case 1:
                p->timer--;
                if (p->timer <= 0) {
                    p->state = 0;
                } else if (p->timer == 30) {
                    mnShowResultSiconbig4(i);
                } else if (p->timer == 20) {
                    HSD_AObjSetRate(p->jobj[0]->aobj, 0.0f);
                    mnShowResultKicon4(i);
                } else if (p->timer == 40) {
                    finishEnt(o, p, i);
                } else if (p->timer == 10) {
                    if (p->count > 0) {
                        mnCreateResult4BoardCountText(i, &p->pos[0], p->count);
                        HSD_JObjClearFlagsAll(p->jobj[4], 0x10);
                    }
                }
                break;
            case 2:
                p->timer--;
                if (p->timer <= 0) {
                    p->state = 0;
                    finishEnt(o, p, i);
                    mnShowResultSiconbig4(i);
                    HSD_AObjSetRate(p->jobj[0]->aobj, 0.0f);
                    mnShowResultKicon4(i);
                    if (p->count > 0) {
                        mnCreateResult4BoardCountText(i, &p->pos[0], p->count);
                        HSD_JObjClearFlagsAll(p->jobj[4], 0x10);
                    }
                }
                break;
            case 3:
                p->timer--;
                if (p->timer <= 0) {
                    p->state = 0;
                    HSD_AObjSetRate(p->jobj[0]->aobj, 0.0f);
                    mnHideResultSiconbig4(i);
                    mnHideResultKicon4(i);
                }
                break;
            }
            break;
        case 1:
            switch (p->state) {
            case 0:
                break;
            case 1:
                p->timer--;
                if (p->timer <= 0) {
                    p->state = 0;
                    mnCreateResultRetire4(i);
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

void mnSkipResultBoardB4Intro(s8 i) {
    HSD_GObj* g;
    MnResultBoard4Panel* o;

    g = mnGetGlobal()->result.boardB4.gobj[0];
    if (g == NULL) {
        return;
    }
    o = g->user_data;
    switch (o->e[i].status) {
    case 1:
        if (o->e[i].state == 1) {
            o->e[i].timer = 0;
        o->e[i].state = 0;
            mnCreateResultRetire4(i + 2);
        }
        mnSkipResultRetire4Intro(i + 2);
        break;
    case 0:
        o->e[i].timer = 0;
        o->e[i].state = 0;
        HSD_JObjReqAnim(o->e[i].jobj[0], 60.0f);
        HSD_AObjSetRate(o->e[i].jobj[0]->aobj, 0.0f);
        HSD_JObjAnim(o->e[i].jobj[0]);
        mnSkipResultRank4Intro(i + 2);
        updatePos(g);
        mnShowResultSiconbig4(i + 2);
        mnShowResultKicon4(i + 2);
        if (o->kind == 0) {
            mnCreateResult4BoardTimeText(i + 2, &o->e[i].pos[0], o->e[i].min, o->e[i].sec, o->e[i].csec, o->e[i].show);
        } else {
            mnCreateResult4BoardDistText(i + 2, &o->e[i].pos[0], o->e[i].dist, o->e[i].show);
        }
        if (o->e[i].count > 0) {
            mnCreateResult4BoardCountText(i + 2, &o->e[i].pos[0], o->e[i].count);
            HSD_JObjClearFlagsAll(o->e[i].jobj[4], 0x10);
        }
        break;
    case 2:
        mnSkipResultNa4Intro(i + 2);
        break;
    }
}

static inline void startB4Entry(s32 i) {
    HSD_GObj* g;
    MnResultBoard4Panel* o;
    g = mnGetGlobal()->result.boardB4.gobj[0];
    if (g == NULL) {
        return;
    }
    o = g->user_data;
    switch (o->e[i].status) {
    case 0:
        o->e[i].state = 1;
        o->e[i].timer = 0x46;
        HSD_JObjReqAnim(o->e[i].jobj[0], 0.0f);
        HSD_AObjSetRate(o->e[i].jobj[0]->aobj, 1.0f);
        HSD_JObjAnim(o->e[i].jobj[0]);
        mnOpenResultRank4(i + 2);
        mnHideResultSiconbig4(i + 2);
        mnHideResultKicon4(i + 2);
        mnDestroyResult4BoardTexts(i + 2);
        HSD_JObjSetFlagsAll(o->e[i].jobj[4], 0x10);
        break;
    case 1:
        o->e[i].state = 1;
        o->e[i].timer = 0x16;
        break;
    case 2:
        mnCreateResultNa4(i + 2);
        break;
    }
}

void mnResultBoardB4Think(HSD_GObj* gobj) {
    HSD_JObj* jobj;
    MnResultBoard4Panel* o;
    MnResultBoard4Entry* p;
    s32 i;

    o = gobj->user_data;
    jobj = gobj->hsd_obj;
    if (o->timer > 0) {
        o->timer--;
        if (o->timer == 5) {
            startB4Entry(0);
        } else if (o->timer <= 0) {
            startB4Entry(1);
        }
    }
    HSD_JObjAnimAll(jobj);
    updatePos(gobj);
    for (i = 0; i < 2; i++) {
        p = &o->e[i];
        switch (p->status) {
        case 0:
            switch (p->state) {
            case 0:
                break;
            case 1:
                p->timer--;
                if (p->timer <= 0) {
                    p->state = 0;
                } else if (p->timer == 30) {
                    mnShowResultSiconbig4(i + 2);
                } else if (p->timer == 20) {
                    HSD_AObjSetRate(p->jobj[0]->aobj, 0.0f);
                    mnShowResultKicon4(i + 2);
                } else if (p->timer == 40) {
                    finishEnt(o, p, i + 2);
                } else if (p->timer == 10) {
                    if (p->count > 0) {
                        mnCreateResult4BoardCountText(i + 2, &p->pos[0], p->count);
                        HSD_JObjClearFlagsAll(p->jobj[4], 0x10);
                    }
                }
                break;
            case 2:
                p->timer--;
                if (p->timer <= 0) {
                    p->state = 0;
                    finishEnt(o, p, i + 2);
                    mnShowResultSiconbig4(i + 2);
                    HSD_AObjSetRate(p->jobj[0]->aobj, 0.0f);
                    mnShowResultKicon4(i + 2);
                    if (p->count > 0) {
                        mnCreateResult4BoardCountText(i + 2, &p->pos[0], p->count);
                        HSD_JObjClearFlagsAll(p->jobj[4], 0x10);
                    }
                }
                break;
            case 3:
                p->timer--;
                if (p->timer <= 0) {
                    p->state = 0;
                    HSD_AObjSetRate(p->jobj[0]->aobj, 0.0f);
                    mnHideResultSiconbig4(i + 2);
                    mnHideResultKicon4(i + 2);
                }
                break;
            }
            break;
        case 1:
            switch (p->state) {
            case 0:
                break;
            case 1:
                p->timer--;
                if (p->timer <= 0) {
                    p->state = 0;
                    mnCreateResultRetire4(i + 2);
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

void fn_mnStartResult4BoardIntro(void) {
    HSD_GObj* p;
    p = mnGetGlobal()->result.boardA4.gobj[0];
    if (p != NULL) {
        ((MnResultBoard4Panel*)p->user_data)->timer = 6;
    }
    p = mnGetGlobal()->result.boardB4.gobj[0];
    if (p != NULL) {
        ((MnResultBoard4Panel*)p->user_data)->timer = 0x10;
    }
}

static inline void setA(s8 i, s8 min, s8 sec, s8 csec, s8 count, s8 show) {
    HSD_GObj* g;
    MnResultBoard4Panel* o;
    g = mnGetGlobal()->result.boardA4.gobj[0];
    if (g == NULL) {
        return;
    }
    o = g->user_data;
    o->kind = 0;
    o->e[i].min = min;
    o->e[i].sec = sec;
    o->e[i].csec = csec;
    o->e[i].count = count;
    o->e[i].show = show;
}

static inline void setB(s8 i, s8 min, s8 sec, s8 csec, s8 count, s8 show) {
    HSD_GObj* g;
    MnResultBoard4Panel* o;
    g = mnGetGlobal()->result.boardB4.gobj[0];
    if (g == NULL) {
        return;
    }
    o = g->user_data;
    o->kind = 0;
    o->e[i].min = min;
    o->e[i].sec = sec;
    o->e[i].csec = csec;
    o->e[i].count = count;
    o->e[i].show = show;
}

void mnSetResult4BoardTime(s8 i, s8 min, s8 sec, s8 csec, s8 count, s8 show) {
    if (i < 2) {
        setA(i, min, sec, csec, count, show);
    } else {
        setB(i - 2, min, sec, csec, count, show);
    }
}

static inline void setDistA(s8 i, s8 count, s8 show, f32 dist) {
    HSD_GObj* g;
    MnResultBoard4Panel* o;
    g = mnGetGlobal()->result.boardA4.gobj[0];
    if (g == NULL) {
        return;
    }
    o = g->user_data;
    o->kind = 1;
    o->e[i].dist = dist;
    o->e[i].count = count;
    o->e[i].show = show;
}

static inline void setDistB(s8 i, s8 count, s8 show, f32 dist) {
    HSD_GObj* g;
    MnResultBoard4Panel* o;
    g = mnGetGlobal()->result.boardB4.gobj[0];
    if (g == NULL) {
        return;
    }
    o = g->user_data;
    o->kind = 1;
    o->e[i].dist = dist;
    o->e[i].count = count;
    o->e[i].show = show;
}

void mnSetResult4BoardDist(s8 i, s8 count, s8 show, f32 dist) {
    if (i < 2) {
        setDistA(i, count, show, dist);
    } else {
        setDistB(i - 2, count, show, dist);
    }
}

void mnSetResult4BoardRetired(s8 i) {
    HSD_GObj* g;
    MnResultBoard4Panel* o;
    if (i < 2) {
        g = mnGetGlobal()->result.boardA4.gobj[0];
        if (g != NULL) {
            o = g->user_data;
            o->e[i].status = 1;
        }
    } else {
        g = mnGetGlobal()->result.boardB4.gobj[0];
        if (g != NULL) {
            o = g->user_data;
            o->e[(s8)(i - 2)].status = 1;
        }
    }
}

void mnSetResult4BoardNa(s8 i) {
    HSD_GObj* g;
    MnResultBoard4Panel* o;
    if (i < 2) {
        g = mnGetGlobal()->result.boardA4.gobj[0];
        if (g != NULL) {
            o = g->user_data;
            o->e[i].status = 2;
        }
    } else {
        g = mnGetGlobal()->result.boardB4.gobj[0];
        if (g != NULL) {
            o = g->user_data;
            o->e[(s8)(i - 2)].status = 2;
        }
    }
}

void mnSetResult4BoardColor(s8 i, s8 v) {
    HSD_GObj* g;
    MnResultBoard4Panel* o;
    if (i < 2) {
        g = mnGetGlobal()->result.boardA4.gobj[0];
        if (g != NULL) {
            o = g->user_data;
            o->e[i].var_color = v;
            JObj_SetFrameAndRate(o->e[i].jobj[1], v, 0.0f);
        }
    } else {
        g = mnGetGlobal()->result.boardB4.gobj[0];
        if (g != NULL) {
            o = g->user_data;
            o->e[(s8)(i - 2)].var_color = v;
            JObj_SetFrameAndRate(o->e[(s8)(i - 2)].jobj[1], v, 0.0f);
        }
    }
}

static inline void stopA(s8 i) {
    HSD_GObj* g;
    MnResultBoard4Panel* o;
    g = mnGetGlobal()->result.boardA4.gobj[0];
    if (g == NULL) {
        return;
    }
    o = g->user_data;
    switch (o->e[i].status) {
    case 0:
        o->e[i].state = 2;
        o->e[i].timer = 0x23;
        HSD_JObjReqAnim(o->e[i].jobj[0], 0.0f);
        HSD_AObjSetRate(o->e[i].jobj[0]->aobj, 1.0f);
        HSD_JObjAnim(o->e[i].jobj[0]);
        mnOpenResultRank4(i);
        mnHideResultSiconbig4(i);
        mnHideResultKicon4(i);
        mnDestroyResult4BoardTexts(i);
        HSD_JObjSetFlagsAll(o->e[i].jobj[4], 0x10);
        break;
    case 1:
        mnCreateResultRetire4(i);
        break;
     case 2:
        break;
    }
}

static inline void stopB(s8 i) {
    HSD_GObj* g;
    MnResultBoard4Panel* o;
    g = mnGetGlobal()->result.boardB4.gobj[0];
    if (g == NULL) {
        return;
    }
    o = g->user_data;
    switch (o->e[i].status) {
    case 0:
        o->e[i].state = 2;
        o->e[i].timer = 0x23;
        HSD_JObjReqAnim(o->e[i].jobj[0], 0.0f);
        HSD_AObjSetRate(o->e[i].jobj[0]->aobj, 1.0f);
        HSD_JObjAnim(o->e[i].jobj[0]);
        mnOpenResultRank4(i + 2);
        mnHideResultSiconbig4(i + 2);
        mnHideResultKicon4(i + 2);
        mnDestroyResult4BoardTexts(i + 2);
        HSD_JObjSetFlagsAll(o->e[i].jobj[4], 0x10);
        break;
    case 1:
        mnCreateResultRetire4(i + 2);
        break;
    case 2:
        break;
    }
}

void fn_mnReopenResult4Board(s8 i) {
    if (i < 2) {
        stopA(i);
    } else {
        stopB(i - 2);
    }
}

void mnSkipResult4BoardIntro(s8 i) {
    if (i < 2) {
        mnSkipResultBoardA4Intro(i);
    } else {
        mnSkipResultBoardB4Intro(i - 2);
    }
}

static inline void closeA4Entry(s8 i) {
    HSD_GObj* g;
    MnResultBoard4Panel* o;
    g = mnGetGlobal()->result.boardA4.gobj[0];
    if (g == NULL) {
        return;
    }
    o = g->user_data;
    switch (o->e[i].status) {
    case 0:
        o->e[i].state = 3;
        o->e[i].timer = 0xA;
        HSD_JObjReqAnim(o->e[i].jobj[0], 60.0f);
        HSD_AObjSetRate(o->e[i].jobj[0]->aobj, 1.0f);
        HSD_JObjAnim(o->e[i].jobj[0]);
        mnCloseResultRank4(i);
        mnDestroyResult4BoardTexts(i);
        HSD_JObjSetFlagsAll(o->e[i].jobj[4], 0x10);
        break;
    case 1:
        mnDestroyResultRetire4(i);
        break;
     case 2:
        break;
    }
}

static inline void closeB4Entry(s8 i) {
    HSD_GObj* g;
    MnResultBoard4Panel* o;
    g = mnGetGlobal()->result.boardB4.gobj[0];
    if (g == NULL) {
        return;
    }
    o = g->user_data;
    switch (o->e[i].status) {
    case 0:
        o->e[i].state = 3;
        o->e[i].timer = 0xA;
        HSD_JObjReqAnim(o->e[i].jobj[0], 60.0f);
        HSD_AObjSetRate(o->e[i].jobj[0]->aobj, 1.0f);
        HSD_JObjAnim(o->e[i].jobj[0]);
        mnCloseResultRank4(i + 2);
        mnDestroyResult4BoardTexts(i + 2);
        HSD_JObjSetFlagsAll(o->e[i].jobj[4], 0x10);
        break;
    case 1:
        mnDestroyResultRetire4(i + 2);
        break;
    case 2:
        break;
    }
}

void mnCloseResult4Board(s8 i) {
    if (i < 2) {
        closeA4Entry(i);
    } else {
        closeB4Entry(i - 2);
    }
}

void mnGetResult4BoardSiconbigPos(s8 i, Vec3* v) {
    HSD_GObj* g;
    MnResultBoard4Panel* o;
    if (i < 2) {
        g = mnGetGlobal()->result.boardA4.gobj[0];
        if (g != NULL) {
            o = g->user_data;
            *v = o->e[i].pos[1];
        }
    } else {
        g = mnGetGlobal()->result.boardB4.gobj[0];
        if (g != NULL) {
            o = g->user_data;
            *v = o->e[(s8)(i - 2)].pos[1];
        }
    }
}

void mnGetResult4BoardKiconPos(s8 i, Vec3* v) {
    HSD_GObj* g;
    MnResultBoard4Panel* o;
    if (i < 2) {
        g = mnGetGlobal()->result.boardA4.gobj[0];
        if (g != NULL) {
            o = g->user_data;
            *v = o->e[i].pos[2];
        }
    } else {
        g = mnGetGlobal()->result.boardB4.gobj[0];
        if (g != NULL) {
            o = g->user_data;
            *v = o->e[(s8)(i - 2)].pos[2];
        }
    }
}

void mnLoadResult4BoardSceneModels(void) {
    MnGlobal* d;
    d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResult4Archive(), &d->result.boardA4, "ScMenResultBoardA4_scene_models", 0);
    d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResult4Archive(), &d->result.boardB4, "ScMenResultBoardB4_scene_models", 0);
}

static inline void initObj(MnResultBoard4Panel* o, HSD_GObj* g) {
    o->e[0].timer = 0;
    o->e[0].status = 0;
    o->e[0].show = 0;
    o->e[1].timer = 0;
    o->e[1].status = 0;
    o->e[1].show = 0;
    o->timer = 0;
    o->e[0].jobj[0] = GObj_GetJObjAtIndex(g, 1);
    o->e[0].jobj[1] = GObj_GetJObjAtIndex(g, 3);
    o->e[0].jobj[2] = GObj_GetJObjAtIndex(g, 7);
    o->e[0].jobj[3] = GObj_GetJObjAtIndex(g, 6);
    o->e[0].jobj[4] = GObj_GetJObjAtIndex(g, 8);
    o->e[1].jobj[0] = GObj_GetJObjAtIndex(g, 9);
    o->e[1].jobj[1] = GObj_GetJObjAtIndex(g, 0xB);
    o->e[1].jobj[2] = GObj_GetJObjAtIndex(g, 0xF);
    o->e[1].jobj[3] = GObj_GetJObjAtIndex(g, 0xE);
    o->e[1].jobj[4] = GObj_GetJObjAtIndex(g, 0x10);
}

void mnCreateResult4Board(void) {
    MnGlobal* m;
    HSD_GObj* g;
    HSD_JObj* jobj;
    s32 j;
    MnResultBoard4Panel* o;

    m = mnGetGlobal();
    g = mnCreateGObj((*m->result.boardA4.scene_models)->joint, 2, 0x1E);
    jobj = g->hsd_obj;
    HSD_GObj_SetupProc(g, mnResultBoardA4Think, 1);
    mnAddAnim(jobj, *m->result.boardA4.scene_models, 0.0f, 0.0f);
    initObj(mnAddElementData(g, 0x80), g);
    m->result.boardA4.gobj[0] = g;
    for (j = 0, o = g->user_data; j < 2; j++, o = (MnResultBoard4Panel*)((u8*)o + sizeof(MnResultBoard4Entry))) {
        JObj_GetWorldPosition(o->e[0].jobj[2], NULL, &o->e[0].pos[1]);
        JObj_GetWorldPosition(o->e[0].jobj[3], NULL, &o->e[0].pos[2]);
        JObj_GetWorldPosition(o->e[0].jobj[0], NULL, &o->e[0].pos[0]);
    }
    m = mnGetGlobal();
    g = mnCreateGObj((*m->result.boardB4.scene_models)->joint, 1, 0x1E);
    jobj = g->hsd_obj;
    HSD_GObj_SetupProc(g, mnResultBoardB4Think, 1);
    mnAddAnim(jobj, *m->result.boardB4.scene_models, 0.0f, 0.0f);
    initObj(mnAddElementData(g, 0x81), g);
    m->result.boardB4.gobj[0] = g;
    for (j = 0, o = g->user_data; j < 2; j++, o = (MnResultBoard4Panel*)((u8*)o + sizeof(MnResultBoard4Entry))) {
        JObj_GetWorldPosition(o->e[0].jobj[2], NULL, &o->e[0].pos[1]);
        JObj_GetWorldPosition(o->e[0].jobj[3], NULL, &o->e[0].pos[2]);
        JObj_GetWorldPosition(o->e[0].jobj[0], NULL, &o->e[0].pos[0]);
    }
}

void mnDestroyResult4Board(void) {
    MnGlobal* m;
    m = mnGetGlobal();
    if (m->result.boardA4.gobj[0] != NULL) {
        HSD_GObjFree(m->result.boardA4.gobj[0]);
        m->result.boardA4.gobj[0] = NULL;
    }
    m = mnGetGlobal();
    if (m->result.boardB4.gobj[0] != NULL) {
        HSD_GObjFree(m->result.boardB4.gobj[0]);
        m->result.boardB4.gobj[0] = NULL;
    }
}
