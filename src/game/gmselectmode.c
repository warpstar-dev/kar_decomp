#include "types.h"
#include "msl/string.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/controller.h"
#include "game/lbaudio.h"
#include "game/gmglobal.h"
#include "game/lbdvd.h"
#include "game/mnlib.h"
#include "game/lbmemcard.h"
#include "game/lbkdcoll.h"
#include "game/lbnet.h"
#include "game/effect.h"
#include "game/cpdata.h"
#include "game/gmclearchecker.h"
#include "game/lbrumble.h"
#include "game/gmscene.h"

/* The main menu's three description tables (hoshi scene.h describes them as one ScMenuSelect `stc_menu_select` with the
 * members mode_button_desc / menu_desc / menu_option_desc; the code addresses them as three separate objects, so they stay
 * three arrays with hoshi's member names and field names). */

/* MainMenu_MenuOptionDesc[submenu][row]: one option row of a submenu (hoshi ScMenuSelect.menu_option_desc[].option[]). */
typedef struct MenuT3 {
    /* 0x0 */ s8 option_name_tex_idx;
    /* 0x1 */ s8 kind;            /* MainMenu_SetOptionNameFrame (hoshi: 0 = blinking, 1 = rounded) */
    /* 0x2 */ s8 description_idx; /* MainMenu_SelectOptionNoMark / MainMenu_SelectOption: mnSetDescription(MainMenu_DescriptionID[i]) */
    /* 0x3 */ s8 next;            /* the submenu the row opens, -1 = none (MainMenu_OptionsThink) */
} MenuT3;

