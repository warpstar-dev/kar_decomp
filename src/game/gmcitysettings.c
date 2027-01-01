#include "types.h"
#include "msl/string.h"
#include "game/gmglobal.h"
#include "game/lbaudio.h"
#include "game/mnlib.h"
#include "game/gmscene.h"

s8 CitySettings_OptionLabel[1][5][4] = {
    { { 2, -1, -1, -1 }, { 7, 8, -1, -1 }, { 9, -1, -1, -1 }, { 3, 4, -1, -1 }, { -1, -1, -1, -1 } },
};
s8 CitySettings_ItemNum[1] = { 4 };
s8 CitySettings_ItemKind[1][5] = { { 11, 5, 12, 13, -1 } };
s8 CitySettings_OptionNum[1][5] = { { 1, 2, 1, 2, -1 } };

void CitySettings_UpdateCursor(s8 a, s8 b) {
    GmGlobal* p = (GmGlobal*)gmGetGlobalP();

    switch (CitySettings_ItemKind[a][b]) {
    case 11:
        fn_Settings_ShowSelruleCursorPrimary();
        fn_Settings_ShowSelruleCursorSecondary();
        break;
    case 5:
        if (p->city_menu.game_tempo == 0) {
            fn_Settings_HideSelruleCursorPrimary();
            fn_Settings_ShowSelruleCursorSecondary();
        } else if (p->city_menu.game_tempo == CitySettings_OptionNum[p->city_menu.page][p->city_menu.cursor] - 1) {
            fn_Settings_ShowSelruleCursorPrimary();
            fn_Settings_HideSelruleCursorSecondary();
        } else {
            fn_Settings_ShowSelruleCursorPrimary();
            fn_Settings_ShowSelruleCursorSecondary();
        }
        break;
    case 12:
        fn_Settings_ShowSelruleCursorPrimary();
        fn_Settings_ShowSelruleCursorSecondary();
        break;
    case 13:
        if (p->city_menu.events_off == 0) {
            fn_Settings_HideSelruleCursorPrimary();
            fn_Settings_ShowSelruleCursorSecondary();
        } else if (p->city_menu.events_off == CitySettings_OptionNum[p->city_menu.page][p->city_menu.cursor] - 1) {
            fn_Settings_ShowSelruleCursorPrimary();
            fn_Settings_HideSelruleCursorSecondary();
        } else {
            fn_Settings_ShowSelruleCursorPrimary();
            fn_Settings_ShowSelruleCursorSecondary();
        }
        break;
    case -1:
        break;
    }
}

static inline void deselect(s8 a, s8 b) {
    GmGlobal* g = (void*)gmGetGlobalP();

    switch (CitySettings_ItemKind[a][b]) {
    case 11:
        fn_Settings_DeselectSelruleFrame(a, b);
        fn_Settings_DeselectSelruleNum();
        mnHideCursor();
        break;
    case 5: {
        s32 m;
        s8 t;
        t = g->city_menu.game_tempo;
        fn_Settings_DeselectSelruleFrame(a, b);
        fn_Settings_DeselectSelruleContents(a, b, t + 1);
        fn_Settings_SetSelruleContentsLabel(a, b, 0, CitySettings_OptionLabel[a][b][t]);
        mnShowOption(a, b, 0);
        for (m = 0; m < CitySettings_OptionNum[a][b]; m++) {
            fn_Settings_HideSelruleContents(a, b, m + 1);
        }
        mnHideCursor();
        break;
    }
    case 12:
        fn_Settings_DeselectSelruleFrame(a, b);
        CitySettings_DeselectSelruleStadium();
        mnHideCursor();
        break;
    case 13: {
        s32 m2;
        s8 t2;
        t2 = g->city_menu.events_off;
        fn_Settings_DeselectSelruleFrame(a, b);
        fn_Settings_DeselectSelruleContents(a, b, t2 + 1);
        fn_Settings_SetSelruleContentsLabel(a, b, 0, CitySettings_OptionLabel[a][b][t2]);
        mnShowOption(a, b, 0);
        for (m2 = 0; m2 < CitySettings_OptionNum[a][b]; m2++) {
            fn_Settings_HideSelruleContents(a, b, m2 + 1);
        }
        mnHideCursor();
        break;
    }
    case -1:
        break;
    }
}

