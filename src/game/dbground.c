#include "types.h"
#include "dolphin/gxcolor.h"
#include "game/dbmap.h"
#include "game/dbtext.h"
#include "game/lbdebug.h"
#include "game/grlib.h"
#include "game/greventgenerator.h"

void dbGroundPrint(DbgWin* w)
{
    DbMap* p;

    dbEraseAllText(w);
    dbSetCursor(w, 0, 0);
    p = &dbMap;
    switch (p->page) {
    case 0:
        dbPutString(w, "GROUND FOG ANIM %d", p->fogAnim);
        break;
    case 1:
        dbGroundLightPrint(w);
        break;
    case 2:
        dbPutString(w, "GROUND EVENT %d", p->event);
        break;
    case 3:
        dbGroundRangeRoutePrint(w);
        break;
    }
}

void dbGroundInput(s32 port)
{
    s32 held;
    s32 press;
    s32 rep;
    s32 sel;
    DbMap* p;

    held = db_ButtonsDown(port);
    press = db_ButtonsPressed(port);
    rep = db_ButtonsRepeat(port);
    if (dbIsModeGround() != 0) {
        if (!dbMap.pageWinShown) {
            dbGroundShow();
        }
        if (held & 0x40) {
            p = &dbMap;
            sel = p->page;
            if (rep & 2) {
                if (++sel > 3) {
                    sel = 0;
                }
            } else if (rep & 1) {
                if (--sel < 0) {
                    sel = 3;
                }
            }
            p->page = sel;
            switch (sel) {
            case 0:
                if (grGetFogNum() != 0) {
                    if (rep & 4) {
                        p = &dbMap;
                        p->fogAnim++;
                        if (p->fogAnim >= grGetFogNum()) {
                            p->fogAnim = 0;
                        }
                    } else if (rep & 8) {
                        p = &dbMap;
                        if (--p->fogAnim < 0) {
                            p->fogAnim = grGetFogNum() - 1;
                        }
                    }
                    if (press & 0x100) {
                        grStartFogFade(dbMap.fogAnim);
                    }
                }
                break;
            case 1:
                dbGroundLightInput(port);
                break;
            case 2:
                if (rep & 4) {
                    p = &dbMap;
                    if (++p->event >= 0x10) {
                        p->event = 0;
                    }
                } else if (rep & 8) {
                    p = &dbMap;
                    if (--p->event < 0) {
                        p->event = 0xF;
                    }
                }
                if (press & 0x100) {
                    CityEvent_ForceStart(dbMap.event);
                }
                break;
            case 3:
                dbGroundRangeRouteInput(port);
                break;
            }
        }
    } else if (dbMap.pageWinShown) {
        dbGroundHide();
    }
}

void dbGroundHide(void)
{
    DbMap* p = &dbMap;
    if (p->pageWin != NULL) {
        p->pageWin->flags |= 0x40;
        p->pageWin->flags |= 0x80;
        p->pageWinShown = 0;
    }
}

void dbGroundShow(void)
{
    DbMap* p = &dbMap;
    if (p->pageWin != NULL) {
        p->pageWin->flags &= ~0x40;
        p->pageWin->flags &= ~0x80;
        p->pageWinShown = 1;
    }
}

void dbGroundInit(void)
{
    DbgWin* m;
    DbMap* p;

    p = &dbMap;
    p->fogAnim = 0;
    p->page = 0;
    dbGroundLightInit();
    p = &dbMap;
    p->event = 0;
    dbGroundRangeRouteInit();
    m = dbCreateTextWindow(0, 0, 0x14, 0x32, 3, dbGroundPrint);
    p = &dbMap;
    p->pageWin = m;
    if (m != NULL) {
        GXColor c1 = { 0x00, 0x00, 0x00, 0x80 };
        GXColor c2 = { 0xFF, 0xFF, 0xFF, 0xFF };
        m->flags &= ~0x10;
        dbSetBGColor(p->pageWin, c1);
        dbSetTextColor(p->pageWin, c2);
        dbSetCellSize(p->pageWin, 12.0f, 16.0f);
        if (p->pageWin != NULL) {
            p->pageWin->flags |= 0x40;
            p->pageWin->flags |= 0x80;
            dbMap.pageWinShown = 0;
        }
    }
}