/* MainMenu_ModeButtonDesc[main_cursor]: one main menu mode button (hoshi ScMenuSelect.mode_button_desc[]). */
struct {
    /* 0x0 */ s8 submenu;         /* the submenu the button opens (GmMainMenu.submenu), 0xFF = none (hoshi calls it
                                   * preview_jobj, which the use contradicts) */
    /* 0x1 */ s8 description_idx; /* MainMenu_UpdateModeMenu / MainMenu_SelectCursor: mnSetDescription(MainMenu_DescriptionID[i]) */
    /* 0x2 */ s8 menu_color_idx;  /* MainMenu_ModeInit / MainMenu_InitSubmenu: the background colour (mnSetBackgroundColor mnBackgroundColors[i]) */
} MainMenu_ModeButtonDesc[5] = {
    { 0, 0, 1 }, { 1, 1, 2 }, { 2, 2, 3 }, { 3, 3, 4 }, { -1, 4, 4 },
};
/* MainMenu_MenuDesc[submenu]: one submenu (hoshi ScMenuSelect.menu_desc[]). */
struct {
    /* 0x0 */ s8 menu_name_tex_idx; /* GmMainMenu.menu_name */
    /* 0x1 */ s8 option_num;        /* MainMenu_InitOptionVisibility's count, the cursor's wrap limit */
    /* 0x2 */ s8 parent;            /* the submenu B returns to (MainMenu_OptionsThink), 0xFF = the mode buttons */
} MainMenu_MenuDesc[9] = {
    { 0x0A, 5, -1 }, { 0x14, 5, -1 }, { 0x1E, 6, -1 }, { 0x28, 4, -1 }, { 0x32, 2, 0 },
    { 0x35, 2, 1 }, { 0x3C, 2, 0 }, { 0x3F, 2, 1 }, { 0x42, 2, 2 },
};
MenuT3 MainMenu_MenuOptionDesc[9][6] = {
    { { 0x0A, 0x00, 0x06, 0xFF }, { 0x0B, 0x00, 0x07, 0x04 }, { 0x0C, 0x01, 0x08, 0xFF }, { 0x0D, 0x01, 0x09, 0x06 }, { 0x0E, 0x01, 0x0A, 0xFF }, { 0x00, 0x00, 0x00, 0x00 } },
    { { 0x14, 0x00, 0x0B, 0xFF }, { 0x16, 0x00, 0x0C, 0x05 }, { 0x17, 0x01, 0x0D, 0xFF }, { 0x18, 0x01, 0x0E, 0x07 }, { 0x19, 0x01, 0x0F, 0xFF }, { 0x00, 0x00, 0x00, 0x00 } },
    { { 0x1E, 0x00, 0x10, 0xFF }, { 0x1F, 0x00, 0x11, 0xFF }, { 0x20, 0x00, 0x12, 0xFF }, { 0x21, 0x01, 0x13, 0xFF }, { 0x22, 0x01, 0x14, 0x08 }, { 0x23, 0x01, 0x15, 0xFF } },
    { { 0x28, 0x01, 0x16, 0xFF }, { 0x29, 0x01, 0x17, 0xFF }, { 0x2A, 0x01, 0x18, 0xFF }, { 0x2B, 0x01, 0x19, 0xFF }, { 0x00, 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00, 0x00 } },
    { { 0x32, 0x00, 0x1A, 0xFF }, { 0x33, 0x00, 0x1B, 0xFF }, { 0x00, 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00, 0x00 } },
    { { 0x35, 0x00, 0x1C, 0xFF }, { 0x36, 0x00, 0x1D, 0xFF }, { 0x00, 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00, 0x00 } },
    { { 0x3D, 0x01, 0x1F, 0xFF }, { 0x3C, 0x01, 0x1E, 0xFF }, { 0x00, 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00, 0x00 } },
    { { 0x40, 0x01, 0x21, 0xFF }, { 0x3F, 0x01, 0x20, 0xFF }, { 0x00, 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00, 0x00 } },
    { { 0x43, 0x01, 0x23, 0xFF }, { 0x42, 0x01, 0x22, 0xFF }, { 0x00, 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00, 0x00 } },
};
static s8 var_mainMenuSubmenuChoices[9][6][3] = {
    { { 0x00, 0x00, 0x01 }, { -0x1, -0x1, -0x1 }, { 0x01, 0x01, -0x1 }, { -0x1, -0x1, -0x1 }, { 0x01, 0x0F, -0x1 }, { 0x00, 0x00, 0x00 } },
    { { 0x00, 0x00, 0x02 }, { -0x1, -0x1, -0x1 }, { 0x01, 0x02, -0x1 }, { -0x1, -0x1, -0x1 }, { 0x01, 0x10, -0x1 }, { 0x00, 0x00, 0x00 } },
    { { 0x00, 0x00, 0x05 }, { 0x00, 0x01, 0x06 }, { 0x00, 0x02, 0x05 }, { 0x01, 0x03, -0x1 }, { -0x1, -0x1, -0x1 }, { 0x01, 0x11, -0x1 } },
    { { -0x1, -0x1, -0x1 }, { -0x1, -0x1, -0x1 }, { -0x1, -0x1, -0x1 }, { -0x1, -0x1, -0x1 }, { 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00 } },
    { { 0x00, 0x01, 0x01 }, { 0x00, 0x02, 0x01 }, { 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00 } },
    { { 0x00, 0x01, 0x02 }, { 0x00, 0x02, 0x02 }, { 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00 } },
    { { 0x01, 0x07, -0x1 }, { 0x01, 0x04, -0x1 }, { 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00 } },
    { { 0x01, 0x08, -0x1 }, { 0x01, 0x05, -0x1 }, { 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00 } },
    { { 0x01, 0x09, -0x1 }, { 0x01, 0x06, -0x1 }, { 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00 } },
};
static s8 var_soundTestSongs[64][5] = {
    { 0x3D, 0x38, 0x00, 0xFF, 0x00 },
    { 0x3C, 0x39, 0x00, 0xFF, 0x01 },
    { 0x3B, 0x3A, 0x00, 0xFF, 0x01 },
    { 0x1D, 0x3B, 0x01, 0x05, 0x01 },
    { 0x23, 0x3C, 0x01, 0x0A, 0x01 },
    { 0x14, 0x3D, 0x01, 0x07, 0x01 },
    { 0x16, 0x3E, 0x01, 0x08, 0x01 },
    { 0x18, 0x3F, 0x01, 0x06, 0x01 },
    { 0x1F, 0x40, 0x01, 0x09, 0x01 },
    { 0x1B, 0x41, 0x01, 0x0B, 0x01 },
    { 0x12, 0x42, 0x01, 0x0C, 0x01 },
    { 0x21, 0x43, 0x01, 0x0D, 0x01 },
    { 0x1E, 0x44, 0x01, 0x25, 0x01 },
    { 0x24, 0x45, 0x01, 0x2A, 0x01 },
    { 0x15, 0x46, 0x01, 0x27, 0x01 },
    { 0x17, 0x47, 0x01, 0x28, 0x01 },
    { 0x19, 0x48, 0x01, 0x26, 0x01 },
    { 0x20, 0x49, 0x01, 0x29, 0x01 },
    { 0x1C, 0x4A, 0x01, 0x2B, 0x01 },
    { 0x13, 0x4B, 0x01, 0x2C, 0x01 },
    { 0x22, 0x4C, 0x01, 0x2D, 0x01 },
    { 0x37, 0x4D, 0x00, 0xFF, 0x00 },
    { 0x38, 0x4E, 0x00, 0xFF, 0x00 },
    { 0x39, 0x4F, 0x00, 0xFF, 0x00 },
    { 0x1A, 0x50, 0x01, 0x0E, 0x01 },
    { 0x2B, 0x51, 0x01, 0x24, 0x01 },
    { 0x0C, 0x52, 0x02, 0x0D, 0x01 },
    { 0x03, 0x53, 0x02, 0x0E, 0x01 },
    { 0x0E, 0x54, 0x02, 0x0F, 0x01 },
    { 0x05, 0x55, 0x02, 0x10, 0x01 },
    { 0x08, 0x56, 0x02, 0x11, 0x01 },
    { 0x10, 0x57, 0x02, 0x12, 0x01 },
    { 0x0A, 0x58, 0x02, 0x13, 0x01 },
    { 0x0D, 0x59, 0x02, 0x1A, 0x01 },
    { 0x04, 0x5A, 0x02, 0x1F, 0x01 },
    { 0x0F, 0x5B, 0x02, 0x1B, 0x01 },
    { 0x06, 0x5C, 0x02, 0x1C, 0x01 },
    { 0x09, 0x5D, 0x02, 0x20, 0x01 },
    { 0x11, 0x5E, 0x02, 0x1D, 0x01 },
    { 0x0B, 0x5F, 0x02, 0x1E, 0x01 },
    { 0x07, 0x60, 0x02, 0x14, 0x01 },
    { 0x26, 0x61, 0x03, 0x05, 0x01 },
    { 0x27, 0x62, 0x03, 0x05, 0x01 },
    { 0x28, 0x63, 0x03, 0x19, 0x01 },
    { 0x32, 0x64, 0x03, 0x07, 0x01 },
    { 0x35, 0x65, 0x03, 0x08, 0x01 },
    { 0x31, 0x66, 0x03, 0x09, 0x01 },
    { 0x30, 0x67, 0x03, 0x0A, 0x01 },
    { 0x33, 0x68, 0x03, 0x0B, 0x01 },
    { 0x2E, 0x69, 0x03, 0x0C, 0x01 },
    { 0x36, 0x6A, 0x03, 0x0D, 0x01 },
    { 0x34, 0x6B, 0x03, 0x0E, 0x01 },
    { 0x2F, 0x6C, 0x03, 0x0F, 0x01 },
    { 0x2D, 0x6D, 0x03, 0x10, 0x01 },
    { 0x2A, 0x6E, 0x03, 0x06, 0x01 },
    { 0x3A, 0x6F, 0x00, 0xFF, 0x01 },
    { 0x25, 0x70, 0x00, 0xFF, 0x00 },
    { 0x3F, 0x71, 0x03, 0x11, 0x01 },
    { 0x40, 0x72, 0x03, 0x12, 0x01 },
    { 0x43, 0x73, 0x03, 0x13, 0x01 },
    { 0x41, 0x74, 0x03, 0x14, 0x01 },
    { 0x2C, 0x78, 0x03, 0x1A, 0x01 },
    { 0x3E, 0x76, 0x00, 0xFF, 0x00 },
    { 0x29, 0x77, 0x04, 0xFF, 0x00 },
};

