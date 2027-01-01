#include "types.h"
#include "sysdolphin/baselib/controller.h"
#include "game/gmglobal.h"
#include "game/lbaudio.h"
#include "game/mnlib.h"
#include "game/gmlib.h"
#include "game/lbnet.h"
#include "game/machine.h"
#include "game/lbfade.h"
#include "game/lbmemcard.h"
#include "game/lbrumble.h"
#include "game/gmscene.h"
#include "game/lbkdcoll.h"

static inline void joinPlayer(s8 i) {
    s8 a;
    GmGlobal* g = gmGetGlobalP();
    GmAirRideResult* s = (GmAirRideResult*)&g->air_ride_result;
    s8 j = i;
    a = s->row[j];
    if (s->board <= 1) {
        AirRideResult_CreateResultReady();
        fn_AirRideResult_CloseResultBoard();
    } else if (s->board == 2) {
        AirRideResult_CreateResultReady2(a);
        fn_AirRideResult_CloseResultBoard2(a);
    } else {
        AirRideResult_CreateResultReady4(a);
        fn_AirRideResult_CloseResult4Board(a);
    }
    s->timer[j] = 0xA;
    s->ready_mask |= 1 << i;
    s->state[j] = 2;
}

static inline void quitPlayer(s8 i) {
    GmGlobal* g = gmGetGlobalP();
    GmAirRideResult* s = (GmAirRideResult*)&g->air_ride_result;
    s8 j = i;
    s8 a = s->row[j];
    if (s->board <= 1) {
        AirRideResult_DestroyResultReady();
        fn_AirRideResult_ReopenResultBoard();
    } else if (s->board == 2) {
        AirRideResult_DestroyResultReady2(a);
        fn_AirRideResult_ReopenResultBoard2(a);
    } else {
        AirRideResult_DestroyResultReady4(a);
        fn_AirRideResult_ReopenResult4Board(a);
    }
    s->timer[j] = 0x32;
    s->ready_mask &= ~(1 << i);
    s->state[j] = 1;
}

static inline void resetPlayer(s8 i) {
    GmGlobal* g = gmGetGlobalP();
    GmAirRideResult* s = (GmAirRideResult*)&g->air_ride_result;
    s8 j = i;
    s8 a = s->row[j];
    if (s->board <= 1) {
        fn_AirRideResult_SkipResultBoardIntro(a);
    } else if (s->board == 2) {
        fn_AirRideResult_SkipResultBoard2Intro(a);
    } else {
        fn_AirRideResult_SkipResult4BoardIntro(a);
    }
    s->timer[j] = 0;
}

static inline void resetAll(void) {
    GmGlobal* g = gmGetGlobalP();
    GmAirRideResult* s = (GmAirRideResult*)&g->air_ride_result;
    s8 mode = s->board;
    if (mode <= 1) {
        AirRideResult_SkipResultIntro();
    } else if (mode == 2) {
        AirRideResult_SkipResult2Intro();
    } else {
        AirRideResult_SkipResult4Intro();
    }
    s->timer[0] = 0;
    s->timer[1] = 0;
    s->timer[2] = 0;
    s->timer[3] = 0;
}

