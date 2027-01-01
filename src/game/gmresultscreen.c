#include "types.h"
#include "sysdolphin/baselib/controller.h"
#include "game/gmglobal.h"
#include "game/lbaudio.h"
#include "game/mnlib.h"
#include "game/gmlib.h"
#include "game/machine.h"
#include "game/lbnet.h"
#include "game/lbmemcard.h"
#include "game/lbfade.h"
#include "game/lbrumble.h"
#include "game/gmscene.h"
#include "game/lbkdcoll.h"

static inline void resetAll(void) {
    GmGlobalBlock2D8* s = gmGetResultScreen();
    s32 j;

    if (s->board <= 1) {
        ResultScreen_SkipResultBoardCtIntro();
    } else if (s->board == 2) {
        ResultScreen_SkipResultBoard2CtIntro();
    } else {
        ResultScreen_SkipResultBoard4CtIntro();
    }
    for (j = 0; j < 4; j++) {
        if (s->placement[j] == 0 && s->finished[j] == 0) {
            ResultScreen_SkipResultWinnerCtIntro(s->row[j]);
        }
    }
    s->timer[0] = 0;
    s->timer[1] = 0;
    s->timer[2] = 0;
    s->timer[3] = 0;
}

static inline void cancelSlot(s8 i) {
    GmGlobalBlock2D8* s = gmGetResultScreen();
    s8 row = s->row[i];

    if (s->board <= 1) {
        fn_ResultScreen_SkipOneResultBoardCtIntro();
    } else if (s->board == 2) {
        fn_ResultScreen_SkipOneResultBoard2CtIntro(row);
    } else {
        fn_ResultScreen_SkipOneResultBoard4CtIntro(row);
    }
    if (s->placement[i] == 0 && s->finished[i] == 0) {
        ResultScreen_SkipResultWinnerCtIntro(row);
    }
    s->timer[i] = 0;
}

static inline void quitSlot(s8 i) {
    GmGlobalBlock2D8* s;
    s8 row;

    lbaudio_PlayCancelSFX();
    s = gmGetResultScreen();
    row = s->row[i];
    ResultScreen_DestroyResultReadyCt(row);
    if (s->placement[i] == 0 && s->finished[i] == 0) {
        ResultScreen_CreateResultWinnerCt(row, s->board);
    }
    if (s->board <= 1) {
        fn_ResultScreen_ReopenResultBoardCt();
    } else if (s->board == 2) {
        fn_ResultScreen_ReopenResultBoard2Ct(row);
    } else {
        fn_ResultScreen_ReopenResultBoard4Ct(row);
    }
    s->timer[i] = 0x82;
    s->ready_mask &= ~(1 << i);
    s->state[i] = 1;
}

static inline void joinSlot(s8 i) {
    GmGlobalBlock2D8* s;
    s8 row;

    s = gmGetResultScreen();
    row = s->row[i];
    ResultScreen_CreateResultReadyCt(row, s->board);
    if (s->placement[i] == 0 && s->finished[i] == 0) {
        ResultScreen_DestroyResultWinnerCt(row);
    }
    if (s->board <= 1) {
        fn_ResultScreen_CloseResultBoardCt();
    } else if (s->board == 2) {
        fn_ResultScreen_CloseResultBoard2Ct(row);
    } else {
        fn_ResultScreen_CloseResultBoard4Ct(row);
    }
    s->timer[i] = 10;
    s->ready_mask |= 1 << i;
    s->state[i] = 2;
}

void ResultScreen_Think(void) {
    GmGlobalBlock2D8* s;
    s32 i;
    u32 btn;

    s = gmGetResultScreen();
    gmGetCityData();
    if ((s32)s->fade_from_white == 1) {
        if (gmIsBeforeMinorFrame(0x19) == 1) {
            return;
        }
    } else if (gmIsBeforeMinorFrame(5) == 1) {
        return;
    }
    if (gmGetMinorExitTimer() != 0xFFFFFFFF) {
        if (gmTickMinorExitTimer() == 1) {
            gmStoreDirection(0x1000);
            gmExitMinor();
        }
        return;
    }
    if (s->exit_timer > 0) {
        if (--s->exit_timer <= 0) {
            gmStoreDirection(0x1000);
            gmExitMinor();
        }
        return;
    }
    for (i = 0; i < 4; i++) {
        btn = HSD_PadCopyStatus[(u8)i].trigger;
        if (s->human_mask & (1 << i)) {
            if (s->timer[i] > 0) {
                s->timer[i]--;
                if (btn & 0x1160) {
                    if (s->state[i] == 0) {
                        resetAll();
                        return;
                    } else if (s->state[i] == 1) {
                        cancelSlot(i);
                    }
                }
            } else if (s->ready_mask & (1 << i)) {
                if (btn & 0x200) {
                    quitSlot(i);
                }
            } else if (btn & 0x1000) {
                lbaudio_PlayKetteiSFX();
                joinSlot(i);
            }
        }
    }
    if (s->human_mask == s->ready_mask) {
        if (s->board >= 3) {
            for (i = 0; i < 4; i++) {
                if (s->p_kind[i] == 1) {
                    joinSlot(i);
                }
            }
        }
        s->exit_timer = 20;
    }
}