static s8 MainMenu_MajorKindTable[8] = { 4, 5, 6, -1, -1 };
static s8 String__RandomOperatorCrap[8] = "*+,-./0";
static s8 MainMenu_OpmovSceneTable[8] = { 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x12, 0x13 };
static s8 String__1_7[8] = "1234567";
static s8 var_mainMenuSubTextIds[8] = "%&'";

static inline GmMainMenu* getMainMenu(void) { GmMainMenu* s = &gmGetGlobalP()->main_menu; return s; }

static inline void showSubmenu(void) {
    GmMainMenu* q = gmGetMainMenu();
    s8 sel = q->cursor[q->depth];
    int i;
    q->menu_name = MainMenu_MenuDesc[q->submenu].menu_name_tex_idx;
    q->option_name = MainMenu_MenuOptionDesc[q->submenu][sel].option_name_tex_idx;
    MainMenu_InitOptionVisibility(q->depth, MainMenu_MenuDesc[q->submenu].option_num);
    for (i = 0; i < 6; i++) {
        MainMenu_SetOptionNameFrame(q->depth, i, MainMenu_MenuOptionDesc[q->submenu][i].option_name_tex_idx, MainMenu_MenuOptionDesc[q->submenu][i].kind);
        MainMenu_DeselectOption(q->depth, i);
    }
    MainMenu_SelectOptionNoMark(q->depth, sel, MainMenu_MenuOptionDesc[q->submenu][sel].description_idx);
}

/* showSubmenu() for MainMenu_SelectModeThink (opt_propagation off): written out there, because with the
 * call the loop compiles to other registers */
static inline void showFirstSubmenu(void) {
    GmMainMenu* q = &gmGetGlobalP()->main_menu;
    s8 sel = q->cursor[q->depth];
    int k;
    int i;
    q->menu_name = MainMenu_MenuDesc[q->submenu].menu_name_tex_idx;
    q->option_name = MainMenu_MenuOptionDesc[q->submenu][sel].option_name_tex_idx;
    MainMenu_InitOptionVisibility(q->depth, MainMenu_MenuDesc[q->submenu].option_num);
    for (i = 0, k = 0; i < 6; k += 4, i++) {
        MainMenu_SetOptionNameFrame(q->depth, i, ((MenuT3*)((u8*)MainMenu_MenuOptionDesc[q->submenu] + k))->option_name_tex_idx, ((MenuT3*)((u8*)MainMenu_MenuOptionDesc[q->submenu] + k))->kind);
        MainMenu_DeselectOption(q->depth, i);
    }
    MainMenu_SelectOptionNoMark(q->depth, sel, MainMenu_MenuOptionDesc[q->submenu][sel].description_idx);
}

static void MainMenu_SelectModeThink(void) {
    GmMainMenu* p = getMainMenu();
    u64 down = Pad_GetDown(0x14);
    u64 rep = Pad_GetRepeat(0x14);
    s8 cur;
    s8 sel;
    Pad_GetRapidHeld(0x14);

    if (down & 0x1160) {
        if (p->main_cursor == 4) {
            if (p->broadband) {
                lbaudio_PlayKetteiSFX();
                gmStoreDirectionPort(0);
                gmStoreDirection(0x10);
                gmExitMinor();
                return;
            }
            lbaudio_PlayBeepSFX();
            return;
        }
        lbaudio_PlayKetteiSFX();
        p->depth = 0;
        p->submenu = MainMenu_ModeButtonDesc[p->main_cursor].submenu;
        sel = p->cursor[p->depth] = 0;
        showFirstSubmenu();
        MainMenu_ModeInit(p->menu_name, MainMenu_MenuOptionDesc[p->submenu][sel].option_name_tex_idx, MainMenu_ModeButtonDesc[p->main_cursor].menu_color_idx);
        p->page = 1;
        p->input_wait = 10;
        return;
    }
    if (down & 0x200) {
        lbaudio_PlayCancelSFX();
        lbaudio_StopBGM();
        gmStoreDirectionPort(0);
        gmStoreDirection(0x200);
        gmExitMinor();
        return;
    }
    cur = p->main_cursor;
    if (rep & 0x10008) {
        switch (p->main_cursor) {
        case 0: p->main_cursor = 2; break;
        case 1:
        case 2: p->main_cursor = cur - 1; break;
        case 3: p->main_cursor = 4; break;
        case 4: p->main_cursor = 3; break;
        }
    } else if (rep & 0x20004) {
        switch (p->main_cursor) {
        case 0:
        case 1: p->main_cursor = cur + 1; break;
        case 2: p->main_cursor = 0; break;
        case 3: p->main_cursor = 4; break;
        case 4: p->main_cursor = 3; break;
        }
    } else if (rep & 0x80002) {
        switch (p->main_cursor) {
        case 3:
        case 4: break;
        case 0:
        case 1: p->main_cursor = 3; break;
        case 2: p->main_cursor = 4; break;
        }
    } else if (rep & 0x40001) {
        switch (p->main_cursor) {
        case 3: p->main_cursor = 0; break;
        case 4: p->main_cursor = 2; break;
        case 0:
        case 1:
        case 2: break;
        }
    }
    if (cur != p->main_cursor) {
        lbaudio_PlayCursorSFX();
        MainMenu_DeselectCursor(cur, p->broadband);
        if (p->main_cursor == 3) {
            MainMenu_UpdateModeMenu(p->main_cursor, 0, MainMenu_ModeButtonDesc[p->main_cursor].description_idx, p->broadband);
        } else if (p->main_cursor == 4) {
            if (p->broadband) {
                MainMenu_UpdateModeMenu(p->main_cursor, 0, 4, p->broadband);
            } else {
                MainMenu_UpdateModeMenu(p->main_cursor, 0, 5, p->broadband);
            }
        } else {
            MainMenu_UpdateModeMenu(p->main_cursor, 1, MainMenu_ModeButtonDesc[p->main_cursor].description_idx, p->broadband);
        }
        MainMenu_SetMovieMode(p->main_cursor);
    }
}

