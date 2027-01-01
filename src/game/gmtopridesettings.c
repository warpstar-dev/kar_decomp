#include "types.h"
#include "msl/string.h"
#include "sysdolphin/baselib/controller.h"
#include "game/mnlib.h"
#include "game/gmglobal.h"
#include "game/lbaudio.h"
#include "game/gmclearchecker.h"
#include "game/gmmain.h"
#include "game/gmscene.h"

typedef struct MenuOpt {
    s8 label; /* the frame of the menu label shown for the choice, -1 none */
    s8 description; /* the TopRideSettings_DescriptionID row shown while it is picked */
    s8 value; /* the setting value the choice stands for (stored into the top_ride_menu bitfields) */
} MenuOpt;

static s8 var_kind_tbl[2][5] = { { 1, 7, 3, 8, 16 }, { 5, 6, 9, 10, 14 } };
static s8 var_choice_num_tbl[2][5] = { { 1, 4, 3, 2, -1 }, { 2, 3, 3, 3, 3 } };
static MenuOpt TopRideSettings_ChoiceTable[25] = {{0x02,-1,0}, {0x04,0x02,0}, {0x0B,0x03,1}, {0x07,0x04,2}, {0x0C,0x05,3}, {0x13,0x06,0}, {0x05,0x07,1}, {0x06,0x08,2}, {0x07,0x09,0}, {0x0E,0x0A,1}, {-1,0x0B,0}, {0x07,0x0C,0}, {0x08,0x0D,1}, {0x03,0x0E,0}, {0x04,0x0F,1}, {0x0A,0x10,2}, {0x07,0x11,0}, {0x0F,0x12,1}, {0x10,0x13,2}, {0x04,0x14,0}, {0x07,0x15,1}, {0x0C,0x16,2}, {0x07,0x17,0}, {0x11,0x18,1}, {0x12,0x19,2}};
static s8 var_choice_tbl[2][5][4] = {
    { { 0, -1, -1, -1 }, { 1, 2, 3, 4 }, { 5, 6, 7, -1 }, { 8, 9, -1, -1 }, { 10, -1, -1, -1 } },
    { { 11, 12, -1, -1 }, { 13, 14, 15, -1 }, { 16, 17, 18, -1 }, { 19, 20, 21, -1 }, { 22, 23, 24, -1 } }
};
static s8 var_unlock_tbl[2][5][4] = {
    { { -1, -1, -1, -1 }, { -1, -1, -1, -1 }, { -1, -1, -1, -1 }, { -1, -1, -1, -1 }, { -1, -1, -1, -1 } },
    { { -1, -1, -1, -1 }, { -1, -1, -1, -1 }, { -1, 0x05, 0x06, -1 }, { 0x07, -1, 0x07, -1 }, { -1, 0x0C, 0x0B, -1 } }
};
s8 TopRideSettings_ItemNum[8] = { 5, 5 };

static void TopRideSettings_UpdateCursor(s8 a, s8 b) {
    GmGlobalBlock6E* p = &gmGetGlobalP()->top_ride_menu;
    switch (p->option_kind[a][b]) {
    case -1:
        break;
    case 1:
        fn_Settings_ShowSelruleCursorPrimary();
        fn_Settings_ShowSelruleCursorSecondary();
        break;
    case 3:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 14:
        if (p->choice == 0) {
            fn_Settings_HideSelruleCursorPrimary();
            fn_Settings_ShowSelruleCursorSecondary();
        } else if (p->choice == p->choice_num[p->page][p->cursor[p->page]] - 1) {
            fn_Settings_ShowSelruleCursorPrimary();
            fn_Settings_HideSelruleCursorSecondary();
        } else {
            fn_Settings_ShowSelruleCursorPrimary();
            fn_Settings_ShowSelruleCursorSecondary();
        }
        break;
    case 16:
        break;
    }
}

static inline GmGlobalBlock6E* getPAF(void) {
    return &((GmGlobal*)gmGetGlobalP())->top_ride_menu;
}

static inline GmGlobalBlock6E* getTopRideMenu(GmGlobal* g)
{
    return &g->top_ride_menu;
}

