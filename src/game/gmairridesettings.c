#include "types.h"
#include "msl/string.h"
#include "game/gmglobal.h"
#include "game/lbaudio.h"
#include "game/lbnet.h"
#include "game/mnlib.h"
#include "game/gmscene.h"

s8 AirRideSettings_ItemKind[2][5] = {
    { 0, 15, 2, 3, 16 },
    { 4, 5, 6, -1, -1 },
};
s8 AirRideSettings_OptionNum[2][5] = {
    { 2, 1, 2, 3, -1 },
    { 2, 2, 3, -1, -1 },
};
static s8 var_AirRideSettings_ContentLabels[2][5][4] = {
    { { 0, 1, -1, -1 }, { 2, -1, -1, -1 }, { 0x13, 3, -1, -1 }, { 0x13, 5, 6, -1 }, { -1, -1, -1, -1 } },
    { { 3, 4, -1, -1 }, { 7, 8, -1, -1 }, { 3, 4, 10, -1 }, { -1, -1, -1, -1 }, { -1, -1, -1, -1 } },
};
static s8 AirRideSettings_ItemNum[8] = { 5, 3 };

void AirRideSettings_UpdateCursor(s8 a, s8 b) {
    GmGlobalBlock5C* p = &gmGetGlobalP()->air_ride_menu;
    s16 lim;

    switch (AirRideSettings_ItemKind[a][b]) {
    case 0:
        if (p->rule == 0) {
            fn_Settings_HideSelruleCursorPrimary();
            fn_Settings_ShowSelruleCursorSecondary();
        } else if (p->rule == 1) {
            fn_Settings_ShowSelruleCursorPrimary();
            fn_Settings_HideSelruleCursorSecondary();
        }
        break;
    case 15:
        fn_Settings_ShowSelruleCursorPrimary();
        fn_Settings_ShowSelruleCursorSecondary();
        break;
    case 2:
        if (p->hitpoint == 0) {
            fn_Settings_HideSelruleCursorPrimary();
            fn_Settings_ShowSelruleCursorSecondary();
        } else if (p->hitpoint == AirRideSettings_OptionNum[p->row][p->column[p->row]] - 1) {
            fn_Settings_ShowSelruleCursorPrimary();
            fn_Settings_HideSelruleCursorSecondary();
        } else {
            fn_Settings_ShowSelruleCursorPrimary();
            fn_Settings_ShowSelruleCursorSecondary();
        }
        break;
    case 3:
        if (p->boost == 0) {
            fn_Settings_HideSelruleCursorPrimary();
            fn_Settings_ShowSelruleCursorSecondary();
        } else if (p->boost == AirRideSettings_OptionNum[p->row][p->column[p->row]] - 1) {
            fn_Settings_ShowSelruleCursorPrimary();
            fn_Settings_HideSelruleCursorSecondary();
        } else {
            fn_Settings_ShowSelruleCursorPrimary();
            fn_Settings_ShowSelruleCursorSecondary();
        }
        break;
    case 4:
        if (p->enemy_off == 0) {
            fn_Settings_HideSelruleCursorPrimary();
            fn_Settings_ShowSelruleCursorSecondary();
        } else if (p->enemy_off == AirRideSettings_OptionNum[p->row][p->column[p->row]] - 1) {
            fn_Settings_ShowSelruleCursorPrimary();
            fn_Settings_HideSelruleCursorSecondary();
        } else {
            fn_Settings_ShowSelruleCursorPrimary();
            fn_Settings_ShowSelruleCursorSecondary();
        }
        break;
    case 5:
        if (p->game_tempo == 0) {
            fn_Settings_HideSelruleCursorPrimary();
            fn_Settings_ShowSelruleCursorSecondary();
        } else if (p->game_tempo == AirRideSettings_OptionNum[p->row][p->column[p->row]] - 1) {
            fn_Settings_ShowSelruleCursorPrimary();
            fn_Settings_HideSelruleCursorSecondary();
        } else {
            fn_Settings_ShowSelruleCursorPrimary();
            fn_Settings_ShowSelruleCursorSecondary();
        }
        break;
    case 6:
        if (p->linked != 0) {
            lim = AirRideSettings_OptionNum[p->row][p->column[p->row]] - 2;
        } else {
            lim = AirRideSettings_OptionNum[p->row][p->column[p->row]] - 1;
        }
        if (p->course_select == 0) {
            fn_Settings_HideSelruleCursorPrimary();
            fn_Settings_ShowSelruleCursorSecondary();
        } else if (p->course_select == lim) {
            fn_Settings_ShowSelruleCursorPrimary();
            fn_Settings_HideSelruleCursorSecondary();
        } else {
            fn_Settings_ShowSelruleCursorPrimary();
            fn_Settings_ShowSelruleCursorSecondary();
        }
        break;
    case -1:
    case 16:
        break;
    }
}