void ResultScreen_SetFadeFromWhite(void) {
    GmGlobal* g = gmGetGlobalP();
    g->result_screen.fade_from_white = 1;
}

static inline GmGlobalBlock2D8* resultOf(GmGlobalBlock2D8* r) { return r; }

/* Sort the stadium result ports by placement (ties: p_kind 0 (human) before 1, then port order); -1 = no entry. */
void ResultScreen_SortPorts(void)
{
    GmGlobalBlock2D8* r;
    s32 order[4];
    s32 i;
    s32 a;
    s32 b;
    s32 k;
    s32 j;

    r = resultOf(&gmGetGlobalP()->result_screen);
    for (i = 0; i < 4; i++) {
        if (r->p_kind[i] != 4) {
            order[i] = i;
        } else {
            order[i] = -1;
        }
    }
    for (k = 0; k < 3; k++) {
        for (j = k + 1; j < 4; j++) {
            a = order[k];
            if (a == -1 && order[j] != -1) {
                order[k] = order[j];
                order[j] = -1;
            } else if (a != -1 && (b = order[j]) != -1) {
                if (r->placement[order[j]] == r->placement[order[k]]) {
                    if (r->p_kind[order[j]] == r->p_kind[order[k]]) {
                        if (a > b) {
                            order[k] = b;
                            order[j] = a;
                        }
                    } else if (r->p_kind[order[j]] == 0 && r->p_kind[order[k]] == 1) {
                        order[k] = b;
                        order[j] = a;
                    }
                } else if (r->placement[order[j]] < r->placement[order[k]]) {
                    order[k] = b;
                    order[j] = a;
                }
            }
        }
    }
    for (i = 0; i < 4; i++) {
        r->order[i] = order[i];
    }
}

static inline void setResultTime(s32 row, s32 min, s32 sec, s32 csec) {
    ResultScreen_SetResultAllrankCtTime(row, min, sec, csec);
}

void ResultScreen_SetResultAllrankCt(s8 total, s8 mode) {
    s32 idx;
    GmGlobalBlock2D8* a;
    s32 m;
    GmGlobalEntryAC8* e;
    GmGlobalEntryAC8* entries;
    GmCitySettings* city;
    s32 i;
    s32 row;
    s8 id;
    s8 kind;
    GmGlobal* gm;

    gm = gmGetGlobalP();
    a = &gmGetGlobalP()->result_screen;
    entries = gm->ply_desc;
    city = &gmGetGlobalP()->city;
    m = mode;
    for (i = 0, row = 0; i < 4; i++) {
        idx = a->order[i];
        if (idx == -1) {
            continue;
        }
        e = &entries[idx];
        if (e->p_kind == 1) {
            kind = 5;
        } else {
            kind = a->order[i];
        }
        if (e->rider_kind == 0) {
            id = Machine_GetCKind(city->is_bike[idx], city->machine_kind[idx]);
        } else {
            id = -1;
        }
        ResultScreen_CreateResultAllrankCtRow(row, kind, gmGetColorAnimFrame(e->color), id, e->rider_kind, a->placement[idx]);
        ResultScreen_SetResultAllrankCtKind(row, mode);
        if (a->finished[idx] == 0) {
            switch (m) {
            case 0: {
                s32 t = a->time[idx];
                if (t / 3600 > 99) {
                    ResultScreen_SetResultAllrankCtTime(row, 99, 59, 99);
                } else {
                    setResultTime(row, t / 3600, (t / 60) % 60, 99.0f * (f32)(t % 60) / 59.0f);
                }
                break;
            }
            case 1:
            case 2:
            case 3:
                ResultScreen_SetResultAllrankCtValue(row, 0, a->distance[idx]);
                break;
            case 4:
            case 5:
            case 6:
            case 7:
            case 8:
                ResultScreen_SetResultAllrankCtValue(row, a->points[idx], 0.0f);
                break;
            }
        } else {
            ResultScreen_SetResultAllrankCtBlank(row);
        }
        row++;
    }
}