static inline void select(s8 b, s8 a) {
    GmGlobalBlockBC* sub = &((GmGlobal*)gmGetGlobalP())->city_menu;
    s8 t2;
    s32 m2;
    s8 t;
    s32 m;

    switch (CitySettings_ItemKind[b][a]) {
    case 11:
        fn_Settings_SelectSelruleFrame(b, a);
        fn_Settings_SelectSelruleNum();
        fn_Settings_SetSelruleCursorPos(b, a, 0);
        mnShowCursor();
        fn_Settings_SetSelruleCursorFrame(0);
        CitySettings_SetDescription(b, a, 0);
        break;
    case 5: {
        t = sub->game_tempo;
        fn_Settings_SelectSelruleFrame(b, a);
        fn_Settings_SelectSelruleContents(b, a, t + 1);
        fn_Settings_HideSelruleContents(b, a, 0);
        for (m = 0; m < CitySettings_OptionNum[b][a]; m++) {
            mnShowOption(b, a, m + 1);
        }
        fn_Settings_SetSelruleCursorPos(b, a, t);
        mnShowCursor();
        fn_Settings_SetSelruleCursorFrame(0);
        CitySettings_SetDescription(b, a, t);
        break;
    }
    case 12:
        fn_Settings_SelectSelruleFrame(b, a);
        CitySettings_SelectSelruleStadium();
        fn_Settings_SetSelruleCursorPos(b, a, 0);
        mnShowCursor();
        fn_Settings_SetSelruleCursorFrame(1);
        if (sub->stadium_groups[sub->stadium_index] == 0) {
            CitySettings_SetDescription(b, a, 0);
        } else {
            CitySettings_SetDescription(b, a, 1);
        }
        break;
    case 13: {
        t2 = sub->events_off;
        fn_Settings_SelectSelruleFrame(b, a);
        fn_Settings_SelectSelruleContents(b, a, t2 + 1);
        fn_Settings_HideSelruleContents(b, a, 0);
        for (m2 = 0; m2 < CitySettings_OptionNum[b][a]; m2++) {
            mnShowOption(b, a, m2 + 1);
        }
        fn_Settings_SetSelruleCursorPos(b, a, t2);
        mnShowCursor();
        fn_Settings_SetSelruleCursorFrame(0);
        CitySettings_SetDescription(b, a, t2);
        break;
    }
    case -1:
        break;
    }
}

static inline void upd(s8 a, s8 b, s32 v) {
    fn_Settings_SelectSelruleContents(a, b, (s8)v + 1);
    fn_Settings_SetSelruleCursorPos(a, b, v);
    CitySettings_SetDescription(a, b, v);
}

static inline void desel2(s8 a, s8 b) { deselect(a, b); }
static inline void sel2(s8 a, s8 b) { select(a, b); }
static inline GmGlobalBlockBC* getCityMenu(GmGlobal* g) { return &g->city_menu; }