static inline void openItem(s8 a, s8 b, s8 v) {
    s32 i;
    fn_Settings_SelectSelruleFrame(a, b);
    fn_Settings_SelectSelruleContents(a, b, v + 1);
    fn_Settings_HideSelruleContents(a, b, 0);
    for (i = 0; i < AirRideSettings_OptionNum[a][b]; i++) {
        mnShowOption(a, b, i + 1);
    }
    fn_Settings_SetSelruleCursorPos(a, b, v);
    mnShowCursor();
    AirRideSettings_SetDescription(a, b, v);
}

void AirRideSettings_SelectItem(s8 a, s8 b) {
    GmGlobal* g = gmGetGlobalP();
    s32 i;
    s8 v;
    s16 lim;

    switch (AirRideSettings_ItemKind[a][b]) {
    case 0:
        openItem(a, b, g->air_ride_menu.rule);
        break;
    case 15:
        fn_Settings_SelectSelruleFrame(a, b);
        fn_Settings_SelectSelruleNum();
        fn_Settings_SetSelruleCursorPos(a, b, 0);
        mnShowCursor();
        if (g->air_ride_menu.rule == 0) {
            if (g->air_ride_menu.laps == 0) {
                AirRideSettings_SetDescription(a, b, 1);
            } else {
                AirRideSettings_SetDescription(a, b, 0);
            }
        } else if (g->air_ride_menu.rule == 1) {
            AirRideSettings_SetDescription(a, b, 2);
        }
        break;
    case 2:
        openItem(a, b, g->air_ride_menu.hitpoint);
        break;
    case 3:
        openItem(a, b, g->air_ride_menu.boost);
        break;
    case 16:
        fn_Settings_SelectSelruleFrame2(a);
        AirRideSettings_SetDescription(a, b, 0);
        break;
    case 4:
        openItem(a, b, g->air_ride_menu.enemy_off);
        break;
    case 5:
        openItem(a, b, g->air_ride_menu.game_tempo);
        break;
    case 6:
        if (g->air_ride_menu.linked != 0) {
            lim = AirRideSettings_OptionNum[a][b] - 1;
        } else {
            lim = AirRideSettings_OptionNum[a][b];
        }
        fn_Settings_SelectSelruleFrame(a, b);
        fn_Settings_SelectSelruleContents(a, b, g->air_ride_menu.course_select + 1);
        fn_Settings_HideSelruleContents(a, b, 0);
        for (i = 0; i < lim; i++) {
            mnShowOption(a, b, i + 1);
        }
        fn_Settings_SetSelruleCursorPos(a, b, g->air_ride_menu.course_select);
        mnShowCursor();
        AirRideSettings_SetDescription(a, b, g->air_ride_menu.course_select);
        break;
    case -1:
    case 1:
        break;
    }
}

static inline void closeItem(s8 a, s8 b, s8 v) {
    s32 i;
    fn_Settings_DeselectSelruleFrame(a, b);
    fn_Settings_DeselectSelruleContents(a, b, v + 1);
    fn_Settings_SetSelruleContentsLabel(a, b, 0, var_AirRideSettings_ContentLabels[a][b][v]);
    mnShowOption(a, b, 0);
    for (i = 0; i < AirRideSettings_OptionNum[a][b]; i++) {
        fn_Settings_HideSelruleContents(a, b, i + 1);
    }
    mnHideCursor();
}