static inline s8 getIdxAF(s8 a, s8 b, s8 i) {
    GmGlobal* g = gmGetGlobalP();
    return getTopRideMenu(g)->choices[a][b][i];
}

static inline void chooseAF(s8 a, s8 b, s8 want) {
    GmGlobalBlock6E* g = getPAF();
    int i;
    s8 found;

    fn_Settings_SelectSelruleFrame(a, b);
    found = 0;
    for (i = 0; i < g->choice_num[a][b]; i++) {
        if (want == TopRideSettings_ChoiceTable[getIdxAF(a, b, i)].value) {
            found = i;
            break;
        }
    }
    fn_Settings_SelectSelruleContents(a, b, found + 1);
    fn_Settings_HideSelruleContents(a, b, 0);
    for (i = 0; i < g->choice_num[a][b]; i++) {
        mnShowOption(a, b, i + 1);
    }
    fn_Settings_SetSelruleCursorPos(a, b, found);
    mnShowCursor();
    TopRideSettings_SetDescription(TopRideSettings_ChoiceTable[getIdxAF(a, b, found)].description);
    g->choice = found;
}

void TopRideSettings_SelectItem(s8 a, s8 b) {
    GmGlobalBlock6E* g = getPAF();
    switch (g->option_kind[a][b]) {
    case -1:
        break;
    case 1:
        fn_Settings_SelectSelruleFrame(a, b);
        fn_Settings_SelectSelruleNum();
        fn_Settings_SetSelruleCursorPos(a, b, 0);
        mnShowCursor();
        if (g->laps == 0) {
            TopRideSettings_SetDescription(1);
        } else {
            TopRideSettings_SetDescription(0);
        }
        g->choice = 0;
        break;
    case 7:
        chooseAF(a, b, g->item_amount);
        g->item_amount = TopRideSettings_ChoiceTable[getIdxAF(a, b, g->choice)].value;
        break;
    case 3:
        chooseAF(a, b, g->boost_mode);
        g->boost_mode = TopRideSettings_ChoiceTable[getIdxAF(a, b, g->choice)].value;
        break;
    case 8:
        chooseAF(a, b, g->camera_kind);
        g->camera_kind = TopRideSettings_ChoiceTable[getIdxAF(a, b, g->choice)].value;
        break;
    case 16:
        fn_Settings_SelectSelruleFrame2(a);
        TopRideSettings_SetDescription(11);
        g->choice = 0;
        break;
    case 5:
        chooseAF(a, b, g->game_tempo);
        g->game_tempo = TopRideSettings_ChoiceTable[getIdxAF(a, b, g->choice)].value;
        break;
    case 6:
        chooseAF(a, b, g->course_select);
        g->course_select = TopRideSettings_ChoiceTable[getIdxAF(a, b, g->choice)].value;
        break;
    case 9:
        chooseAF(a, b, g->camera_angle);
        g->camera_angle = TopRideSettings_ChoiceTable[getIdxAF(a, b, g->choice)].value;
        break;
    case 10:
        chooseAF(a, b, g->yakumono);
        g->yakumono = TopRideSettings_ChoiceTable[getIdxAF(a, b, g->choice)].value;
        break;
    case 14:
        chooseAF(a, b, g->item_kind);
        g->item_kind = TopRideSettings_ChoiceTable[getIdxAF(a, b, g->choice)].value;
        break;
    }
}

static inline void setupBC(s8 p, s8 q, s8 val)
{
    GmGlobal* g = gmGetGlobalP();
    GmGlobalBlock6E* m = getTopRideMenu(g);
    s32 i;
    s8 sel = 0;

    for (i = 0; i < m->choice_num[p][q]; i++) {
        if (val == TopRideSettings_ChoiceTable[getIdxAF(p, q, i)].value) {
            sel = i;
            break;
        }
    }
    fn_Settings_DeselectSelruleFrame(p, q);
    fn_Settings_DeselectSelruleContents(p, q, sel + 1);
    fn_Settings_SetSelruleContentsLabel(p, q, 0, TopRideSettings_ChoiceTable[getIdxAF(p, q, sel)].label);
    mnShowOption(p, q, 0);
    for (i = 0; i < m->choice_num[p][q]; i++) {
        fn_Settings_HideSelruleContents(p, q, i + 1);
    }
    mnHideCursor();
}