void CitySettings_Think(void) {
    GmGlobal* g = (GmGlobal*)gmGetGlobalP();
    GmGlobalBlockBC* p = getCityMenu(g);
    u64 b1;
    u64 b0;
    s32 changed;
    
    u64 b2;
    s16 vb;
    s32 va;
    u8 ua;
    u8 ub;
    s8 prevb;
    s32 old;
    s32 newv;
    u8 uc;
    u8 ud;

    if (p->loading_leave == 1) {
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
        gmStoreDirectionPort(0);
        gmStoreDirection(0x100);
        gmExitMinor();
        return;
    } else if (b0 & 0x200) {
        lbaudio_PlayCancelSFX();
        gmStoreDirectionPort(0);
        gmStoreDirection(0x100);
        gmExitMinor();
        return;
    } else if (b0 & 0x10) {
        lbaudio_PlayKetteiSFX();
        gmStoreDirectionPort(0);
        gmStoreDirection(0x100);
        gmExitMinor();
    }

    old = p->cursor;
    if (b1 & 0x10008) {
        if (p->cursor > 0) {
            p->cursor--;
        }
    } else if (b1 & 0x20004) {
        if (old < CitySettings_ItemNum[p->page] - 1) {
            p->cursor++;
        }
    }
    if (old != p->cursor) {
        lbaudio_PlayCursorSFX();
        desel2(p->page, old);
        sel2(p->page, p->cursor);
        CitySettings_UpdateCursor(p->page, p->cursor);
        p->pending = -1;
        p->delay = 0;
        return;
    }

    changed = 0;
    switch (CitySettings_ItemKind[p->page][p->cursor]) {
    case 11:
        if (p->delay > 0) {
            if (--p->delay <= 0) {
                p->timer_minutes = p->pending;
                lbaudio_PlayCursorSFX();
                fn_Settings_SetSelruleNumValue(p->timer_minutes, 1);
                CitySettings_UpdateCursor(p->page, p->cursor);
                p->delay = 0;
                p->pending = -1;
            }
            return;
        } else {
            vb = p->timer_minutes;
            va = vb;
            if (b1 & 0x40001) {
                va = vb - 1;
                if ((s16)va < 3) {
                    va = 7;
                    changed = 1;
                }
            } else if (b1 & 0x80002) {
                va = vb + 1;
                if ((s16)va > 7) {
                    va = 3;
                    changed = 1;
                }
            }
            if ((s16)va != vb) {
                if (changed) {
                    p->pending = va;
                    p->delay = 8;
                    return;
                }
                p->timer_minutes = va;
                lbaudio_PlayCursorSFX();
                fn_Settings_SetSelruleNumValue(p->timer_minutes, 1);
                CitySettings_UpdateCursor(p->page, p->cursor);
                return;
            }
        }
        break;
    case 5:
        if (b1 & 0x40001) {
            ua = p->game_tempo;
            if (ua != 0) {
                old = ua;
                p->game_tempo = ua - 1;
                changed = 1;
                newv = p->game_tempo;
            }
        } else if (b1 & 0x80002) {
            ub = p->game_tempo;
            if (ub < CitySettings_OptionNum[p->page][p->cursor] - 1) {
                old = ub;
                p->game_tempo = ub + 1;
                changed = 1;
                newv = p->game_tempo;
            }
        }
        break;
    case 12:
        if (p->delay > 0) {
            if (--p->delay <= 0) {
                p->stadium_index = p->pending;
                lbaudio_PlayCursorSFX();
                CitySettings_SetSelruleStadiumGroup(p->stadium_groups[p->stadium_index]);
                if (p->stadium_index == 0) {
                    CitySettings_SetDescription(p->page, p->cursor, 0);
                } else {
                    CitySettings_SetDescription(p->page, p->cursor, 1);
                }
                CitySettings_UpdateCursor(p->page, p->cursor);
                p->delay = 0;
                p->pending = -1;
            }
            return;
        } else {
            prevb = p->stadium_index;
            vb = prevb;
            if (b1 & 0x40001) {
                vb--;
                if ((s16)vb < 0) {
                    changed = 1;
                    vb = p->stadium_num - 1;
                }
            } else if (b1 & 0x80002) {
                vb++;
                if ((s16)vb > p->stadium_num - 1) {
                    vb = 0;
                    changed = 1;
                }
            }
            if ((s16)vb != prevb) {
                if (changed) {
                    p->pending = vb;
                    p->delay = 8;
                    return;
                }
                lbaudio_PlayCursorSFX();
                p->stadium_index = vb;
                CitySettings_SetSelruleStadiumGroup(p->stadium_groups[p->stadium_index]);
                if (p->stadium_index == 0) {
                    CitySettings_SetDescription(p->page, p->cursor, 0);
                } else {
                    CitySettings_SetDescription(p->page, p->cursor, 1);
                }
                CitySettings_UpdateCursor(p->page, p->cursor);
                return;
            }
        }
        break;
    case 13:
        if (b1 & 0x40001) {
            uc = p->events_off;
            if (uc != 0) {
                old = uc;
                p->events_off = uc - 1;
                changed = 1;
                newv = p->events_off;
            }
        } else if (b1 & 0x80002) {
            ud = p->events_off;
            if (ud < CitySettings_OptionNum[p->page][p->cursor] - 1) {
                old = ud;
                p->events_off = ud + 1;
                changed = 1;
                newv = p->events_off;
            }
        }
        break;
    case -1:
        break;
    }
    if (changed) {
        lbaudio_PlayCursorSFX();
        fn_Settings_DeselectSelruleContents(p->page, p->cursor, (s8)old + 1);
        upd(p->page, p->cursor, newv);
        CitySettings_UpdateCursor(p->page, p->cursor);
    }
}