static void ResultScreen_InitResultBoardCt(s8 total, s8 group) {
    GmGlobalBlock2D8* a;
    s8 data;
    GmGlobalEntryAC8* e;
    GmCitySettings* b;
    GmGlobal* gm;
    s8 kind;
    s8 mode;
    s32 t;
    s32 i;

    gm = gmGetGlobalP();
    a = &gmGetGlobalP()->result_screen;
    e = gm->ply_desc;
    b = &gmGetGlobalP()->city;
    mnInitResultCt();
    ResultScreen_CreateResultBoardCt();
    mnInitResultCtSis();
    ResultScreen_SetResultTitleCtStadium(group);
    a->board = 1;
    mode = Menu_StadiumGroupToResultKind(group);
    ResultScreen_SetResultBoardCtKind(mode);
    for (i = 0; i < 4; i++) {
        if (a->p_kind[i] == 0) {
            if (a->finished[i] != 0) {
                ResultScreen_SetResultBoardCtRetired();
            } else {
                switch (e[i].rider_kind) {
                case 0:
                    kind = Machine_GetCKind(b->is_bike[i], b->machine_kind[i]);
                    break;
                case 1:
                    kind = 0x12;
                    break;
                case 2:
                    kind = 0x13;
                    break;
                }
                data = gmGetColorAnimFrame(e[i].color);
                ResultScreen_SetResultBoardCtPlayerColor(i, data);
                ResultScreen_CreateResultPlayerCt(0, 1, data, a->placement[i], kind, e[i].rider_kind);
                if (a->placement[i] == 0) {
                    ResultScreen_CreateResultWinnerCt(0, 1);
                }
                switch (mode) {
                case 0:
                    t = a->time[i];
                    if (t / 3600 > 99) {
                        ResultScreen_SetResultBoardCtTime(99, 59, 99);
                    } else {
                        ResultScreen_SetResultBoardCtTime(t / 3600, t / 60 % 60, (s32)((99.0f * (t % 60)) / 59.0f));
                    }
                    break;
                case 1:
                case 2:
                case 3:
                    ResultScreen_SetResultBoardCtValue(0, a->distance[i]);
                    break;
                case 4:
                case 5:
                case 6:
                case 7:
                case 8:
                    ResultScreen_SetResultBoardCtValue(a->points[i], 0.0f);
                    break;
                }
                ResultScreen_SetResultBoardCtWinCount(a->win_count[i]);
            }
            a->row[i] = 0;
            break;
        }
    }
    fn_ResultScreen_StartResultBoardCtIntro();
    ResultScreen_SetResultAllrankCt(total, mode);
}