void AirRideSettings_DeselectItem(s8 a, s8 b) {
    GmGlobal* g = gmGetGlobalP();
    s32 i;
    s16 lim;

    switch (AirRideSettings_ItemKind[a][b]) {
    case 0:
        closeItem(a, b, g->air_ride_menu.rule);
        break;
    case 15:
        fn_Settings_DeselectSelruleFrame(a, b);
        fn_Settings_DeselectSelruleNum();
        mnHideCursor();
        break;
    case 2:
        closeItem(a, b, g->air_ride_menu.hitpoint);
        break;
    case 3:
        closeItem(a, b, g->air_ride_menu.boost);
        break;
    case 16:
        fn_Settings_DeselectSelruleFrame2(g->air_ride_menu.row);
        mnHideCursor();
        break;
    case 4:
        closeItem(a, b, g->air_ride_menu.enemy_off);
        break;
    case 5:
        closeItem(a, b, g->air_ride_menu.game_tempo);
        break;
    case 6:
        if (g->air_ride_menu.linked != 0) {
            lim = AirRideSettings_OptionNum[a][b] - 1;
        } else {
            lim = AirRideSettings_OptionNum[a][b];
        }
        fn_Settings_DeselectSelruleFrame(a, b);
        fn_Settings_DeselectSelruleContents(a, b, g->air_ride_menu.course_select + 1);
        fn_Settings_SetSelruleContentsLabel(a, b, 0, var_AirRideSettings_ContentLabels[a][b][g->air_ride_menu.course_select]);
        mnShowOption(a, b, 0);
        for (i = 0; i < lim; i++) {
            fn_Settings_HideSelruleContents(a, b, i + 1);
        }
        mnHideCursor();
        break;
    case -1:
    case 1:
        break;
    }
}

