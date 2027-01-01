#include "types.h"
#include "game/dbmenu.h"
#include "game/camera.h"
#include "game/gmglobal.h"
#include "game/lbnet.h"

s32 dbLanMenuCallback(s32 ev) {
    if (ev == 0) {
        dbMenuRequestClose(dbMenuGetCurrent());
    }
    return 0;
}

static struct {
    /* 0x0 */ s32 count; /* consoles */
    /* 0x4 */ s32 index; /* this console */
} dbLanEmulate = { 2, 0 };

static s32 dbLanEmulateApply(s32 ev) {
    if (ev == 1) {
        lbNetStartEmulate(dbLanEmulate.count, dbLanEmulate.index, 0, 0);
        gmSetNextMajor(0);
        gmExitMinor();
        gmExitMajor();
    }
    return 0;
}

MenuItem dbLanEmulateMenuItems[] = {
    { 0, NULL, "< Lan Emulate >" },
    { 3, dbLanEmulateApply, "GC Count :", NULL, &dbLanEmulate.count, 2.0f, 4.0f, 1.0f },
    { 3, dbLanEmulateApply, "GC Index :", NULL, &dbLanEmulate.index, 0.0f, 3.0f, 1.0f },
    { 10 },
};

static s32 dbLanTestGotoLanMenu(s32 ev) {
    if (ev == 1) {
        gmSetNextMajor(0x13);
        gmExitMinor();
        gmExitMajor();
    }
    return 0;
}

MenuItem dbLanTestMenuItems[] = {
    { 0, NULL, "< Lan Test >" },
    { 1, dbLanTestGotoLanMenu, "GOTO LAN MENU" },
    { 10 },
};