#define PADS HSD_PadCopyStatus

static inline u8 getStartPort(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        if (PADS[(u8)i].trigger & 0x1160) {
            return i;
        }
    }
    return -1;
}

static inline u8 getPadMask(void) {
    u8 mask = 0;
    int i;
    for (i = 0; i < 4; i++) {
        if (PADS[(s8)i].err == 0) {
            mask |= 1 << (s8)i;
        }
    }
    return mask;
}

static void MainMenu_OptionsThink(void) {
    GmMainMenu* p = getMainMenu();
    u64 down = Pad_GetDown(0x14);
    u64 rep = Pad_GetRepeat(0x14);
    s8 old;
    Pad_GetRapidHeld(0x14);

    if (down & 0x1160) {
        s8 port = getStartPort();
        s8 sel;
        if (port == -1) {
            port = 0;
        }
        sel = p->cursor[p->depth];
        if (p->main_cursor != 3) {
            s8 next = MainMenu_MenuOptionDesc[p->submenu][sel].next;
            if (next != -1) {
                lbaudio_PlayKetteiSFX();
                p->depth++;
                p->submenu = next;
                p->cursor[p->depth] = 0;
                showSubmenu();
                {
                    int j;
                    for (j = 0; j < 1; j++) {
                        MainMenu_EnterSubmenu(p->depth, p->menu_name, MainMenu_MenuOptionDesc[p->submenu][(s8)j].option_name_tex_idx);
                    }
                }
                p->input_wait = 10;
                return;
            }
            switch (var_mainMenuSubmenuChoices[p->submenu][sel][0]) {
            case 0: {
                s8 r;
                s8 v;
                lbaudio_PlayKetteiSFX();
                r = -1;
                p->major_kind = MainMenu_MajorKindTable[p->main_cursor];
                v = var_mainMenuSubmenuChoices[p->submenu][sel][1];
                switch (p->major_kind) {
                case 4:
                    gmSetAirRideMode(v);
                    gmSetAirRideMenuPort(port);
                    if (AirRide_CheckToPlayTutorialMovie() == 0) {
                        if (gmIsAirRideCourseSelectOn()) {
                            r = 1;
                        } else {
                            r = 3;
                        }
                    }
                    break;
                case 5:
                    gmSetTopRideMode(v);
                    gmSetTopRideMenuPort(port);
                    if (TopRide_CheckToPlayTutorialMovie() == 0) {
                        if (gmIsTopRideCourseSelectOn()) {
                            r = 2;
                        } else {
                            r = 4;
                        }
                    }
                    break;
                case 6:
                    gmSetCityMode(v);
                    if (CityTrial_CheckToPlayTutorialMovie() == 0) {
                        r = var_mainMenuSubmenuChoices[p->submenu][sel][2];
                    }
                    break;
                }
                if (r != -1) {
                    MnLoading_CreateLeaveAnim(r, -1, 0);
                    gmSetMinorExitTimer(4);
                    return;
                }
                gmStoreDirectionPort(0);
                gmStoreDirection(0x100);
                gmExitMinor();
                return;
            }
            case 1: {
                s8 r;
                lbaudio_PlayKetteiSFX();
                p->major_kind = 3;
                p->option_scene = var_mainMenuSubmenuChoices[p->submenu][sel][1];
                if (p->option_scene == 0xF || p->option_scene == 0x10 || p->option_scene == 0x11) {
                    p->song = -1;
                }
                r = var_mainMenuSubmenuChoices[p->submenu][sel][2];
                if (r != -1) {
                    MnLoading_CreateLeaveAnim(r, -1, 0);
                    gmSetMinorExitTimer(4);
                    return;
                }
                gmStoreDirectionPort(0);
                gmStoreDirection(0x100);
                gmExitMinor();
                return;
            }
            case -1:
                lbaudio_PlayBeepSFX();
                return;
            }
        } else {
        lbaudio_PlayKetteiSFX();
        switch (sel) {
        case 0: {
            int i;
            MainMenu_EnterOprum(p->depth, 0x46, 0x24);
            p->pad_mask = getPadMask();
            for (i = 0; i < 4; i++) {
                if (p->pad_mask & (1 << i)) {
                    MainMenu_CreateOprumcont(i);
                    if (p->rumble[i]) {
                        MainMenu_SetOprumonoff(i, 1);
                    } else {
                        MainMenu_SetOprumonoff(i, 0);
                    }
                } else {
                    MainMenu_CreateOprumnocon(i);
                    MainMenu_SetOprumonoff(i, 2);
                }
            }
            p->page = 2;
            p->input_wait = 10;
            return;
        }
        case 1: {
            s8 r;
            p->sub_cursor = 0;
            p->sound_test_cursor = 0;
            p->delay = 0;
            p->pending = -1;
            p->playing = 0;
            p->stop_wait = 0;
            switch (p->sub_cursor) {
            case 0:
                r = p->sound_mode + 0x25;
                break;
            case 1:
                r = 0x28;
                break;
            case 2:
                r = var_soundTestSongs[p->sound_test_cursor][1];
                break;
            }
            MainMenu_EnterOpsnd(p->depth, 0x47, p->sub_cursor, r);
            MainMenu_SetOpsndValues(p->sound_mode, p->bgm_balance, p->sound_test_cursor);
            MainMenu_SelectOpsndRow(p->sub_cursor);
            p->page = 3;
            p->input_wait = 10;
            return;
        }
        case 2:
            p->sub_cursor = 0;
            p->unlocked = ClearChecker_CheckUnlocked(0, 0x23);
            MainMenu_EnterOpmov(p->depth, 0x48, p->unlocked, p->sub_cursor, String__RandomOperatorCrap[p->sub_cursor]);
            p->page = 4;
            p->input_wait = 10;
            return;
        case 3:
            p->sub_cursor = 0;
            MainMenu_EnterOpdel(p->depth, 0x49, p->sub_cursor, String__1_7[p->sub_cursor]);
            p->page = 5;
            p->input_wait = 10;
            break;
        }
        }
        return;
    }
    if (down & 0x200) {
        lbaudio_PlayCancelSFX();
        if (p->depth == 0) {
            p->option_name = 0;
            p->menu_name = 1;
            MainMenu_SelectCursor(p->main_cursor, MainMenu_ModeButtonDesc[p->main_cursor].description_idx, p->broadband);
            lbDvd_ClearMenuFilesAndWait();
            MainMenu_SetMovieMode(p->main_cursor);
            MainMenu_ReturnToModeMenu(p->menu_name);
            p->page = 0;
            p->input_wait = 0x19;
            return;
        }
        p->depth = p->depth - 1;
        p->submenu = MainMenu_MenuDesc[p->submenu].parent;
        showSubmenu();
        MainMenu_LeaveSubmenu(p->depth, p->menu_name, MainMenu_MenuOptionDesc[p->submenu][p->cursor[p->depth]].option_name_tex_idx);
        p->input_wait = 10;
        return;
    }
    old = p->cursor[p->depth];
    if (rep & 0x10008) {
        if (p->cursor[p->depth] > 0) {
            p->cursor[p->depth]--;
        } else {
            p->cursor[p->depth] = MainMenu_MenuDesc[p->submenu].option_num - 1;
        }
    } else if (rep & 0x20004) {
        if (p->cursor[p->depth] < MainMenu_MenuDesc[p->submenu].option_num - 1) {
            p->cursor[p->depth]++;
        } else {
            p->cursor[p->depth] = 0;
        }
    }
    if (old != p->cursor[p->depth]) {
        lbaudio_PlayCursorSFX();
        MainMenu_DeselectOption(p->depth, old);
        MainMenu_SelectOption(p->depth, p->cursor[p->depth], MainMenu_MenuOptionDesc[p->submenu][p->cursor[p->depth]].description_idx, MainMenu_MenuOptionDesc[p->submenu][p->cursor[p->depth]].option_name_tex_idx);
    }
}