void TopRideSettings_DeselectItem(s8 p, s8 q)
{
    GmGlobalBlock6E* s = getPAF();

    switch (s->option_kind[p][q]) {
    case 1:
        fn_Settings_DeselectSelruleFrame(p, q);
        fn_Settings_DeselectSelruleNum();
        mnHideCursor();
        break;
    case 7:
        setupBC(p, q, s->item_amount);
        break;
    case 3:
        setupBC(p, q, s->boost_mode);
        break;
    case 8:
        setupBC(p, q, s->camera_kind);
        break;
    case 16:
        fn_Settings_DeselectSelruleFrame2(s->page);
        mnHideCursor();
        break;
    case 5:
        setupBC(p, q, s->game_tempo);
        break;
    case 6:
        setupBC(p, q, s->course_select);
        break;
    case 9:
        setupBC(p, q, s->camera_angle);
        break;
    case 10:
        setupBC(p, q, s->yakumono);
        break;
    case 14:
        setupBC(p, q, s->item_kind);
        break;
    }
}

static inline s8 getKindMU(s8 p, s8 q, s8 i)
{
    GmGlobal* g = ((GmGlobal*)gmGetGlobalP());
    return g->top_ride_menu.choices[p][q][i];
}

static inline void setColMU(s8 p, s8 q, s8 c, s8 v)
{
    fn_Settings_SelectSelruleContents(p, q, c + 1);
    fn_Settings_SetSelruleCursorPos(p, q, c);
    TopRideSettings_SetDescription(v);
}

static inline void storeValMU(GmGlobalBlock6E* s, s8 p, s8 q, s32 val)
{
        switch (s->option_kind[p][q]) {
        case 7:
            s->item_amount = val;
            break;
        case 3:
            s->boost_mode = val;
            break;
        case 8:
            s->camera_kind = val;
            break;
        case 5:
            s->game_tempo = val;
            break;
        case 6:
            s->course_select = val;
            break;
        case 9:
            s->camera_angle = val;
            break;
        case 10:
            s->yakumono = val;
            break;
        case 14:
            s->item_kind = val;
            break;
        case -1:
        case 16:
            break;
        }
}