static void ResultScreen_InitResultBoard2Ct(s8 total, s8 group) {
    GmGlobalBlock2D8* a;
    s8 data;
    GmGlobalEntryAC8* e;
    GmCitySettings* b;
    GmGlobal* gm;
    s8 kind;
    s8 mode;
    s32 t;
    s32 i;
    s32 n;

    gm = gmGetGlobalP();
    a = resultOf(&gmGetGlobalP()->result_screen);
    b = &gmGetGlobalP()->city;
    mnInitResultCt();
    ResultScreen_Create();
    mnInitResultCtSis();
    a->board = 2;
    ResultScreen_SetResultTitleCtStadium(group);
    mode = Menu_StadiumGroupToResultKind(group);
    ResultScreen_SetResultBoard2CtKind(mode);
    e = gm->ply_desc;
    for (i = 0, n = 0; i < 4; i++) {
        if (a->p_kind[i] == 0) {
            if (a->finished[i] != 0) {
                ResultScreen_SetResultBoard2CtRetired(n);
            } else {
                switch (e[i].rider_kind) {
                case 0:
                    kind = Machine_GetCKind(b->is_bike[i], b->machine_kind[i]);
                    break;
                case 1:
                    kind = 0x12;
                    break;
                case 2:
                    kind = 0x13;
                    break;
                }
                data = gmGetColorAnimFrame(e[i].color);
                ResultScreen_SetResultBoard2CtPlayerColor(n, i, data);
                ResultScreen_CreateResultPlayerCt(n, 2, data, a->placement[i], kind, e[i].rider_kind);
                if (a->placement[i] == 0) {
                    ResultScreen_CreateResultWinnerCt(n, 2);
                }
                switch (mode) {
                case 0:
                    t = a->time[i];
                    if (t / 3600 > 99) {
                        ResultScreen_SetResultBoard2CtTime(n, 99, 59, 99);
                    } else {
                        ResultScreen_SetResultBoard2CtTime(n, t / 3600, t / 60 % 60, (s32)((99.0f * (t % 60)) / 59.0f));
                    }
                    break;
                case 1:
                case 2:
                case 3:
                    ResultScreen_SetResultBoard2CtValue(n, 0, a->distance[i]);
                    break;
                case 4:
                case 5:
                case 6:
                case 7:
                case 8:
                    ResultScreen_SetResultBoard2CtValue(n, a->points[i], 0.0f);
                    break;
                }
                ResultScreen_SetResultBoard2CtWinCount(n, a->win_count[i]);
            }
            a->row[i] = n;
            n++;
            if (n >= 2) {
                break;
            }
        }
    }
    fn_ResultScreen_StartResultBoard2CtIntro();
    ResultScreen_SetResultAllrankCt(total, mode);
}

static void ResultScreen_InitResultBoard4Ct(s8 total, s8 group) {
    GmGlobalBlock2D8* a;
    s8 data;
    GmGlobalEntryAC8* e;
    GmCitySettings* b;
    GmGlobal* gm;
    s8 kind;
    s8 mode;
    s32 t;
    s32 i;

    gm = gmGetGlobalP();
    a = resultOf(&gmGetGlobalP()->result_screen);
    e = gm->ply_desc;
    b = &gmGetGlobalP()->city;
    mnInitResultCt();
    ResultScreen_CreateResultBoard4Ct();
    mnInitResultCtSis();
    a->board = 4;
    ResultScreen_SetResultTitleCtStadium(group);
    mode = Menu_StadiumGroupToResultKind(group);
    ResultScreen_SetResultBoard4CtKind(mode);
    for (i = 0; i < 4; i++) {
        a->row[i] = (s8)i;
        if ((s32)(u8)a->p_kind[i] == 4) {
            ResultScreen_SetResultBoard4CtNa(i);
        } else if (a->finished[i] != 0) {
            ResultScreen_SetResultBoard4CtRetired(i);
        } else {
            switch (e[i].rider_kind) {
            case 0:
                kind = Machine_GetCKind(b->is_bike[i], b->machine_kind[i]);
                break;
            case 1:
                kind = 0x12;
                break;
            case 2:
                kind = 0x13;
                break;
            }
            data = gmGetColorAnimFrame(e[i].color);
            if (a->p_kind[i] == 0) {
                ResultScreen_SetResultBoard4CtPlayerColor(i, i, data);
            } else {
                ResultScreen_SetResultBoard4CtCpu(i);
            }
            ResultScreen_CreateResultPlayerCt(i, 4, data, a->placement[i], kind, e[i].rider_kind);
            if (a->placement[i] == 0) {
                ResultScreen_CreateResultWinnerCt(i, 4);
            }
            switch (mode) {
            case 0:
                t = a->time[i];
                if (t / 3600 > 99) {
                    ResultScreen_SetResultBoard4CtTime(i, 99, 59, 99);
                } else {
                    ResultScreen_SetResultBoard4CtTime(i, t / 3600, t / 60 % 60, (s32)((99.0f * (t % 60)) / 59.0f));
                }
                break;
            case 1:
            case 2:
            case 3:
                ResultScreen_SetResultBoard4CtValue(i, 0, a->distance[i]);
                break;
            case 4:
            case 5:
            case 6:
            case 7:
            case 8:
                ResultScreen_SetResultBoard4CtValue(i, a->points[i], 0.0f);
                break;
            }
            if (a->p_kind[i] == 0) {
                ResultScreen_SetResultBoard4CtWinCount(i, a->win_count[i]);
            }
        }
    }
    fn_ResultScreen_StartResultBoard4CtIntro();
}