void AirRideSettings_Think(void) {
    GmGlobal* g = gmGetGlobalP();
    GmGlobalBlock5C* p = &g->air_ride_menu;
    u64 b0;
    u64 b1;
    u64 b2;
    s32 old;
    s32 newv;
    s32 changed;

    if (g->air_ride_menu.loading_leave == 1) {
        if (gmIsBeforeMinorFrame(30) == 1) {
            return;
        }
    } else if (gmIsBeforeMinorFrame(5) == 1) {
        return;
    }
    if (gmGetMinorExitTimer() != -1) {
        if (gmTickMinorExitTimer() == 1) {
            gmStoreDirection(0x100);
            gmExitMinor();
        }
        return;
    }
    if (p->wait > 0) {
        p->wait--;
        return;
    }
    b0 = Pad_GetDown(20);
    b1 = Pad_GetRepeat(20);
    b2 = Pad_GetRapidHeld(20);
    if (b0 & 0x1160) {
        lbaudio_PlayKetteiSFX();
        if (AirRideSettings_ItemKind[p->row][p->column[p->row]] == 16) {
            p->wait = 5;
            AirRideSettings_DeselectItem(p->row, p->column[p->row]);
            p->row = 1;
            AirRideSettings_SelectItem(p->row, p->column[p->row]);
            AirRideSettings_UpdateCursor(p->row, p->column[p->row]);
            mnSelruleGoToSecondPage();
            p->pending = -1;
            p->delay = 0;
        } else {
            gmStoreDirectionPort(0);
            gmStoreDirection(0x100);
            gmExitMinor();
        }
        return;
    } else if (b0 & 0x200) {
        lbaudio_PlayCancelSFX();
        if (p->row != 0) {
            p->wait = 5;
            AirRideSettings_DeselectItem(p->row, p->column[p->row]);
            p->row = 0;
            AirRideSettings_SelectItem(p->row, p->column[p->row]);
            AirRideSettings_UpdateCursor(p->row, p->column[p->row]);
            mnSelruleGoToFirstPage();
            p->pending = -1;
            p->delay = 0;
        } else {
            gmStoreDirectionPort(0);
            gmStoreDirection(0x100);
            gmExitMinor();
        }
        return;
    } else if (b0 & 0x10) {
        lbaudio_PlayKetteiSFX();
        if (p->row == 0) {
            p->wait = 5;
            AirRideSettings_DeselectItem(p->row, p->column[p->row]);
            p->row = 1;
            AirRideSettings_SelectItem(p->row, p->column[p->row]);
            AirRideSettings_UpdateCursor(p->row, p->column[p->row]);
            mnSelruleGoToSecondPage();
            p->pending = -1;
            p->delay = 0;
        } else {
            gmStoreDirectionPort(0);
            gmStoreDirection(0x100);
            gmExitMinor();
        }
    }

    old = p->column[p->row];
    if (b1 & 0x10008) {
        if (p->column[p->row] > 0) {
            p->column[p->row]--;
        }
    } else if (b1 & 0x20004) {
        if (old < AirRideSettings_ItemNum[p->row] - 1) {
            p->column[p->row]++;
        }
    }
    if (old != p->column[p->row]) {
        lbaudio_PlayCursorSFX();
        AirRideSettings_DeselectItem(p->row, old);
        AirRideSettings_SelectItem(p->row, p->column[p->row]);
        AirRideSettings_UpdateCursor(p->row, p->column[p->row]);
        p->pending = -1;
        p->delay = 0;
        return;
    }

    changed = 0;
    switch (AirRideSettings_ItemKind[p->row][p->column[p->row]]) {
    case -1:
        break;
    case 0:
        if (b1 & 0x40001) {
            if (p->rule == 1) {
                old = p->rule;
                p->rule = 0;
                AirRideSettings_SetSelruleFrameLabel(p->row, p->column[p->row] + 1, 1);
                fn_Settings_SetSelruleNumValue(p->laps, 0);
                changed = 1;
                newv = p->rule;
            }
        } else if (b1 & 0x80002) {
            if (p->rule == 0) {
                old = p->rule;
                p->rule = 1;
                AirRideSettings_SetSelruleFrameLabel(p->row, p->column[p->row] + 1, 11);
                fn_Settings_SetSelruleNumValue(p->time_limit_minutes, 1);
                changed = 1;
                newv = p->rule;
            }
        }
        break;
    case 15:
        if (p->delay > 0) {
            if (--p->delay <= 0) {
                if (p->rule == 0) {
                    p->laps = p->pending;
                    lbaudio_PlayCursorSFX();
                    fn_Settings_SetSelruleNumValue(p->laps, 0);
                    if (p->laps == 0) {
                        AirRideSettings_SetDescription(p->row, p->column[p->row], 1);
                    } else {
                        AirRideSettings_SetDescription(p->row, p->column[p->row], 0);
                    }
                    AirRideSettings_UpdateCursor(p->row, p->column[p->row]);
                } else if (p->rule == 1) {
                    p->time_limit_minutes = p->pending;
                    lbaudio_PlayCursorSFX();
                    fn_Settings_SetSelruleNumValue(p->time_limit_minutes, 1);
                    AirRideSettings_SetDescription(p->row, p->column[p->row], 2);
                    AirRideSettings_UpdateCursor(p->row, p->column[p->row]);
                }
            }
            return;
        }
        if (p->rule == 0) {
            s16 prev = p->laps;
            s32 v = prev;
            if (b2 & 0x40001) {
                v = prev - 1;
                if ((s16)v < 0) {
                    v = 99;
                    changed = 1;
                }
            } else if (b2 & 0x80002) {
                v = prev + 1;
                if ((s16)v > 99) {
                    v = 0;
                    changed = 1;
                }
            }
            if ((s16)v != prev) {
                if (changed) {
                    p->pending = v;
                    p->delay = 8;
                    return;
                }
                p->laps = v;
                lbaudio_PlayCursorSFX();
                fn_Settings_SetSelruleNumValue(p->laps, 0);
                if (p->laps == 0) {
                    AirRideSettings_SetDescription(p->row, p->column[p->row], 1);
                } else {
                    AirRideSettings_SetDescription(p->row, p->column[p->row], 0);
                }
                AirRideSettings_UpdateCursor(p->row, p->column[p->row]);
                return;
            }
        } else if (p->rule == 1) {
            s16 prev = p->time_limit_minutes;
            s32 v = prev;
            if (b2 & 0x40001) {
                v = prev - 1;
                if ((s16)v < 1) {
                    v = 99;
                    changed = 1;
                }
            } else if (b2 & 0x80002) {
                v = prev + 1;
                if ((s16)v > 99) {
                    v = 1;
                    changed = 1;
                }
            }
            if ((s16)v != prev) {
                if (changed) {
                    p->pending = v;
                    p->delay = 8;
                    return;
                }
                p->time_limit_minutes = v;
                lbaudio_PlayCursorSFX();
                fn_Settings_SetSelruleNumValue(p->time_limit_minutes, 1);
                AirRideSettings_SetDescription(p->row, p->column[p->row], 2);
                AirRideSettings_UpdateCursor(p->row, p->column[p->row]);
                return;
            }
        }
        break;
    case 2:
        if (b1 & 0x40001) {
            u8 u = p->hitpoint;
            if (u != 0) {
                old = u;
                p->hitpoint = u - 1;
                changed = 1;
                newv = p->hitpoint;
            }
        } else if (b1 & 0x80002) {
            u8 u = p->hitpoint;
            if (u < AirRideSettings_OptionNum[p->row][p->column[p->row]] - 1) {
                old = u;
                p->hitpoint = u + 1;
                changed = 1;
                newv = p->hitpoint;
            }
        }
        break;
    case 3:
        if (b1 & 0x40001) {
            u8 u = p->boost;
            if (u != 0) {
                old = u;
                p->boost = u - 1;
                changed = 1;
                newv = p->boost;
            }
        } else if (b1 & 0x80002) {
            u8 u = p->boost;
            if (u < AirRideSettings_OptionNum[p->row][p->column[p->row]] - 1) {
                old = u;
                p->boost = u + 1;
                changed = 1;
                newv = p->boost;
            }
        }
        break;
    case 16:
        if (b1 & 0x80002) {
            lbaudio_PlayKetteiSFX();
            p->wait = 5;
            AirRideSettings_DeselectItem(p->row, p->column[p->row]);
            p->row = 1;
            p->column[p->row] = 0;
            AirRideSettings_SelectItem(p->row, p->column[p->row]);
            AirRideSettings_UpdateCursor(p->row, p->column[p->row]);
            mnSelruleGoToSecondPage();
            return;
        }
        break;
    case 4:
        if (b1 & 0x40001) {
            u8 u = p->enemy_off;
            if (u != 0) {
                old = u;
                p->enemy_off = u - 1;
                changed = 1;
                newv = p->enemy_off;
            }
        } else if (b1 & 0x80002) {
            u8 u = p->enemy_off;
            if (u < AirRideSettings_OptionNum[p->row][p->column[p->row]] - 1) {
                old = u;
                p->enemy_off = u + 1;
                changed = 1;
                newv = p->enemy_off;
            }
        }
        break;
    case 5:
        if (b1 & 0x40001) {
            u8 u = p->game_tempo;
            if (u != 0) {
                old = u;
                p->game_tempo = u - 1;
                changed = 1;
                newv = p->game_tempo;
            }
        } else if (b1 & 0x80002) {
            u8 u = p->game_tempo;
            if (u < AirRideSettings_OptionNum[p->row][p->column[p->row]] - 1) {
                old = u;
                p->game_tempo = u + 1;
                changed = 1;
                newv = p->game_tempo;
            }
        }
        break;
    case 6:
        if (b1 & 0x40001) {
            u8 u = p->course_select;
            if (u != 0) {
                old = u;
                p->course_select = u - 1;
                changed = 1;
                newv = p->course_select;
            }
        } else if (b1 & 0x80002) {
            s16 lim;
            u8 u;
            if (p->linked) {
                lim = AirRideSettings_OptionNum[p->row][p->column[p->row]] - 2;
            } else {
                lim = AirRideSettings_OptionNum[p->row][p->column[p->row]] - 1;
            }
            u = p->course_select;
            if (u < lim) {
                old = u;
                p->course_select = u + 1;
                changed = 1;
                newv = p->course_select;
            }
        }
        break;
    }
    if (changed) {
        s8 s;
        s8 c;
        lbaudio_PlayCursorSFX();
        fn_Settings_DeselectSelruleContents(p->row, p->column[p->row], (s8)old + 1);
        c = p->row;
        s = p->column[c];
        fn_Settings_SelectSelruleContents(c, s, (s8)newv + 1);
        fn_Settings_SetSelruleCursorPos(c, s, newv);
        AirRideSettings_SetDescription(c, s, newv);
        AirRideSettings_UpdateCursor(p->row, p->column[p->row]);
    }
}

