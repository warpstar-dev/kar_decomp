#include "types.h"
#include "game/dbmenu.h"
#include "game/lbkdcoll.h"
#include "game/lbrumble.h"

s32 dbRumbleTestMenuCallback(s32 ev) {
    if (ev == 0) {
        lbStopRumble(0);
        dbMenuRequestClose(dbMenuGetCurrent());
    }
    return 0;
}

/* The debug top menu's "Rumble Test" page. */
static struct {
    /* 0x0 */ s32 pattern;
    /* 0x4 */ s32 frame;
} dbRumbleTest;

static s32 dbRumbleTestPlay(s32 ev) {
    if (ev == 1) {
        lbStopRumble(0);
        lbRumbleAdd(0, 0, dbRumbleTest.pattern, dbRumbleTest.frame);
    }
    return 0;
}

static s32 dbRumbleTestStop(s32 ev) {
    if (ev == 1) {
        lbStopRumble(0);
    }
    return 0;
}

MenuItem dbRumbleTestMenuItems[] = {
    { 0, NULL, "< Rumble Test >" },
    { 3, dbRumbleTestPlay, "Pattern :", NULL, &dbRumbleTest.pattern, 0.0f, 32.0f, 1.0f },
    { 3, dbRumbleTestPlay, "Frame   :", NULL, &dbRumbleTest.frame, 0.0f, 300.0f, 1.0f },
    { 1, dbRumbleTestStop, "Rumble Stop" },
    { 10 },
};