void CitySettings_LoadValues(void) {
    GmGlobalBlockBC* sub = &((GmGlobal*)gmGetGlobalP())->city_menu;
    GmGlobal* g = (void*)gmGetGlobalP();
    s32 mask = 0;
    s32 i;
    s32 n;

    sub->timer_minutes = g->city.timer / 60;
    if (g->city.game_tempo == 2) {
        sub->game_tempo = 1;
    } else {
        sub->game_tempo = 0;
    }
    for (i = 0; i < 0x18; i++) {
        if (gmIsStadiumOpen(i)) {
            mask |= 1 << (gmGetStadiumGroup(i) + 1);
        }
    }
    sub->stadium_groups[0] = -1;
    sub->stadium_groups[1] = -1;
    sub->stadium_groups[2] = -1;
    sub->stadium_groups[3] = -1;
    sub->stadium_groups[4] = -1;
    sub->stadium_groups[5] = -1;
    sub->stadium_groups[6] = -1;
    sub->stadium_groups[7] = -1;
    sub->stadium_groups[8] = -1;
    sub->stadium_index = 0;
    sub->stadium_groups[0] = 0;
    n = 1;
    for (i = 1; i < 9; i++) {
        if (mask & (1 << i)) {
            sub->stadium_groups[n] = i;
            if (g->city.menu_stadium_sel == i) {
                sub->stadium_index = n;
            }
            n++;
        }
    }
    sub->stadium_num = n;
    if (g->city.events_enable) {
        sub->events_off = 0;
    } else {
        sub->events_off = 1;
    }
}

void CitySettings_InitSelectData(void) {
    GmGlobalBlockBC* sub = &((GmGlobal*)gmGetGlobalP())->city_menu;
    (void*)gmGetGlobalP();
    memset(sub, 0, 0x18);
    CitySettings_LoadValues();
    sub->loading_leave = 0;
}

void CitySettings_ClearLoadingLeave(void) {
    GmGlobal* g = (void*)gmGetGlobalP();
    g->city_menu.loading_leave = 0;
}

static inline s8 getEventsOff(GmGlobalBlockBC* sub) { return sub->events_off; }
static inline s8 getGameTempo(GmGlobalBlockBC* sub) { return sub->game_tempo; }
static inline void inl2(s8 b, s8 a) {
    GmGlobalBlockBC* sub = &((GmGlobal*)gmGetGlobalP())->city_menu;

    switch (CitySettings_ItemKind[b][a]) {
    case 11:
        fn_Settings_SelectSelruleFrame(b, a);
        fn_Settings_SelectSelruleNum();
        fn_Settings_SetSelruleCursorPos(b, a, 0);
        mnShowCursor();
        fn_Settings_SetSelruleCursorFrame(0);
        CitySettings_SetDescription(b, a, 0);
        break;
    case 5: {
        s32 m;
        s8 t;
        t = getGameTempo(sub);
        fn_Settings_SelectSelruleFrame(b, a);
        fn_Settings_SelectSelruleContents(b, a, t + 1);
        fn_Settings_HideSelruleContents(b, a, 0);
        for (m = 0; m < CitySettings_OptionNum[b][a]; m++) {
            mnShowOption(b, a, m + 1);
        }
        fn_Settings_SetSelruleCursorPos(b, a, t);
        mnShowCursor();
        fn_Settings_SetSelruleCursorFrame(0);
        CitySettings_SetDescription(b, a, t);
        break;
    }
    case 12:
        fn_Settings_SelectSelruleFrame(b, a);
        CitySettings_SelectSelruleStadium();
        fn_Settings_SetSelruleCursorPos(b, a, 0);
        mnShowCursor();
        fn_Settings_SetSelruleCursorFrame(1);
        if (sub->stadium_groups[sub->stadium_index] == 0) {
            CitySettings_SetDescription(b, a, 0);
        } else {
            CitySettings_SetDescription(b, a, 1);
        }
        break;
    case 13: {
        s32 m2;
        s8 t2;
        t2 = getEventsOff(sub);
        fn_Settings_SelectSelruleFrame(b, a);
        fn_Settings_SelectSelruleContents(b, a, t2 + 1);
        fn_Settings_HideSelruleContents(b, a, 0);
        for (m2 = 0; m2 < CitySettings_OptionNum[b][a]; m2++) {
            mnShowOption(b, a, m2 + 1);
        }
        fn_Settings_SetSelruleCursorPos(b, a, t2);
        mnShowCursor();
        fn_Settings_SetSelruleCursorFrame(0);
        CitySettings_SetDescription(b, a, t2);
        break;
    }
    case -1:
        break;
    }
}