void AirRideSettings_LoadValues(void) {
    GmGlobal* g = gmGetGlobalP();
    GmGlobal* s = gmGetGlobalP();

    if (s->air_ride.rule == 0) {
        g->air_ride_menu.rule = 0;
    } else if (s->air_ride.rule == 1) {
        g->air_ride_menu.rule = 1;
    } else {
        g->air_ride_menu.rule = 0;
    }
    g->air_ride_menu.laps = s->air_ride.laps;
    g->air_ride_menu.time_limit_minutes = s->air_ride.time_limit / 60;
    if (s->air_ride.hitpoint) {
        g->air_ride_menu.hitpoint = 1;
    } else {
        g->air_ride_menu.hitpoint = 0;
    }
    if (s->air_ride.boost == 0) {
        g->air_ride_menu.boost = 0;
    } else if (s->air_ride.boost == 1) {
        g->air_ride_menu.boost = 1;
    } else {
        g->air_ride_menu.boost = 2;
    }
    if (s->air_ride.enemy_req) {
        g->air_ride_menu.enemy_off = 0;
    } else {
        g->air_ride_menu.enemy_off = 1;
    }
    if (s->air_ride.game_tempo == 2) {
        g->air_ride_menu.game_tempo = 1;
    } else {
        g->air_ride_menu.game_tempo = 0;
    }
    switch (gmGetAirRideCourseSelect()) {
    case 0:
        g->air_ride_menu.course_select = 0;
        break;
    case 1:
        g->air_ride_menu.course_select = 1;
        break;
    case 2:
        if (g->air_ride_menu.linked) {
            g->air_ride_menu.course_select = 0;
        } else {
            g->air_ride_menu.course_select = 2;
        }
        break;
    }
}