static void MainMenu_OpmovThink(void) {
    GmMainMenu* p = &gmGetGlobalP()->main_menu;
    u64 down = Pad_GetDown(0x14);
    u64 rep = Pad_GetRepeat(0x14);
    s8 cur;
    int max;
    Pad_GetRapidHeld(0x14);

    if (down & 0x1160) {
        lbaudio_PlayKetteiSFX();
        p->major_kind = 3;
        p->option_scene = MainMenu_OpmovSceneTable[p->sub_cursor];
        p->song = -1;
        gmStoreDirectionPort(0);
        gmStoreDirection(0x100);
        gmExitMinor();
        return;
    }
    if (down & 0x200) {
        lbaudio_PlayCancelSFX();
        showSubmenu();
        MainMenu_LeaveOpmov(p->depth, p->menu_name);
        p->page = 1;
        p->input_wait = 10;
        return;
    }
    cur = p->sub_cursor;
    max = p->unlocked ? 6 : 5;
    if (rep & 0x10008) {
        if (cur > 0) {
            p->sub_cursor = cur - 1;
        } else {
            p->sub_cursor = max;
        }
    } else if (rep & 0x20004) {
        if (cur < (s8)max) {
            p->sub_cursor = cur + 1;
        } else {
            p->sub_cursor = 0;
        }
    }
    if (cur != p->sub_cursor) {
        lbaudio_PlayCursorSFX();
        MainMenu_UpdateOpmovCursor(p->sub_cursor, String__RandomOperatorCrap[p->sub_cursor]);
    }
}

static void MainMenu_OpdelThink(void) {
    GmMainMenu* p = &gmGetGlobalP()->main_menu;
    u64 down = Pad_GetDown(0x14);
    u64 rep = Pad_GetRepeat(0x14);
    s8 cur;
    s8 mode;
    Pad_GetRapidHeld(0x14);

    mode = p->confirm;
    if (mode == 0) {
        if (down & 0x1160) {
            lbaudio_PlayKetteiPreSFX();
            p->choice = 1;
            MainMenu_CreateOpdelwin(0, p->choice);
            p->confirm = 1;
            p->input_wait = 5;
            return;
        }
        if (down & 0x200) {
            lbaudio_PlayCancelSFX();
            showSubmenu();
            MainMenu_LeaveOpdel(p->depth, p->menu_name);
            p->page = 1;
            p->input_wait = 10;
            return;
        }
        cur = p->sub_cursor;
        if (rep & 0x10008) {
            if (cur > 0) {
                p->sub_cursor = cur - 1;
            } else {
                p->sub_cursor = 6;
            }
        } else if (rep & 0x20004) {
            if (cur < 6) {
                p->sub_cursor = cur + 1;
            } else {
                p->sub_cursor = 0;
            }
        }
        if (cur != p->sub_cursor) {
            lbaudio_PlayCursorSFX();
            MainMenu_UpdateOpdelCursor(p->sub_cursor, String__1_7[p->sub_cursor]);
        }
        return;
    }
    if (down & 0x1160) {
        if (p->choice == 0) {
            if (mode == 1 && p->sub_cursor == 6) {
                lbaudio_PlayMenuSFX(SFX_info_data_beep);
                p->choice = 1;
                MainMenu_SetOpdelwinChoice(1, p->choice);
                p->confirm = 2;
                p->input_wait = 5;
                return;
            }
            if (p->sub_cursor == 6) {
                lbaudio_PlayMenuSFX(SFX_info_data_allclear);
            } else {
                lbaudio_PlayMenuSFX(SFX_info_data_clear);
            }
            switch (p->sub_cursor) {
            case 0:
                gmEraseAirRideChecklist();
                break;
            case 1:
                gmEraseTopRideChecklist();
                break;
            case 2:
                gmEraseCityChecklist();
                break;
            case 3:
                gmEraseAirRideRecords();
                break;
            case 4:
                gmClearTopRideRecords();
                break;
            case 5:
                gmEraseStadiumRecords();
                break;
            case 6:
                gmEraseAllData();
                break;
            }
            lbMemCardReqSave();
            MainMenu_DestroyOpdelwin();
            p->confirm = 0;
            p->input_wait = 5;
            return;
        }
        lbaudio_PlayCancelSFX();
        MainMenu_DestroyOpdelwin();
        p->confirm = 0;
        p->input_wait = 5;
        return;
    }
    if (down & 0x200) {
        lbaudio_PlayCancelSFX();
        MainMenu_DestroyOpdelwin();
        p->confirm = 0;
        p->input_wait = 5;
        return;
    }
    cur = p->choice;
    if (rep & 0x40001) {
        if (cur == 1) {
            p->choice = 0;
        }
    } else if (rep & 0x80002) {
        if (cur == 0) {
            p->choice = 1;
        }
    }
    if (cur != p->choice) {
        lbaudio_PlayCursorSFX();
        if (p->confirm == 1) {
            MainMenu_SetOpdelwinChoice(0, p->choice);
        } else if (p->confirm == 2) {
            MainMenu_SetOpdelwinChoice(1, p->choice);
        }
    }
}

