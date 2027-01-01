#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnpanel.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/mnglobal.h"
#include "game/mnmenu.h"
#include "game/lbarchive.h"

void mnSetResultBoardm2dKind(s8 i, s8 kind, s8 n) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->resultm2d.board.gobj[0];
    s8 frame;
    if (g != NULL) {
        MnResultM2dBoardPanel* w = g->user_data;
        w->e[i].pkind = kind;
        w->e[i].color = n;
        if (kind == 2) {
            w->e[i].empty = 1;
        } else {
            w->e[i].empty = 0;
        }
        switch (kind) {
        case 0:
            frame = (s8)(s32)n;
            break;
        case 1:
            frame = n + 10;
            break;
        case 2:
            frame = 0x14;
            break;
        }
        JObj_SetFrameAndRate(w->e[i].jobj[1], frame, 0.0f);
    }
}

void mnSetResultBoardm2dTime(s8 i, s8 time_min, s8 time_sec, s8 time_csec) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->resultm2d.board.gobj[0];
    if (g != NULL) {
        MnResultM2dBoardPanel* w = g->user_data;
        w->e[i].time_min = time_min;
        w->e[i].time_sec = time_sec;
        w->e[i].time_csec = time_csec;
    }
}

void mnSetResultBoardm2dWinCount(s8 i, s8 win_count) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->resultm2d.board.gobj[0];
    if (g != NULL) {
        MnResultM2dBoardPanel* w = g->user_data;
        w->e[i].win_count = win_count;
    }
}

void fn_mnStartResultBoardm2dIntro(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->resultm2d.board.gobj[0];
    if (g != NULL) {
        MnResultM2dBoardPanel* w = g->user_data;
        w->countdown = 0x27;
    }
}

void mnSkipAllResultBoardm2dIntro(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->resultm2d.board.gobj[0];
    if (g != NULL) {
        MnResultM2dBoardPanel* w = g->user_data;
        s32 i;
        w->countdown = 0;
        for (i = 0; i < 4; i++) {
            mnSkipResultBoardm2dIntro(i);
        }
    }
}

void fn_mnReopenResultBoardm2d(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->resultm2d.board.gobj[0];
    if (g != NULL) {
        MnResultM2dBoardPanel* w = g->user_data;
        w->e[i].state = 2;
        w->e[i].timer = 0xF;
        HSD_JObjReqAnim(w->e[i].jobj[0], 0.0f);
        HSD_AObjSetRate(w->e[i].jobj[0]->aobj, 1.0f);
        HSD_JObjAnim(w->e[i].jobj[0]);
        if (w->e[i].empty == 0) {
            mnShowResultRankbasem2d(i);
            mnShowResultRankm2d(i);
            mnHideResultStarm2d(i);
            mnDestroySisSlotText(i);
            mnDestroySisResultText(i);
        }
    }
}

static inline void upd(HSD_GObj* g) {
    MnResultM2dBoardPanel* w = g->user_data;
    s32 j;
    for (j = 0; j < 4; j++) {
        JObj_GetWorldPosition(w->e[j].jobj[0], NULL, &w->e[j].pos);
    }
}
void mnSkipResultBoardm2dIntro(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->resultm2d.board.gobj[0];
    if (g != NULL) {
        MnResultM2dBoardPanel* w = g->user_data;
        w->e[i].state = 0;
        w->e[i].timer = 0;
        HSD_JObjReqAnim(w->e[i].jobj[0], 15.0f);
        HSD_AObjSetRate(w->e[i].jobj[0]->aobj, 0.0f);
        HSD_JObjAnim(w->e[i].jobj[0]);
        upd(g);
        if (w->e[i].empty == 0) {
            mnSkipResultRankm2dIntro(i);
            mnSkipResultRankbasem2dIntro(i);
            mnCreateResultBoardm2dTimeText(i, &w->e[i].pos, w->e[i].time_min, w->e[i].time_sec, w->e[i].time_csec);
            if (w->e[i].win_count > 0) {
                mnShowResultStarm2d(i);
                mnCreateResultBoardm2dWinCountText(i, &w->e[i].pos, w->e[i].win_count);
            }
        }
    }
}

void fn_mnCloseResultBoardm2d(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->resultm2d.board.gobj[0];
    if (g != NULL) {
        MnResultM2dBoardPanel* w = g->user_data;
        w->e[i].state = 3;
        w->e[i].timer = 5;
        HSD_JObjReqAnim(w->e[i].jobj[0], 30.0f);
        HSD_AObjSetRate(w->e[i].jobj[0]->aobj, 1.0f);
        HSD_JObjAnim(w->e[i].jobj[0]);
        if (w->e[i].empty == 0) {
            mnHideResultRankbasem2d(i);
            mnHideResultRankm2d(i);
            mnHideResultStarm2d(i);
            mnDestroySisSlotText(i);
            mnDestroySisResultText(i);
        }
    }
}