static inline GmGlobalBlock5C* getAirRideMenu(void) {
    GmGlobalBlock5C* p = &gmGetGlobalP()->air_ride_menu;
    (void*)gmGetGlobalP();
    return p;
}

void AirRideSettings_InitSelectData(void) {
    GmGlobalBlock5C* p = getAirRideMenu();
    memset(p, 0, 0x12);
    AirRideSettings_LoadValues();
    p->loading_leave = 0;
}

void AirRideSettings_ClearLoadingLeave(void) {
    GmGlobal* p = gmGetGlobalP();
    p->air_ride_menu.loading_leave = 0;
}

static inline void createContents(s8 i, s8 j, s32 v) {
    s32 k;
    fn_Settings_CreateSelruleContents(i, j, 0, var_AirRideSettings_ContentLabels[i][j][v]);
    for (k = 0; k < AirRideSettings_OptionNum[i][j]; k++) {
        if (var_AirRideSettings_ContentLabels[i][j][k] != -1) {
            fn_Settings_CreateSelruleContents(i, j, k + 1, var_AirRideSettings_ContentLabels[i][j][k]);
            fn_Settings_HideSelruleContents(i, j, k + 1);
        }
    }
}

void AirRideSettings_CreateItemContents(s8 i, s8 j) {
    GmGlobal* g = gmGetGlobalP();
    u8* o;
    s32 k;
    s16 n;

    switch (AirRideSettings_ItemKind[i][j]) {
    case -1:
        break;
    case 16:
        break;
    case 0:
        createContents(i, j, g->air_ride_menu.rule);
        break;
    case 15:
        if (g->air_ride_menu.rule == 0) {
            fn_Settings_CreateSelruleNum(i, j, g->air_ride_menu.laps, 0);
        } else if (g->air_ride_menu.rule == 1) {
            fn_Settings_CreateSelruleNum(i, j, g->air_ride_menu.time_limit_minutes, 1);
        }
        break;
    case 2:
        createContents(i, j, g->air_ride_menu.hitpoint);
        break;
    case 3:
        createContents(i, j, g->air_ride_menu.boost);
        break;
    case 4:
        createContents(i, j, g->air_ride_menu.enemy_off);
        break;
    case 5:
        createContents(i, j, g->air_ride_menu.game_tempo);
        break;
    case 6:
        if (g->air_ride_menu.linked) {
            n = AirRideSettings_OptionNum[i][j] - 1;
        } else {
            n = AirRideSettings_OptionNum[i][j];
        }
        fn_Settings_CreateSelruleContents(i, j, 0, var_AirRideSettings_ContentLabels[i][j][g->air_ride_menu.course_select]);
        for (k = 0; k < n; k++) {
            if (var_AirRideSettings_ContentLabels[i][j][k] != -1) {
                fn_Settings_CreateSelruleContents(i, j, k + 1, var_AirRideSettings_ContentLabels[i][j][k]);
                fn_Settings_HideSelruleContents(i, j, k + 1);
            }
        }
        break;
    }
}