#define INPUT HSD_PadCopyStatus

static void MainMenu_OprumThink(void) {
    GmMainMenu* p = getMainMenu();
    u8 old = p->pad_mask;
    int i;
    u64 down;

    p->pad_mask = getPadMask();

    for (i = 0; i < 4; i++) {
        if (p->pad_mask & (1 << i)) {
            if (!(old & (1 << i))) {
                MainMenu_DestroyOprumnocon(i);
                MainMenu_CreateOprumcont(i);
                MainMenu_SetOprumonoff(i, 1);
                fn_MainMenu_StartOprumcontRumble(i);
                p->rumble[i] = 1;
            }
        } else if (old & (1 << i)) {
            MainMenu_DestroyOprumcont(i);
            MainMenu_CreateOprumnocon(i);
            MainMenu_SetOprumonoff(i, 2);
        }
    }

    down = Pad_GetDown(0x14);
    Pad_GetRepeat(0x14);
    Pad_GetRapidHeld(0x14);

    if (down & 0x200) {
        GmGlobalBlock1504* d;
        lbaudio_PlayCancelSFX();
        showSubmenu();
        MainMenu_LeaveOprum(p->depth, p->menu_name);
        p->page = 1;
        p->input_wait = 10;
        lbStopRumbleAll();
        d = gmGetSavedOptions();
        d->rumble[0] = p->rumble[0];
        d->rumble[1] = p->rumble[1];
        d->rumble[2] = p->rumble[2];
        d->rumble[3] = p->rumble[3];
        lbMemCardReqSave();
        return;
    }
    for (i = 0; i < 4; i++) {
        int c = p->rumble[i];
        down = INPUT[(u8)i].trigger;
        if (down & 0x160) {
            if (p->rumble[i] == 0) {
                p->rumble[i] = 1;
            } else {
                p->rumble[i] = 0;
            }
        } else if (down & 0x40001) {
            if (p->rumble[i] == 0) {
                p->rumble[i] = 1;
            }
        } else if (down & 0x80002) {
            if (c == 1) {
                p->rumble[i] = 0;
            }
        }
        if (c != p->rumble[i]) {
            lbaudio_PlayCursorSFX();
            if (p->rumble[i]) {
                MainMenu_SetOprumonoff(i, 1);
                lbRumbleAdd(i, i, 4, -2);
                fn_MainMenu_StartOprumcontRumble(i);
            } else {
                MainMenu_SetOprumonoff(i, 0);
            }
        }
    }
}

#define SongTbl var_soundTestSongs

#define SONGS(t) SongTbl

static inline s8 isSongUnlocked(s8 idx) {
    s8* e = SONGS(tbl)[idx];
    s8 r = 0;
    switch (e[2]) {
    case 0:
        r = 1;
        break;
    case 1:
        r = ClearChecker_CheckUnlocked(0, (u8)e[3]);
        break;
    case 2:
        r = ClearChecker_CheckUnlocked(1, (u8)e[3]);
        break;
    case 3:
        r = ClearChecker_CheckUnlocked(2, (u8)e[3]);
        break;
    case 4:
        r = gmIsClearcheckerComplete(0) | gmIsClearcheckerComplete(1) | gmIsClearcheckerComplete(2);
        break;
    }
    return r;
}

