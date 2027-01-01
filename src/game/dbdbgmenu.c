#include "types.h"
#include "dolphin/gxcolor.h"
#include "sysdolphin/baselib/memory.h"
#include "game/lbdebug.h"
#include "game/dbtext.h"
#include "game/gmglobal.h"
#include "game/plclearchecker.h"
#include "game/ifwork.h"
#include "game/lbnet.h"

static LbDbgMenuState lbDbgMenuState;
static DbgWin** lbDbgMenuWin;
static LbDbgTimeMenu lbDbgTimeMenu;

static inline void initState(void) {
    lbDbgMenuState.a = 0xFF;
    lbDbgMenuState.flag = 0;
    lbDbgMenuState.c = 1;
}

void dbDbgMenuInit(void) {
    dbDbgMenuResetState();
    dbDbgMenuCreateWindow();
    initState();
    (*lbDbgMenuWin)->flags |= 0x40;
    (*lbDbgMenuWin)->flags |= 0x80;
}

void dbDbgMenuResetState(void) {
    lbDbgMenuState.a = 0xFF;
    lbDbgMenuState.flag = 0;
    lbDbgMenuState.c = 1;
}

/* dbDbgMenuCreateWindow .. dbTimeMenuShow and dbTimeMenuInit: the time menu */

/* the menu window's colours for the current mode */
static inline void setMenuColors(void) {
    dbSetBGColor(*lbDbgMenuWin, lbDbgMenuColors[lbDbgMenuState.flag].bg);
    dbSetTextColor(*lbDbgMenuWin, lbDbgMenuColors[lbDbgMenuState.flag].text);
}

static inline void enableMenu(void) {
    lbDbgMenuState.flag = 1;
    setMenuColors();
}

void dbDbgMenuCreateWindow(void) {
    DbgWin* menu;
    GXColor bg;
    GXColor text;

    lbDbgMenuWin = HSD_Alloc(4);
    *lbDbgMenuWin = dbCreateTextWindow(0, 0x28, 0x14, 0x2B, 5, NULL);
    menu = *lbDbgMenuWin;
    if (menu != NULL) {
        menu->flags &= ~0x10;
        dbSetBGColor(*lbDbgMenuWin, lbDbgMenuColors[lbDbgMenuState.flag].bg);
        dbSetTextColor(*lbDbgMenuWin, lbDbgMenuColors[lbDbgMenuState.flag].text);
        dbSetCellSize(*lbDbgMenuWin, 12.0f, 16.0f);
    }
}

LbDbgMenuColor lbDbgMenuColors[2] = {
    { { 0x00, 0x00, 0x00, 0x00 }, { 0xff, 0x00, 0x00, 0xff } },
    { { 0xc0, 0x80, 0xff, 0x80 }, { 0x40, 0x00, 0xc0, 0xff } },
};

static inline void __bi1(void) {
    DbgWin* w;
    GmRaceState* base;
    GmHSDUpdate* gm;
    s32 i;
    w = *lbDbgMenuWin;
    base = &gmGetGlobalP()->race;
    gm = gmGetHSDUpdate();
    dbEraseAllText(w);
    dbSetCursor(w, 0, 0);
    for (i = 0; i < 4; i++) {
        if (plGetPKind(i) != 4) {
            dbPutString(w, "%dP ", i + 1);
            dbPutString(w, "%1.4f", base->course_rate[i]);
            dbPutString(w, " area%1d", base->lap_section[i]);
            dbPutString(w, " len%06.1f", base->dist[i]);
            dbPutString(w, " diff%06.1f", base->dist_to_leader[i]);
            dbPutString(w, " rank%1d", base->rank[i] + 1);
        } else {
            dbPutString(w, "%dP --", i + 1);
        }
        if (i < 3) {
            dbPutString(w, "\n");
        }
    }
    dbPutString(w, "\n");
    if ((gmCheckFreezeGameFlag(1) != 0 || gmCheckFreezeGameFlag(2) != 0) && (gm->draw_frame & 0x20)) {
        dbPutString(w, "  Pause");
    }
}
void dbDbgMenuInput(s32 port, u32 btn, u32 trig) {

    if ((btn & 0x20) && (trig & 8)) {
        if (lbDbgMenuState.a == port) {
            if (lbDbgMenuState.flag) {
                lbDbgMenuState.a = 0xFF;
                lbDbgMenuState.flag = 0;
                (*lbDbgMenuWin)->flags |= 0x40;
                (*lbDbgMenuWin)->flags |= 0x80;
                if (lbDbgMenuState.c != 0) {
                    lbDbgMenuState.c = 0;
                    ifDisableHudDraw();
                } else {
                    lbDbgMenuState.c = 1;
                    ifEnableHudDraw();
                }
            } else {
                enableMenu();
            }
        } else {
            lbDbgMenuState.a = port;
            (*lbDbgMenuWin)->flags &= ~0x40;
            (*lbDbgMenuWin)->flags &= ~0x80;
            setMenuColors();
        }
    }
    __bi1();
}