static inline void inl1(s8 k, s8 j, s8** pp) {
    GmGlobalBlockBC* sub = &((GmGlobal*)gmGetGlobalP())->city_menu;
    s32 m;

    switch (CitySettings_ItemKind[k][j]) {
    case 11:
        fn_Settings_CreateSelruleNum(k, j, sub->timer_minutes, 1);
        break;
    case 5:
        (*pp) = CitySettings_OptionLabel[k][j];
        fn_Settings_CreateSelruleContents(k, j, 0, (*pp)[sub->game_tempo]);
        for (m = 0; m < CitySettings_OptionNum[k][j]; (*pp)++, m++) {
            if (*(*pp) != -1) {
                fn_Settings_CreateSelruleContents(k, j, m + 1, *(*pp));
                fn_Settings_HideSelruleContents(k, j, m + 1);
            }
        }
        break;
    case 12:
        CitySettings_CreateSelruleStadium(k, j, sub->stadium_groups[sub->stadium_index]);
        break;
    case 13: {
        s32 m;
        (*pp) = CitySettings_OptionLabel[k][j];
        fn_Settings_CreateSelruleContents(k, j, 0, (*pp)[sub->events_off]);
        for (m = 0; m < CitySettings_OptionNum[k][j]; (*pp)++, m++) {
            if (*(*pp) != -1) {
                fn_Settings_CreateSelruleContents(k, j, m + 1, *(*pp));
                fn_Settings_HideSelruleContents(k, j, m + 1);
            }
        }
        break;
    }
    case -1:
        break;
    }
}

void CitySettings_MinorLoad(void) {
    GmGlobal* g = (GmGlobal*)gmGetGlobalP();
    s32 k;
    s32 j;
    s8* p;

    CitySettings_LoadValues();
    g->city_menu.page = 0;
    g->city_menu.cursor = 0;
    g->city_menu.wait = 0;
    g->city_menu.pending = -1;
    g->city_menu.delay = 0;
    mnInitSelruleCt();
    mnCreateSelrule();
    mnInitSelruleSis();
    for (k = 0; k < 1; k++) {
        fn_Settings_CreateSelruleFpos(k, CitySettings_ItemNum[k]);
    }
    for (k = 0; k < 1; k++) {
        for (j = 0; j < CitySettings_ItemNum[k]; j++) {
            s8 v;
            (void*)gmGetGlobalP();
            v = CitySettings_ItemKind[(s8)k][(s8)j];
            switch (v) {
            case 16:
                fn_Settings_CreateSelruleFrame2(k, j);
                break;
            case -1:
                break;
            default:
                mnCreateSelruleItem(k, j, CitySettings_OptionNum[(s8)k][(s8)j], v);
                break;
            }
            inl1(k, j, &p);
        }
    }
    fn_Settings_CreateSelruleCursor(g->city_menu.page, g->city_menu.cursor, 0, 0);
    inl2(g->city_menu.page, g->city_menu.cursor);
    CitySettings_UpdateCursor(g->city_menu.page, g->city_menu.cursor);
    fn_mnHideSelruleDescription();
    g->city_menu.loading_leave = 0;
}

void CitySettings_MinorExit(void) {
    GmGlobal* g;
    GmGlobalBlockBC* sub;

    mnExitSelrule();
    g = gmGetGlobalP();
    sub = &gmGetGlobalP()->city_menu;
    g->city.timer = sub->timer_minutes * 60;
    if (sub->game_tempo == 1) {
        g->city.game_tempo = 2;
    } else {
        g->city.game_tempo = 1;
    }
    g->city.menu_stadium_sel = sub->stadium_groups[sub->stadium_index];
    if (!sub->events_off) {
        g->city.events_enable = 1;
    } else {
        g->city.events_enable = 0;
    }
}

void CitySettings_MinorThink(void) {
    CitySettings_Think();
}