void TopRideSettings_Think(void)
{
    GmGlobal* g = ((GmGlobal*)gmGetGlobalP());
    GmGlobalBlock6E* s = getTopRideMenu(g);
    u64 btn1;
    u64 btn2;
    u64 btn3;
    s32 changed;
    s32 col;
    s32 q;
    s16 v;
    s32 nv;

    if ((s32)g->top_ride_menu.loading_leave == 1) {
        if (gmIsBeforeMinorFrame(0x1E) == 1) {
            return;
        }
    } else if (gmIsBeforeMinorFrame(5) == 1) {
        return;
    }

    if (gmGetMinorExitTimer() != 0xFFFFFFFF) {
        if (gmTickMinorExitTimer() == 1) {
            gmStoreDirection(0x100);
            gmExitMinor();
        }
        return;
    }

    if (s->wait > 0) {
        s->wait--;
        return;
    }

    btn1 = Pad_GetDown(0x14);
    btn2 = Pad_GetRepeat(0x14);
    btn3 = Pad_GetRapidHeld(0x14);

    if (btn1 & 0x1160) {
        lbaudio_PlayKetteiSFX();
        if ((s32)(u8)s->option_kind[s->page][s->cursor[s->page]] == 16) {
            s->wait = 5;
            TopRideSettings_DeselectItem(s->page, s->cursor[s->page]);
            s->page = 1;
            TopRideSettings_SelectItem(s->page, s->cursor[s->page]);
            TopRideSettings_UpdateCursor(s->page, s->cursor[s->page]);
            mnSelruleGoToSecondPage();
            s->pending = -1;
            s->delay = 0;
        } else {
            gmStoreDirectionPort(0);
            gmStoreDirection(0x100);
            gmExitMinor();
        }
        return;
    }

    if (btn1 & 0x200) {
        lbaudio_PlayCancelSFX();
        if (s->page != 0) {
            s->wait = 5;
            TopRideSettings_DeselectItem(s->page, s->cursor[s->page]);
            s->page = 0;
            TopRideSettings_SelectItem(s->page, s->cursor[s->page]);
            TopRideSettings_UpdateCursor(s->page, s->cursor[s->page]);
            mnSelruleGoToFirstPage();
            s->pending = -1;
            s->delay = 0;
        } else {
            gmStoreDirectionPort(0);
            gmStoreDirection(0x100);
            gmExitMinor();
        }
        return;
    }

    if (btn1 & 0x10) {
        lbaudio_PlayKetteiSFX();
        if (s->page == 0) {
            s->wait = 5;
            TopRideSettings_DeselectItem(s->page, s->cursor[s->page]);
            s->page = 1;
            TopRideSettings_SelectItem(s->page, s->cursor[s->page]);
            TopRideSettings_UpdateCursor(s->page, s->cursor[s->page]);
            mnSelruleGoToSecondPage();
            s->pending = -1;
            s->delay = 0;
        } else {
            gmStoreDirectionPort(0);
            gmStoreDirection(0x100);
            gmExitMinor();
        }
    }

    q = s->cursor[s->page];
    if (btn2 & 0x10008) {
        if (s->cursor[s->page] > 0) {
            s->cursor[s->page]--;
        }
    } else if (btn2 & 0x20004) {
        if (q < s->option_num[s->page] - 1) {
            s->cursor[s->page]++;
        }
    }

    if (q != s->cursor[s->page]) {
        lbaudio_PlayCursorSFX();
        TopRideSettings_DeselectItem(s->page, q);
        TopRideSettings_SelectItem(s->page, s->cursor[s->page]);
        TopRideSettings_UpdateCursor(s->page, s->cursor[s->page]);
        s->pending = -1;
        s->delay = 0;
        return;
    }

    col = s->choice;
    changed = 0;
    switch (s->option_kind[s->page][s->cursor[s->page]]) {
    case 1:
        if (s->delay > 0) {
            if (--s->delay > 0) {
                return;
            }
            s->laps = s->pending;
            lbaudio_PlayCursorSFX();
            fn_Settings_SetSelruleNumValue(s->laps, 0);
            if (s->laps == 0) {
                TopRideSettings_SetDescription(1);
            } else {
                TopRideSettings_SetDescription(0);
            }
            TopRideSettings_UpdateCursor(s->page, s->cursor[s->page]);
            s->delay = 0;
            s->pending = -1;
            return;
        }
        v = s->laps;
        nv = v;
        if (btn3 & 0x40001) {
            nv = v - 1;
            if ((s16)nv < 0) {
                nv = 99;
                changed = 1;
            }
        } else if (btn3 & 0x80002) {
            nv = v + 1;
            if ((s16)nv > 99) {
                nv = 0;
                changed = 1;
            }
        }
        if ((s16)nv != v) {
            if (changed) {
                s->pending = nv;
                s->delay = 8;
                return;
            }
            s->laps = nv;
            lbaudio_PlayCursorSFX();
            fn_Settings_SetSelruleNumValue(s->laps, 0);
            if (s->laps == 0) {
                TopRideSettings_SetDescription(1);
            } else {
                TopRideSettings_SetDescription(0);
            }
            TopRideSettings_UpdateCursor(s->page, s->cursor[s->page]);
            return;
        }
        break;
    case 3:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 14:
        if (btn2 & 0x40001) {
            if (s->choice > 0) {
                changed = 1;
                s->choice--;
            }
        } else if (btn2 & 0x80002) {
            if (s->choice < s->choice_num[s->page][s->cursor[s->page]] - 1) {
                changed = 1;
                s->choice++;
            }
        }
        break;
    case 16:
        if (btn2 & 0x80002) {
            lbaudio_PlayKetteiSFX();
            s->wait = 5;
            TopRideSettings_DeselectItem(s->page, s->cursor[s->page]);
            s->page = 1;
            s->cursor[s->page] = 0;
            TopRideSettings_SelectItem(s->page, s->cursor[s->page]);
            TopRideSettings_UpdateCursor(s->page, s->cursor[s->page]);
            mnSelruleGoToSecondPage();
            return;
        }
        break;
    case -1:
        break;
    }

    if (changed) {
        lbaudio_PlayCursorSFX();
        fn_Settings_DeselectSelruleContents(s->page, s->cursor[s->page], col + 1);
        setColMU(s->page, s->cursor[s->page], s->choice,
               TopRideSettings_ChoiceTable[getKindMU(s->page, s->cursor[s->page], s->choice)].description);
        TopRideSettings_UpdateCursor(s->page, s->cursor[s->page]);
        storeValMU(s, s->page, s->cursor[s->page], TopRideSettings_ChoiceTable[getKindMU(s->page, s->cursor[s->page], s->choice)].value);
    }
}