void ResultScreen_MinorLoad(void) {
    u8 v;
    GmGlobalBlock2D8* s;
    GmGlobalEntryAC8* ents;
    s32 i;
    s32 j;
    s8 humans;
    f32 min;
    s8 total;
    GmGlobal* g;
    s8 flag;
    s8 rule;

    ents = gmGetGlobalP()->ply_desc;
    g = gmGetGlobalP();
    s = &g->result_screen;
    s->ready_mask = 0;
    s->exit_timer = 0;
    for (i = 0; i < 4; i++) {
        s->row[i] = 0;
        s->state[i] = 0;
    }
    s->human_mask = 0;
    min = 0.0f;
    total = 0;
    humans = 0;
    for (i = 0; i < 4; i++) {
        s->p_kind[i] = ents[i].p_kind;
        s->placement[i] = plGetStadiumRacePlacement(i);
        s->time[i] = plGetStadiumRaceTime(i);
        s->points[i] = plGetStadiumPoints(i);
        s->distance[i] = plGetStadiumDistance(i);
        if (s->distance[i] < min) {
            s->distance[i] = min;
        }
        s->finished[i] = gmGetRaceResultFinished(i);
        if (ents[i].p_kind == 0) {
            humans++;
            s->human_mask |= 1 << i;
        }
        if (ents[i].p_kind != 4) {
            total++;
        }
    }
    if (total <= 1) {
        s->win_count[0] = 0;
        s->win_count[1] = 0;
        s->win_count[2] = 0;
        s->win_count[3] = 0;
    } else {
        for (i = 0; i < 4; i++) {
            if (ents[i].p_kind == 0) {
                if (s->placement[i] == 0) {
                    if (gmGetCityMode() == 1) {
                        gmAddStadiumWin(i);
                    } else {
                        gmAddCityWin(i);
                    }
                }
                if (gmGetCityMode() == 1) {
                    s->win_count[i] = gmGetStadiumWinCount(i);
                } else {
                    s->win_count[i] = gmGetCityWinCount(i);
                }
            } else {
                s->win_count[i] = 0;
            }
        }
    }
    if (lbNetIsLinked() != 0) {
        s->win_count[0] = 0;
        s->win_count[1] = 0;
        s->win_count[2] = 0;
        s->win_count[3] = 0;
    }
    rule = gmGetResultBoardCtKind(gmGetRule());
    ResultScreen_SortPorts();
    if (humans <= 2) {
        s->timer[0] = 0xE1;
        s->timer[1] = 0xE1;
        s->timer[2] = 0xE1;
        s->timer[3] = 0xE1;
    } else {
        s->timer[0] = 0x87;
        s->timer[1] = 0x87;
        s->timer[2] = 0x87;
        s->timer[3] = 0x87;
    }
    if (humans <= 1) {
        ResultScreen_InitResultBoardCt(total, rule);
    } else if (humans == 2) {
        ResultScreen_InitResultBoard2Ct(total, rule);
    } else {
        ResultScreen_InitResultBoard4Ct(total, rule);
    }
    flag = 0;
    for (i = 0; i < 4; i++) {
        if (s->p_kind[i] == 0 && s->placement[i] == 0 && s->finished[i] == 0) {
            flag = 1;
        }
    }
    if (flag) {
        mnCreateResultCtFog();
        mnRequestResultCtEffect();
        for (j = 0; j < 4; j++) {
            if (lbNetIsLinked() != 0) {
                v = HSD_PadState.port[(s8)j].a;
                if ((s8)v == lbNetGetGcIndex() && s->p_kind[j] == 0 && gmGetRumble(HSD_PadState.port[(s8)j].b) != 0) {
                    lbRumbleAdd(j, j, 0x1E, -2);
                }
            } else if (s->p_kind[j] == 0 && gmGetRumble(j) != 0) {
                lbRumbleAdd(j, j, 0x1E, -2);
            }
        }
    }
    if (s->fade_from_white == 1) {
        lbfade_FadeInFromWhite(1, 0x14);
    }
    lbaudio_PlayPrimaryBGM(0x1A);
    lbMemCardReqSave();
}

void ResultScreen_MinorExit(void) {
    mnExitResultCt();
    lbStopRumbleAll();
    lbaudio_StopBGM();
}

void ResultScreen_MinorThink(void) {
    ResultScreen_Think();
}