void AirRideResult_Think(void) {
    GmGlobal* g;
    GmAirRideResult* s;
    GmAirRideResult* t;
    s32 k;
    u32 buttons;
    s32 i;
    s8 st;

    g = gmGetGlobalP();
    s = (GmAirRideResult*)&g->air_ride_result;
    if (s->fade_from_white == 1) {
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
    if (s->delay > 0) {
        if (--s->delay <= 0) {
            gmStoreDirection(0x1000);
            gmExitMinor();
        }
        return;
    }
    for (i = 0, t = s; i < 4; i++, t = (GmAirRideResult*)((u8*)t + 2)) {
        if (s->mask & (1 << i)) {
            buttons = HSD_PadCopyStatus[(u8)i].trigger;
            if (t->timer[0] > 0) {
                t->timer[0]--;
                if (buttons & 0x1160) {
                    st = s->state[i];
                    if (st == 0) {
                        resetAll();
                        return;
                    }
                    if (st == 1) {
                        resetPlayer(i);
                    }
                }
            } else if (s->ready_mask & (1 << i)) {
                if (buttons & 0x200) {
                    lbaudio_PlayCancelSFX();
                    quitPlayer(i);
                }
            } else if (buttons & 0x1000) {
                lbaudio_PlayKetteiSFX();
                joinPlayer(i);
            }
        }
    }
    if (s->mask == s->ready_mask) {
        if (s->board >= 3) {
            for (k = 0; k < 4; k++) {
                if (s->p_kind[k] == 1) {
                    joinPlayer(k);
                }
            }
        }
        s->delay = 0x14;
    }
}

void AirRideResult_SetFadeFromWhite(void) {
    GmGlobal* p = gmGetGlobalP();
    p->air_ride_result.fade_from_white = 1;
}

static inline GmAirRideResult* resultOf(GmAirRideResult* r) { return r; }

/* Sort the Air Ride result ports by placement (ties: p_kind 0 (human) before 1, then port order); -1 = no entry. */
void AirRideResult_SortPorts(void)
{
    GmAirRideResult* r;
    s32 order[4];
    s32 i;
    s32 a;
    s32 b;
    s32 k;
    s32 j;

    r = resultOf(&gmGetGlobalP()->air_ride_result);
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

void AirRideResult_InitResult(s8 players, s8 course)
{
    GmAirRideResult* s;
    GmGlobalEntryAC8* d;
    s32 j;
    GmGlobal* g;
    s32 c;
    s8 id;
    s32 tm;
    s8 flag;
    s8 on;
    s8 idx;
    s32 i;
    s8 col;
    s32 n;

    g = gmGetGlobalP();
    s = gmGetAirRideResult();
    d = g->ply_desc;
    mnInitResult();
    mnCreateResult();
    mnInitResultSis();
    AirRideResult_SetResultMapCourse(course);
    s->board = 1;
    for (i = 0, n = 0; i < 4; i++) {
        if (d[i].p_kind == 0) {
            if (s->finished[i] == 0) {
                if ((s32)lbNetIsLinked()) {
                    flag = 0;
                } else {
                    flag = gmGetAirRideWinCount(i);
                }
                switch (d[i].rider_kind) {
                case 0:
                    id = Machine_GetCKind(d[i].is_bike, d[i].machine_kind);
                    break;
                case 1:
                    id = 0x12;
                    break;
                case 2:
                    id = 0x13;
                    break;
                }
                AirRideResult_CreateResultPlayer(i, gmGetColorAnimFrame(d[i].color), s->placement[i], id, d[i].rider_kind);
                if (s->rule == 0) {
                    tm = s->time[i];
                    if (tm / 3600 > 99) {
                        AirRideResult_SetResultBoardTime(99, 59, 99, flag, s->show[i]);
                    } else {
                        AirRideResult_SetResultBoardTime(tm / 3600, (tm / 60) % 60,
                                    (s32)(99.0f * (f32)(tm % 60) / 59.0f),
                                    flag, s->show[i]);
                    }
                } else {
                    AirRideResult_SetResultBoardDist(s->distance[i], flag, s->show[i]);
                }
            } else {
                AirRideResult_SetResultBoardRetired();
            }
            s->row[i] = n;
            n++;
            if (n >= 1) {
                break;
            }
        }
    }
    fn_AirRideResult_StartResultBoardIntro();
    c = players <= 3;
    for (j = 0; j < 4; j++) {
        idx = s->order[j];
        if (idx != -1) {
            if (d[idx].p_kind == 1) {
                col = 5;
            } else {
                col = idx;
            }
            if (d[idx].rider_kind == 0) {
                id = Machine_GetCKind(d[idx].is_bike, d[idx].machine_kind);
            } else {
                id = -1;
            }
            AirRideResult_CreateResultAllrankRow(c, col, gmGetColorAnimFrame(d[idx].color), id, d[idx].rider_kind, s->placement[idx]);
            if (s->finished[idx] == 0 && s->show[idx] != 0) {
                on = 1;
            } else {
                on = 0;
            }
            if (s->rule == 0) {
                tm = s->time[idx];
                if (tm / 3600 > 99) {
                    AirRideResult_SetResultAllrankTime(c, 99, 59, 99, on);
                } else {
                    AirRideResult_SetResultAllrankTime(c, tm / 3600, (tm / 60) % 60,
                                (s32)(99.0f * (f32)(tm % 60) / 59.0f), on);
                }
            } else {
                AirRideResult_SetResultAllrankDist(c, on, s->distance[idx]);
            }
            c++;
        }
    }
}

void AirRideResult_InitResult2(s8 players, s8 course)
{
    s8 idx;
    s32 flag;
    GmGlobalEntryAC8* d;
    GmGlobal* g;
    s8 on;
    s32 j;
    GmAirRideResult* s;
    s32 tm;
    s32 c;
    s8 col;
    s8 id;
    s32 i;
    s32 n;

    g = gmGetGlobalP();
    s = gmGetAirRideResult();
    d = g->ply_desc;
    mnInitResult2();
    mnCreateResult2();
    mnInitResult2Sis();
    AirRideResult_SetResultMap2Course(course);
    s->board = 2;
    for (i = 0, n = 0; i < 4; i++) {
        if (d[i].p_kind == 0) {
            if (s->finished[i] == 0) {
                if ((s32)lbNetIsLinked()) {
                    flag = 0;
                } else {
                    flag = gmGetAirRideWinCount(i);
                }
                switch (d[i].rider_kind) {
                case 0:
                    id = Machine_GetCKind(d[i].is_bike, d[i].machine_kind);
                    break;
                case 1:
                    id = 0x12;
                    break;
                case 2:
                    id = 0x13;
                    break;
                }
                AirRideResult_CreateResult2Player(n, i, gmGetColorAnimFrame(d[i].color), s->placement[i], id, d[i].rider_kind);
                if (s->rule == 0) {
                    tm = s->time[i];
                    if (tm / 3600 > 99) {
                        AirRideResult_SetResultBoard2Time(n, 99, 59, 99, flag, s->show[i]);
                    } else {
                        AirRideResult_SetResultBoard2Time(n, tm / 3600, (tm / 60) % 60,
                                    (s32)(99.0f * (f32)(tm % 60) / 59.0f),
                                    flag, s->show[i]);
                    }
                } else {
                    AirRideResult_SetResultBoard2Dist(n, s->distance[i], flag, s->show[i]);
                }
            } else {
                AirRideResult_SetResultBoard2Retired(n);
            }
            s->row[i] = n;
            n++;
            if (n >= 2) {
                break;
            }
        }
    }
    fn_AirRideResult_StartResultBoard2Intro();
    c = players <= 3;
    for (j = 0; j < 4; j++) {
        idx = s->order[j];
        if (idx != -1) {
            if (d[idx].p_kind == 1) {
                col = 5;
            } else {
                col = idx;
            }
            if (d[idx].rider_kind == 0) {
                id = Machine_GetCKind(d[idx].is_bike, d[idx].machine_kind);
            } else {
                id = -1;
            }
            AirRideResult_CreateResultAllrank2Row(c, col, gmGetColorAnimFrame(d[idx].color), id, d[idx].rider_kind, s->placement[idx]);
            if (s->finished[idx] == 0 && s->show[idx] != 0) {
                on = 1;
            } else {
                on = 0;
            }
            if (s->rule == 0) {
                tm = s->time[idx];
                if (tm / 3600 > 99) {
                    AirRideResult_SetResultAllrank2Time(c, 99, 59, 99, on);
                } else {
                    AirRideResult_SetResultAllrank2Time(c, tm / 3600, (tm / 60) % 60,
                                (s32)(99.0f * (f32)(tm % 60) / 59.0f), on);
                }
            } else {
                AirRideResult_SetResultAllrank2Dist(c, on, s->distance[idx]);
            }
            c++;
        }
    }
}

void AirRideResult_InitResult4(s8 players, s8 course)
{
    s8 si;
    s8 id;
    GmGlobal* g;
    GmGlobalEntryAC8* d;
    s32 i;
    s32 flag;
    s32 tm;
    GmAirRideResult* s;

    g = gmGetGlobalP();
    s = gmGetAirRideResult();
    mnInitResult4();
    mnCreateResult4();
    mnInitResult4Sis();
    AirRideResult_SetResultMap4Course(course);
    s->board = 4;
    d = g->ply_desc;
    for (i = 0; i < 4; i++) {
        si = i;
        s->row[i] = i;
        if (d[i].p_kind == 4) {
            AirRideResult_SetResult4BoardNa(si);
        } else if (s->finished[i] == 0) {
            switch (d[i].rider_kind) {
            case 0:
                id = Machine_GetCKind(d[i].is_bike, d[i].machine_kind);
                break;
            case 1:
                id = 0x12;
                break;
            case 2:
                id = 0x13;
                break;
            }
            if (d[i].p_kind == 1) {
                mnCreateResult4Cpu(i, i, gmGetColorAnimFrame(d[i].color), s->placement[i], id, d[i].rider_kind);
                flag = 0;
            } else {
                AirRideResult_CreateResult4Player(i, i, gmGetColorAnimFrame(d[i].color), s->placement[i], id, d[i].rider_kind);
                flag = gmGetAirRideWinCount(i);
            }
            if ((s32)lbNetIsLinked()) {
                flag = 0;
            }
            if (s->rule == 0) {
                tm = s->time[i];
                if (tm / 3600 > 99) {
                    AirRideResult_SetResult4BoardTime(i, 99, 59, 99, flag, s->show[i]);
                } else {
                    AirRideResult_SetResult4BoardTime(i, tm / 3600, (tm / 60) % 60,
                                (s32)(99.0f * (f32)(tm % 60) / 59.0f),
                                flag, s->show[i]);
                }
            } else {
                AirRideResult_SetResult4BoardDist(i, s->distance[i], flag, s->show[i]);
            }
        } else {
            AirRideResult_SetResult4BoardRetired(si);
        }
    }
    fn_AirRideResult_StartResult4BoardIntro();
}

void AirRideResult_MinorLoad(void)
{
    GmGlobalEntryAC8* src;
    GmAirRideResult* g;
    s32 i;
    s8 humans;
    s8 players;
    s8 course;
    s8 any;
    s8 v;
    s32 j;

    src = gmGetGlobalP()->ply_desc;
    g = gmGetAirRideResult();
    g->ready_mask = 0;
    g->delay = 0;
    for (i = 0; i < 4; i++) {
        g->row[i] = 0;
        g->timer[i] = 0x7D;
        g->state[i] = 0;
    }
    g->rule = gmGetAirRideRule();
    g->mask = 0;
    players = 0;
    humans = 0;
    for (i = 0; i < 4; i++) {
        g->p_kind[i] = src[i].p_kind;
        g->placement[i] = plGetStadiumRacePlacement(i);
        g->time[i] = plGetStadiumRaceTime(i);
        g->lap[i] = gmGetRaceResultLap(i);
        g->distance[i] = plGetStadiumDistance(i);
        g->finished[i] = gmGetRaceResultFinished(i);
        g->show[i] = 1;
        if (g->p_kind[i] == 0) {
            if (g->placement[i] == 0) {
                gmAddAirRideWin(i);
            }
            humans++;
            g->mask |= 1 << i;
        }
        if (g->p_kind[i] != 4) {
            players++;
        }
    }

    course = AirRideSelect_GetCourseIndex(gmGetCurrentStageKind());
    AirRideResult_SortPorts();
    if (gmGetAirRideCourseSelect() != 2 || humans <= 1) {
        gmSetAirRideLoserPort(-1);
    } else {
        for (i = 3; i >= 0; i--) {
            if (g->order[i] != -1 && g->p_kind[g->order[i]] == 0) {
                gmSetAirRideLoserPort(g->order[i]);
                break;
            }
        }
    }
    if (humans <= 1) {
        AirRideResult_InitResult(players, course);
    } else if (humans == 2) {
        AirRideResult_InitResult2(players, course);
    } else {
        AirRideResult_InitResult4(players, course);
    }
    any = 0;
    for (i = 0; i < 4; i++) {
        if (g->p_kind[i] == 0 && g->placement[i] == 0 && g->finished[i] == 0) {
            any = 1;
        }
    }
    if (any) {
        mnCreateResultFog();
        mnRequestResultEffect();
        for (j = 0; j < 4; j++) {
            if (lbNetIsLinked()) {
                v = HSD_PadState.port[(s8)j].a;
                if (v == lbNetGetGcIndex() && g->p_kind[j] == 0 && gmGetRumble(HSD_PadState.port[(s8)j].b)) {
                    lbRumbleAdd(j, j, 0x1C, -2);
                }
            } else if (g->p_kind[j] == 0 && gmGetRumble(j)) {
                lbRumbleAdd(j, j, 0x1C, -2);
            }
        }
    }
    if (g->fade_from_white == 1) {
        lbfade_FadeInFromWhite(1, 0x14);
    }
    lbaudio_PlayPrimaryBGM(0x1A);
    lbMemCardReqSave();
}

void AirRideResult_MinorExit(void) {
    s8 v = gmGetGlobalP()->air_ride_result.board;
    if (v <= 1) {
        mnExitResult();
    } else if (v == 2) {
        mnExitResult2();
    } else {
        mnExitResult4();
    }
    lbStopRumbleAll();
    lbaudio_StopBGM();
}

void AirRideResult_MinorThink(void) {
    AirRideResult_Think();
}