void TopRideSettings_LoadValues(void) {
    GmGlobal* g = ((GmGlobal*)gmGetGlobalP());
    g->top_ride_menu.laps = gmGetTopRideLaps();
    switch (gmGetTopRideItemAmount()) {
    case 0: g->top_ride_menu.item_amount = 2; break;
    case 1: g->top_ride_menu.item_amount = 3; break;
    case 3: g->top_ride_menu.item_amount = 0; break;
    case 2: g->top_ride_menu.item_amount = 1; break;
    }
    switch (gmGetTopRideBoostMode()) {
    case 0: g->top_ride_menu.boost_mode = 0; break;
    case 1: g->top_ride_menu.boost_mode = 1; break;
    case 2: g->top_ride_menu.boost_mode = 2; break;
    }
    if (gmGetTopRideCameraKind() == 1) {
        g->top_ride_menu.camera_kind = 1;
    } else {
        g->top_ride_menu.camera_kind = 0;
    }
    if (gmGetTopRideGameTempo() == 2) {
        g->top_ride_menu.game_tempo = 1;
    } else {
        g->top_ride_menu.game_tempo = 0;
    }
    switch (gmGetTopRideCourseSelect()) {
    case 0: g->top_ride_menu.course_select = 0; break;
    case 1: g->top_ride_menu.course_select = 1; break;
    case 2: g->top_ride_menu.course_select = 2; break;
    }
    switch (gmGetTopRideCameraAngle()) {
    case 0: g->top_ride_menu.camera_angle = 0; break;
    case 1: g->top_ride_menu.camera_angle = 1; break;
    case 2: g->top_ride_menu.camera_angle = 2; break;
    }
    switch (gmGetTopRideYakumono()) {
    case 0: g->top_ride_menu.yakumono = 0; break;
    case 1: g->top_ride_menu.yakumono = 1; break;
    case 2: g->top_ride_menu.yakumono = 2; break;
    }
    switch (gmGetTopRideItemKind()) {
    case 0: g->top_ride_menu.item_kind = 0; break;
    case 1: g->top_ride_menu.item_kind = 2; break;
    case 2: g->top_ride_menu.item_kind = 1; break;
    }
}

void TopRideSettings_StoreValues(void) {
    GmGlobal* g = ((GmGlobal*)gmGetGlobalP());
    gmSetTopRideLaps(g->top_ride_menu.laps);
    switch (g->top_ride_menu.item_amount) {
    case 2: gmSetTopRideItemAmount(0); break;
    case 3: gmSetTopRideItemAmount(1); break;
    case 0: gmSetTopRideItemAmount(3); break;
    case 1: gmSetTopRideItemAmount(2); break;
    }
    switch (g->top_ride_menu.boost_mode) {
    case 0: gmSetTopRideBoostMode(0); break;
    case 1: gmSetTopRideBoostMode(1); break;
    case 2: gmSetTopRideBoostMode(2); break;
    }
    if (g->top_ride_menu.camera_kind == 1) {
        gmSetTopRideCameraKind(1);
    } else {
        gmSetTopRideCameraKind(0);
    }
    if (g->top_ride_menu.game_tempo == 1) {
        gmSetTopRideGameTempo(2);
    } else {
        gmSetTopRideGameTempo(1);
    }
    switch (g->top_ride_menu.course_select) {
    case 0: gmSetTopRideCourseSelect(0); break;
    case 1: gmSetTopRideCourseSelect(1); break;
    case 2: gmSetTopRideCourseSelect(2); break;
    }
    switch (g->top_ride_menu.camera_angle) {
    case 0: gmSetTopRideCameraAngle(0); break;
    case 1: gmSetTopRideCameraAngle(1); break;
    case 2: gmSetTopRideCameraAngle(2); break;
    }
    switch (g->top_ride_menu.yakumono) {
    case 0: gmSetTopRideYakumono(0); break;
    case 1: gmSetTopRideYakumono(1); break;
    case 2: gmSetTopRideYakumono(2); break;
    }
    switch (g->top_ride_menu.item_kind) {
    case 0: gmSetTopRideItemKind(0); break;
    case 2: gmSetTopRideItemKind(1); break;
    case 1: gmSetTopRideItemKind(2); break;
    }
}