static void MainMenu_SoundTestThink(void) {
        GmMainMenu* p = &gmGetGlobalP()->main_menu;
    u64 down;
    u64 rep;
    u64 fast;
    int c;
    int v;
    int idx;
    int flag;

    if (p->stop_wait > 0) {
        if (--p->stop_wait <= 0) {
            p->song = -1;
            lbaudio_RestartPrimaryBGM(0x3C);
            lbaudio_FadePrimaryBGMVolume(0xFF, 0x5A);
            p->playing = 0;
        }
        return;
    }
    down = Pad_GetDown(0x14);
    rep = Pad_GetRepeat(0x14);
    fast = Pad_GetRapidHeld(0x14);

    if (down & 0x200) {
        lbaudio_PlayCancelSFX();
        showSubmenu();
        MainMenu_LeaveOpsnd(p->depth, p->menu_name);
        p->page = 1;
        p->input_wait = 10;
        p->delay = 0;
        p->pending = -1;
        {
            GmGlobalBlock1504* d = gmGetSavedOptions();
            d->bgm_balance = p->bgm_balance;
        }
        lbMemCardReqSave();
        return;
    }

    c = p->sub_cursor;
    if (rep & 0x10008) {
        if (p->sub_cursor > 0) {
            p->sub_cursor--;
        } else {
            p->sub_cursor = 2;
        }
    } else if (rep & 0x20004) {
        if (c < 2) {
            p->sub_cursor++;
        } else {
            p->sub_cursor = 0;
        }
    }
    if (c != p->sub_cursor) {
        lbaudio_PlayCursorSFX();
        MainMenu_DeselectOpsndRow(c);
        MainMenu_SelectOpsndRow(p->sub_cursor);
        p->delay = 0;
        p->pending = -1;
        p->playing = 0;
        switch (p->sub_cursor) {
        case 0:
            v = p->sound_mode + 0x25;
            break;
        case 1:
            v = 0x28;
            break;
        case 2:
            v = SONGS(tbl)[p->sound_test_cursor][1];
            break;
        }
        MainMenu_UpdateOpsndCursor(p->sub_cursor, v);
        return;
    }

    switch (p->sub_cursor) {
    case 0:
        c = p->sound_mode;
        if (rep & 0x40001) {
            if (c == 1) {
                p->sound_mode = 0;
            }
        } else if (rep & 0x80002) {
            if (p->sound_mode == 0) {
                p->sound_mode = 1;
            }
        }
        if (c != p->sound_mode) {
            lbaudio_PlayCursorSFX();
            MainMenu_SetOpsndSoundMode(p->sound_mode, p->sound_mode + 0x25);
            if (p->sound_mode == 0) {
                lbaudio_SetSoundMode(1);
            } else {
                lbaudio_SetSoundMode(0);
            }
        }
        break;
    case 1: {
        f32 old = p->bgm_balance;
        if (rep & 0x40001) {
            p->bgm_balance = old - 1.0f;
            if (p->bgm_balance < -10.0f) {
                p->bgm_balance = -10.0f;
            }
        } else if (rep & 0x80002) {
            p->bgm_balance += 1.0f;
            if (p->bgm_balance > 10.0f) {
                p->bgm_balance = 10.0f;
            }
        }
        if (old != p->bgm_balance) {
            lbaudio_PlayKetteiPreSFX();
            MainMenu_SetOpsndcursor2Balance(p->bgm_balance);
            if (0.0f == p->bgm_balance) {
                lbaudio_AdjustBGMVolume(0xB2);
                lbaudio_AdjustFGMVolume(0xB2);
            } else if (p->bgm_balance > 0.0f) {
                lbaudio_AdjustBGMVolume((s32)(255.0 * (0.03 * p->bgm_balance + 0.7)));
                lbaudio_AdjustFGMVolume((s32)(255.0 * (0.7 - 0.07 * p->bgm_balance)));
            } else if (p->bgm_balance < 0.0f) {
                lbaudio_AdjustBGMVolume((s32)(255.0 * (0.07 * p->bgm_balance + 0.7)));
                lbaudio_AdjustFGMVolume((s32)(255.0 * (0.7 - 0.03 * p->bgm_balance)));
            }
        }
        break;
    }
    case 2:
        if (down & 0x1160) {
            s16 prev;
            if (SONGS(tbl)[p->sound_test_cursor][4] == 0) {
                p->song = SONGS(tbl)[p->sound_test_cursor][0];
                lbaudio_RestartPrimaryBGM(p->song);
                p->playing = 0;
                return;
            }
            if (p->playing) {
                p->stop_wait = 0x78;
                lbaudio_FadePrimaryBGMVolume(0, 0x5A);
                return;
            }
            prev = p->song;
            p->song = SONGS(tbl)[p->sound_test_cursor][0];
            if (prev == -1) {
                lbaudio_RestartPrimaryBGM(p->song);
            } else {
                lbaudio_PlayPrimaryBGM(p->song);
            }
            if (prev != p->song) {
                p->playing = 1;
            }
            return;
        }
        if (p->delay > 0) {
            if (--p->delay <= 0) {
                p->sound_test_cursor = p->pending;
                lbaudio_PlayCursorSFX();
                MainMenu_SetOpsndSong(p->sound_test_cursor, SONGS(tbl)[p->sound_test_cursor][1]);
                p->delay = 0;
                p->pending = -1;
                p->playing = 0;
            }
            return;
        }
        idx = p->sound_test_cursor;
        flag = 0;
        if (fast & 0x40001) {
            for (;;) {
                if (idx > 0) {
                    idx--;
                } else {
                    idx = 0x3F;
                    flag = 1;
                }
                if (isSongUnlocked(idx)) break;
            }
        } else if (fast & 0x80002) {
            do {
                if (idx < 0x3F) {
                    idx++;
                } else {
                    idx = 0;
                    flag = 1;
                }
            } while (!isSongUnlocked(idx));
        }
        if (idx != p->sound_test_cursor) {
            if (flag) {
                p->pending = idx;
                p->delay = 8;
            } else {
                p->sound_test_cursor = idx;
                lbaudio_PlayCursorSFX();
                MainMenu_SetOpsndSong(p->sound_test_cursor, SONGS(tbl)[p->sound_test_cursor][1]);
                p->playing = 0;
            }
        }
        break;
    }
}

void MainMenu_Think(void) {
    GmGlobal* g = gmGetGlobalP();
    if (gmIsBeforeMinorFrame(5) == 1) {
        return;
    }
    if (gmGetMinorExitTimer() != 0xFFFFFFFF) {
        if (gmTickMinorExitTimer() == 1) {
            gmStoreDirectionPort(0);
            gmStoreDirection(0x100);
            gmExitMinor();
        }
        return;
    }
    if (Pad_GetHeld(0x14) != 0) {
        g->main_menu.idle_frames = 0;
    } else if (g->main_menu.page != 3) {
        if (++g->main_menu.idle_frames >= 0x1C20) {
            lbaudio_FadePrimaryBGMVolume(0, 8);
            gmStoreDirectionPort(0);
            gmStoreDirection(0x200);
            gmExitMinor();
        }
    }
    if (g->main_menu.input_wait > 0) {
        g->main_menu.input_wait--;
        return;
    }
    switch (g->main_menu.page) {
    case 0:
        MainMenu_SelectModeThink();
        break;
    case 1:
        MainMenu_OptionsThink();
        break;
    case 2:
        MainMenu_OprumThink();
        break;
    case 3:
        MainMenu_SoundTestThink();
        break;
    case 4:
        MainMenu_OpmovThink();
        break;
    case 5:
        MainMenu_OpdelThink();
        break;
    }
}