void AirRideSettings_MinorLoad(void) {
    GmGlobalBlock5C* p = getAirRideMenu();
    s32 i;
    s32 j;

    p->row = 0;
    p->column[0] = 0;
    p->column[1] = 0;
    p->wait = 0;
    p->delay = 0;
    p->pending = -1;
    if (lbNetIsLinked()) {
        p->linked = 1;
    } else {
        p->linked = 0;
    }
    AirRideSettings_LoadValues();
    mnInitSelrule();
    mnCreateSelrule();
    mnInitSelruleSis();

    for (i = 0; i < 2; i++) {
        fn_Settings_CreateSelruleFpos(i, AirRideSettings_ItemNum[i]);
    }
    for (i = 0; i < 2; i++) {
        for (j = 0; j < AirRideSettings_ItemNum[i]; j++) {
            GmGlobal* g = gmGetGlobalP();
            switch (AirRideSettings_ItemKind[(s8)i][(s8)j]) {
            case -1:
                break;
            case 16:
                fn_Settings_CreateSelruleFrame2(i, j);
                break;
            case 15:
                if (g->air_ride_menu.rule == 0) {
                    mnCreateSelruleItem(i, j, AirRideSettings_OptionNum[(s8)i][(s8)j], 1);
                } else if (g->air_ride_menu.rule == 1) {
                    mnCreateSelruleItem(i, j, AirRideSettings_OptionNum[(s8)i][(s8)j], 11);
                }
                break;
            case 6: {
                s16 v;
                if (g->air_ride_menu.linked) {
                    v = AirRideSettings_OptionNum[(s8)i][(s8)j] - 1;
                } else {
                    v = AirRideSettings_OptionNum[(s8)i][(s8)j];
                }
                mnCreateSelruleItem(i, j, v, AirRideSettings_ItemKind[(s8)i][(s8)j]);
                break;
            }
            default:
                mnCreateSelruleItem(i, j, AirRideSettings_OptionNum[(s8)i][(s8)j], AirRideSettings_ItemKind[(s8)i][(s8)j]);
                break;
            }
            AirRideSettings_CreateItemContents(i, j);
        }
    }
    fn_Settings_CreateSelruleCursor(p->row, p->column[p->row], 0, 0);
    AirRideSettings_SelectItem(p->row, p->column[p->row]);
    AirRideSettings_UpdateCursor(p->row, p->column[p->row]);
    fn_mnHideSelruleDescription();
    p->loading_leave = 0;
}

void AirRideSettings_StoreValues(void) {
    GmGlobal* g = gmGetGlobalP();
    GmGlobal* s = gmGetGlobalP();

    if (g->air_ride_menu.rule == 0) {
        s->air_ride.rule = 0;
    } else if (g->air_ride_menu.rule == 1) {
        s->air_ride.rule = 1;
    } else {
        s->air_ride.rule = 0;
    }
    s->air_ride.laps = g->air_ride_menu.laps;
    s->air_ride.time_limit = g->air_ride_menu.time_limit_minutes * 60;
    if (g->air_ride_menu.hitpoint == 1) {
        s->air_ride.hitpoint = 1;
    } else {
        s->air_ride.hitpoint = 0;
    }
    if (g->air_ride_menu.boost == 0) {
        s->air_ride.boost = 0;
    } else if (g->air_ride_menu.boost == 1) {
        s->air_ride.boost = 1;
    } else {
        s->air_ride.boost = 2;
    }
    if (g->air_ride_menu.enemy_off == 0) {
        s->air_ride.enemy_req = 1;
    } else {
        s->air_ride.enemy_req = 0;
    }
    if (g->air_ride_menu.game_tempo == 1) {
        s->air_ride.game_tempo = 2;
    } else {
        s->air_ride.game_tempo = 1;
    }
    if (g->air_ride_menu.course_select == 0) {
        gmSetAirRideCourseSelect(0);
    } else if (g->air_ride_menu.course_select == 1) {
        gmSetAirRideCourseSelect(1);
    } else {
        gmSetAirRideCourseSelect(2);
    }
}

void AirRideSettings_MinorExit(void) {
    mnExitSelrule();
    AirRideSettings_StoreValues();
}

void AirRideSettings_MinorThink(void) {
    AirRideSettings_Think();
}