void TopRideSettings_InitSelectData(void) {
    GmGlobalBlock6E* p = &gmGetGlobalP()->top_ride_menu;
    memset(p, 0, sizeof(GmGlobalBlock6E));
    TopRideSettings_LoadValues();
    p->loading_leave = 0;
}

void TopRideSettings_ClearLoadingLeave(void) {
    GmGlobal* g = gmGetGlobalP();
    g->top_ride_menu.loading_leave = 0;
}

void TopRideSettings_InitOptions(void) {
    GmGlobalBlock6E* d = gmGetTopRideMenu();
    s8 i;
    s8 j;
    s8 k;
    s32 n;
    s32 m;
    BOOL found;

    if (DbLevel >= 3 &&
        (HSD_PadCopyStatus[0].button & 0x28) == 0x28)
    {
        for (i = 0; i < 2; i++) {
            n = 0;
            for (j = 0; j < TopRideSettings_ItemNum[i]; j++) {
                d->option_kind[i][j] = var_kind_tbl[i][j];
                d->choice_num[i][j] = var_choice_num_tbl[i][j];
                d->choices[i][j][0] = var_choice_tbl[i][j][0];
                d->choices[i][j][1] = var_choice_tbl[i][j][1];
                d->choices[i][j][2] = var_choice_tbl[i][j][2];
                d->choices[i][j][3] = var_choice_tbl[i][j][3];
                n++;
            }
            d->option_num[i] = n;
        }
        return;
    }

    for (i = 0; i < 2; i++) {
        for (j = 0; j < TopRideSettings_ItemNum[i]; j++) {
            d->choices[i][j][0] = -1;
            d->choices[i][j][1] = -1;
            d->choices[i][j][2] = -1;
            d->choices[i][j][3] = -1;
            d->choice_num[i][j] = -1;
            d->option_kind[i][j] = -1;
        }
        d->option_num[i] = -1;
    }

    {
    for (i = 0; i < 2; i++) {
        n = 0;
        for (j = 0; j < TopRideSettings_ItemNum[i]; j++) {
            switch (var_kind_tbl[i][j]) {
            case 1:
            case 3:
            case 5:
            case 6:
            case 7:
            case 8:
            case 16:
                d->option_kind[i][n] = var_kind_tbl[i][j];
                d->choice_num[i][n] = var_choice_num_tbl[i][j];
                d->choices[i][n][0] = var_choice_tbl[i][j][0];
                d->choices[i][n][1] = var_choice_tbl[i][j][1];
                d->choices[i][n][2] = var_choice_tbl[i][j][2];
                d->choices[i][n][3] = var_choice_tbl[i][j][3];
                n++;
                break;
            case 9:
            case 10:
            case 14:
                found = FALSE;
                for (k = 0; k < 4; k++) {
                    if (var_unlock_tbl[i][j][k] != -1 && ClearChecker_CheckUnlocked(1, var_unlock_tbl[i][j][k])) {
                        found = TRUE;
                    }
                }
                if (found) {
                    d->option_kind[i][n] = var_kind_tbl[i][j];
                    m = 0;
                    for (k = 0; k < 4; k++) {
                        if (var_unlock_tbl[i][j][k] == -1) {
                            if (var_choice_tbl[i][j][k] != -1) {
                                d->choices[i][n][m++] = var_choice_tbl[i][j][k];
                            }
                        } else if (ClearChecker_CheckUnlocked(1, var_unlock_tbl[i][j][k])) {
                            d->choices[i][n][m++] = var_choice_tbl[i][j][k];
                        }
                    }
                    d->choice_num[i][n] = m;
                    n++;
                }
                break;
            }
        }
        d->option_num[i] = n;
    }
    }
}