void MainMenu_InitSelectData(void) {
    GmMainMenu* p = &gmGetGlobalP()->main_menu;
    memset(p, 0, 0x2C);
    if (lbaudio_GetSoundMode() == 0) {
        p->sound_mode = 1;
    } else {
        p->sound_mode = 0;
    }
    p->sound_test_cursor = 0;
    p->song = -1;
    p->bgm_balance = 0.0f;
    lbaudio_AdjustBGMVolume(0xB2);
    lbaudio_AdjustFGMVolume(0xB2);
    p->rumble[0] = 1;
    p->rumble[1] = 1;
    p->rumble[2] = 1;
    p->rumble[3] = 1;
    p->idle_frames = 0;
}

void MainMenu_LoadSavedOptions(void) {
    GmGlobalBlock1504* s = gmGetSavedOptions();
    GmGlobal* g = gmGetGlobalP();
    g->main_menu.bgm_balance = s->bgm_balance;
    if (0.0f == g->main_menu.bgm_balance) {
        lbaudio_AdjustBGMVolume(0xB2);
        lbaudio_AdjustFGMVolume(0xB2);
    } else if (g->main_menu.bgm_balance > 0.0f) {
        lbaudio_AdjustBGMVolume((s32)(255.0 * (0.03 * g->main_menu.bgm_balance + 0.7)));
        lbaudio_AdjustFGMVolume((s32)(255.0 * (0.7 - 0.07 * g->main_menu.bgm_balance)));
    } else if (g->main_menu.bgm_balance < 0.0f) {
        lbaudio_AdjustBGMVolume((s32)(255.0 * (0.07 * g->main_menu.bgm_balance + 0.7)));
        lbaudio_AdjustFGMVolume((s32)(255.0 * (0.7 - 0.03 * g->main_menu.bgm_balance)));
    }
    g->main_menu.rumble[0] = s->rumble[0];
    g->main_menu.rumble[1] = s->rumble[1];
    g->main_menu.rumble[2] = s->rumble[2];
    g->main_menu.rumble[3] = s->rumble[3];
}

void MainMenu_InitCursor(void) {
    GmGlobal* g = gmGetGlobalP();
    g->main_menu.option_name = 0;
    g->main_menu.menu_name = 1;
    g->main_menu.main_cursor = 0;
    g->main_menu.page = 0;
    g->main_menu.input_wait = 0;
    g->main_menu.cursor[0] = 0;
    g->main_menu.cursor[1] = 0;
    g->main_menu.depth = 0;
    g->main_menu.submenu = 0;
    g->main_menu.major_kind = 0;
    g->main_menu.option_scene = 0;
    g->main_menu.sound_test_cursor = 0;
    g->main_menu.song = -1;
    g->main_menu.delay = 0;
    g->main_menu.pending = -1;
    g->main_menu.playing = 0;
    g->main_menu.stop_wait = 0;
    g->main_menu.idle_frames = 0;
}

void MainMenu_MinorLoad(void) {
    GmMainMenu* p = gmGetMainMenu();
    s32 i;
    u8 m;

    MainMenu_Init();
    mnInitMainMenuSis();
    mnCreateMainMenu();
    if (lbaudio_GetSoundMode() == 0) {
        p->sound_mode = 1;
    } else {
        p->sound_mode = 0;
    }
    p->broadband = fn_lbNetHasAdapter();

    switch (p->page) {
    case 0:
        MainMenu_SelectCursor(p->main_cursor, MainMenu_ModeButtonDesc[p->main_cursor].description_idx, p->broadband);
        MainMenu_InitModeMenu(p->menu_name, 0);
        MainMenu_SetMovieMode(p->main_cursor);
        p->page = 0;
        p->input_wait = 0x14;
        break;
    case 1:
        showSubmenu();
        MainMenu_InitSubmenu(p->depth, p->menu_name, MainMenu_MenuOptionDesc[p->submenu][p->cursor[p->depth]].option_name_tex_idx, MainMenu_ModeButtonDesc[p->main_cursor].menu_color_idx);
        p->input_wait = 5;
        break;
    case 4:
        MainMenu_InitOpmov(0x48, p->unlocked, p->sub_cursor, String__RandomOperatorCrap[p->sub_cursor], MainMenu_ModeButtonDesc[p->main_cursor].menu_color_idx, 0x2A);
        p->input_wait = 5;
        break;
    case 2:
        p->pad_mask = getPadMask();
        MainMenu_InitOprum(0x46, 0x24, MainMenu_ModeButtonDesc[p->main_cursor].menu_color_idx, 0x28);
        for (i = 0; i < 4; i++) {
            if (p->pad_mask & (1 << i)) {
                MainMenu_CreateOprumcont(i);
                if (p->rumble[i] != 0) {
                    MainMenu_SetOprumonoff(i, 1);
                } else {
                    MainMenu_SetOprumonoff(i, 0);
                }
            } else {
                MainMenu_CreateOprumnocon(i);
                MainMenu_SetOprumonoff(i, 2);
            }
        }
        p->input_wait = 5;
        break;
    case 3:
        MainMenu_InitOpsnd(0x47, p->sub_cursor, var_mainMenuSubTextIds[p->sub_cursor], MainMenu_ModeButtonDesc[p->main_cursor].menu_color_idx, 0x29);
        p->input_wait = 5;
        break;
    case 5:
        MainMenu_InitOpdel(0x49, p->sub_cursor, String__1_7[p->sub_cursor], MainMenu_ModeButtonDesc[p->main_cursor].menu_color_idx, 0x2B);
        p->input_wait = 5;
        break;
    }
    ghClearRecorder();
    cpClearInputSampleBuffer();
    p->delay = 0;
    p->pending = -1;
    p->playing = 0;
    p->stop_wait = 0;
    p->sound_test_cursor = 0;
    p->idle_frames = 0;
    MainMenu_PlayBGM();
    if (p->option_name == 0) {
        lbMemCardReqSave();
        lbDvd_ClearMenuFilesAndWait();
    }
}

void MainMenu_MinorExit(void) {
    mnExitMainMenu();
}

void MainMenu_MinorThink(void) {
    MainMenu_Think();
}

void MainMenu_SetCursorToLan(void) {
    GmGlobal* g = gmGetGlobalP();
    g->main_menu.main_cursor = 4;
}