s8 var_mnResultBoardStartTimes[8] = { 9, 6, 3, 0, 0, 0, 0, 0 };

static inline void start(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->resultm2d.board.gobj[0];
    if (g != NULL) {
        MnResultM2dBoardPanel* w = g->user_data;
        w->e[i].state = 1;
        w->e[i].timer = 0xF;
        HSD_JObjReqAnim(w->e[i].jobj[0], 0.0f);
        HSD_AObjSetRate(w->e[i].jobj[0]->aobj, 1.0f);
        HSD_JObjAnim(w->e[i].jobj[0]);
        if (w->e[i].empty == 0) {
            mnShowResultRankbasem2d(i);
            mnShowResultRankm2d(i);
            mnHideResultStarm2d(i);
            mnDestroySisSlotText(i);
            mnDestroySisResultText(i);
        }
    }
}

void mnResultBoardm2dThink(HSD_GObj* g) {
    MnResultM2dBoardPanel* w = g->user_data;
    HSD_JObj* jobj = g->hsd_obj;
    s32 i;

    if (w->countdown > 0) {
        w->countdown--;
        for (i = 0; i < 4; i++) {
            if (w->countdown == var_mnResultBoardStartTimes[i]) {
                start(i);
            }
        }
    }
    HSD_JObjAnimAll(jobj);
    upd(g);
    for (i = 0; i < 4; i++) {
        switch (w->e[i].state) {
        case 0:
            break;
        case 1:
            w->e[i].timer--;
            if (w->e[i].timer <= 0) {
                w->e[i].state = 0;
                HSD_AObjSetRate(w->e[i].jobj[0]->aobj, 0.0f);
                if (w->e[i].empty == 0) {
                    mnCreateResultBoardm2dTimeText(i, &w->e[i].pos, w->e[i].time_min, w->e[i].time_sec, w->e[i].time_csec);
                    if (w->e[i].win_count > 0) {
                        mnShowResultStarm2d(i);
                        mnCreateResultBoardm2dWinCountText(i, &w->e[i].pos, w->e[i].win_count);
                    }
                }
            }
            break;
        case 2:
            w->e[i].timer--;
            if (w->e[i].timer <= 0) {
                w->e[i].state = 0;
                HSD_AObjSetRate(w->e[i].jobj[0]->aobj, 0.0f);
                if (w->e[i].empty == 0) {
                    mnCreateResultBoardm2dTimeText(i, &w->e[i].pos, w->e[i].time_min, w->e[i].time_sec, w->e[i].time_csec);
                    if (w->e[i].win_count > 0) {
                        mnShowResultStarm2d(i);
                        mnCreateResultBoardm2dWinCountText(i, &w->e[i].pos, w->e[i].win_count);
                    }
                }
            }
            break;
        case 3:
            w->e[i].timer--;
            if (w->e[i].timer <= 0) {
                w->e[i].state = 0;
                HSD_AObjSetRate(w->e[i].jobj[0]->aobj, 0.0f);
            }
            break;
        }
    }
}

void mnLoadResultBoardm2dSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResultm2dArchive(), &d->resultm2d.board, "ScMenResultBoardm2d_scene_models", 0);
}

void mnCreateResultBoardm2d(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = mnCreateGObj((*d->resultm2d.board.scene_models)->joint, 2, 0);
    HSD_JObj* jobj = g->hsd_obj;
    MnResultM2dBoardPanel* w;
    HSD_GObj_SetupProc(g, mnResultBoardm2dThink, 1);
    mnAddAnim(jobj, *d->resultm2d.board.scene_models, 0.0f, 0.0f);
    w = mnAddElementData(g, 0x9D);
    w->e[0].timer = 0;
    w->e[0].empty = 0;
    w->e[1].timer = 0;
    w->e[1].empty = 0;
    w->e[2].timer = 0;
    w->e[2].empty = 0;
    w->e[3].timer = 0;
    w->e[3].empty = 0;
    w->countdown = 0;
    w->e[0].jobj[0] = GObj_GetJObjAtIndex(g, 1);
    w->e[0].jobj[1] = GObj_GetJObjAtIndex(g, 2);
    w->e[1].jobj[0] = GObj_GetJObjAtIndex(g, 8);
    w->e[1].jobj[1] = GObj_GetJObjAtIndex(g, 9);
    w->e[2].jobj[0] = GObj_GetJObjAtIndex(g, 0xF);
    w->e[2].jobj[1] = GObj_GetJObjAtIndex(g, 0x10);
    w->e[3].jobj[0] = GObj_GetJObjAtIndex(g, 0x16);
    w->e[3].jobj[1] = GObj_GetJObjAtIndex(g, 0x17);
    d->resultm2d.board.gobj[0] = g;
    upd(g);
}

void mnDestroyResultBoardm2d(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->resultm2d.board.gobj[0] != NULL) {
        HSD_GObjFree(d->resultm2d.board.gobj[0]);
        d->resultm2d.board.gobj[0] = NULL;
    }
}