void dbTimeMenuPrint(void) {
    dbEraseAllText(lbDbgTimeMenu.menu);
    dbSetCursor(lbDbgTimeMenu.menu, 0, 0);
    switch (lbDbgTimeMenu.mode) {
    case 0: {
        char* names[1] = { "Gm Timeclear" };
        dbPutString(lbDbgTimeMenu.menu, "%s", names[0]);
        break;
    }
    }
}

void dbTimeMenuInput(s32 port) {
    s32 hold;
    s32 trig;
    s32 rep;
    LbDbgTimeMenu* cam;

    hold = db_ButtonsDown(port);
    trig = db_ButtonsPressed(port);
    rep = db_ButtonsRepeat(port);
    if (dbIsModeTime()) {
        cam = &lbDbgTimeMenu;
        if (!cam->shown) {
            dbTimeMenuShow();
        }
        if (hold & 0x40) {
            if (rep & 2) {
                cam->mode++;
                if (cam->mode >= 1) {
                    cam->mode = 0;
                }
            }
            switch (cam->mode) {
            case 0:
                if (rep & 4) {
                    lbDbgTimeMenu.val++;
                    if (lbDbgTimeMenu.val >= 1) {
                        lbDbgTimeMenu.val = -1;
                    }
                } else if (rep & 8) {
                    lbDbgTimeMenu.val--;
                    if (lbDbgTimeMenu.val < -1) {
                        lbDbgTimeMenu.val = 0;
                    }
                }
                if (trig & 0x100) {
                    gmClearPlayTime();
                }
                break;
            }
        }
    } else if (lbDbgTimeMenu.shown) {
        dbTimeMenuHide();
    }
}

void dbTimeMenuHide(void) {
    LbDbgTimeMenu* cam = &lbDbgTimeMenu;

    if (cam->menu != NULL) {
        cam->menu->flags |= 0x40;
        cam->menu->flags |= 0x80;
        cam->shown = 0;
    }
}

void dbTimeMenuShow(void) {
    LbDbgTimeMenu* cam = &lbDbgTimeMenu;

    if (cam->menu != NULL) {
        cam->menu->flags &= ~0x40;
        cam->menu->flags &= ~0x80;
        cam->shown = 1;
    }
}

static inline void setupMenu(DbgWin* menu) {
    GXColor fg = { 0x00, 0x00, 0x00, 0x80 };
    GXColor bg = { 0xFF, 0xFF, 0xFF, 0xFF };

    menu->flags &= ~0x10;
    dbSetBGColor(lbDbgTimeMenu.menu, fg);
    dbSetTextColor(lbDbgTimeMenu.menu, bg);
    dbSetCellSize(lbDbgTimeMenu.menu, 12.0f, 16.0f);
}

void dbTimeMenuInit(void) {
    LbDbgTimeMenu* cam = &lbDbgTimeMenu;
    DbgWin* menu;

    cam->mode = 0;
    cam->val = -1;
    menu = dbCreateTextWindow(0, 0, 0x14, 0x14, 1, dbTimeMenuPrint);
    lbDbgTimeMenu.menu = menu;
    if (menu != NULL) {
        setupMenu(menu);
        if (lbDbgTimeMenu.menu != NULL) {
            lbDbgTimeMenu.menu->flags |= 0x40;
            lbDbgTimeMenu.menu->flags |= 0x80;
            cam->shown = 0;
        }
    }
}