static inline s8 doOptJ2(s8 i, s8 j, s32 cur) {
    s32 k;
    s8 sel;
    GmGlobalBlock6E* d = getPAF();

    sel = 0;

    for (k = 0; k < d->choice_num[i][j]; k++) {
        if (cur == TopRideSettings_ChoiceTable[getIdxAF(i, j, k)].value) {
            sel = k;
            break;
        }
    }
    fn_Settings_CreateSelruleContents(i, j, 0, TopRideSettings_ChoiceTable[getIdxAF(i, j, sel)].label);
    for (k = 0; k < d->choice_num[i][j]; k++) {
        if (d->choices[i][j][k] != -1) {
            fn_Settings_CreateSelruleContents(i, j, k + 1, TopRideSettings_ChoiceTable[getIdxAF(i, j, k)].label);
            fn_Settings_HideSelruleContents(i, j, k + 1);
        }
    }
    return TopRideSettings_ChoiceTable[getIdxAF(i, j, sel)].value;
}

static inline GmGlobalBlock6E* idDJ2(GmGlobalBlock6E* d) { return d; }

void TopRideSettings_CreateItemContents(s8 i, s8 j) {
    GmGlobalBlock6E* d = idDJ2(&((GmGlobal*)gmGetGlobalP())->top_ride_menu);

    switch (d->option_kind[i][j]) {
    case -1:
        break;
    case 1:
        fn_Settings_CreateSelruleNum(i, j, d->laps, 0);
        break;
    case 7:
        d->item_amount = doOptJ2(i, j, d->item_amount);
        break;
    case 3:
        d->boost_mode = doOptJ2(i, j, d->boost_mode);
        break;
    case 8:
        d->camera_kind = doOptJ2(i, j, d->camera_kind);
        break;
    case 5:
        d->game_tempo = doOptJ2(i, j, d->game_tempo);
        break;
    case 6:
        d->course_select = doOptJ2(i, j, d->course_select);
        break;
    case 9:
        d->camera_angle = doOptJ2(i, j, d->camera_angle);
        break;
    case 10:
        d->yakumono = doOptJ2(i, j, d->yakumono);
        break;
    case 14:
        d->item_kind = doOptJ2(i, j, d->item_kind);
        break;
    case 16:
        break;
    }
}

static inline void inl2J3(s8 i, s8 j) {
    GmGlobal* g = gmGetGlobalP();
    GmGlobalBlock6E* m = getTopRideMenu(g);
    s8 v = m->option_kind[i][j];
    switch (v) {
    case 16:
        fn_Settings_CreateSelruleFrame2(i, j);
        break;
    case -1:
        break;
    default:
        mnCreateSelruleItem(i, j, m->choice_num[i][j], v);
        break;
    }
}

void TopRideSettings_MinorLoad(void) {
    GmGlobalBlock6E* p;
    s32 i;
    s32 j;

    gmGetGlobalP();
    p = &gmGetGlobalP()->top_ride_menu;
    TopRideSettings_InitOptions();
    TopRideSettings_LoadValues();
    p->page = 0;
    p->cursor[0] = 0;
    p->cursor[1] = 0;
    p->choice = 0;
    p->wait = 0;
    p->pending = -1;
    p->delay = 0;
    mnInitTopRideSelrule();
    mnCreateSelrule();
    mnInitSelruleSis();
    for (i = 0; i < 2; i++) {
        fn_Settings_CreateSelruleFpos(i, p->option_num[i]);
    }
    for (i = 0; i < 2; i++) {
        for (j = 0; j < p->option_num[i]; j++) {
            inl2J3(i, j);
            TopRideSettings_CreateItemContents(i, j);
        }
    }
    fn_Settings_CreateSelruleCursor(p->page, p->cursor[p->page], 0, 0);
    TopRideSettings_SelectItem(p->page, p->cursor[p->page]);
    TopRideSettings_UpdateCursor(p->page, p->cursor[p->page]);
    fn_mnHideSelruleDescription();
    p->loading_leave = 0;
}

void TopRideSettings_MinorExit(void) {
    mnExitSelrule();
    TopRideSettings_StoreValues();
}

void TopRideSettings_MinorThink(void) {
    TopRideSettings_Think();
}
