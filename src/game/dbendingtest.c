/* The debug top menu's "Ending Test" page. */
#include "types.h"
#include "game/gmglobal.h"
#include "game/dbmenu.h"

static s32 dbEndingTestAirride(s32 ev) {
    if (ev == 1) {
        gmSetNextMajor(0xA);
        gmExitMinor();
        gmExitMajor();
    }
    return 0;
}

static s32 dbEndingTestUeride(s32 ev) {
    if (ev == 1) {
        gmSetNextMajor(0xB);
        gmExitMinor();
        gmExitMajor();
    }
    return 0;
}

static s32 dbEndingTestCitytrial(s32 ev) {
    if (ev == 1) {
        gmSetNextMajor(0xC);
        gmExitMinor();
        gmExitMajor();
    }
    return 0;
}

MenuItem dbEndingTestMenuItems[] = {
    { 0, NULL, "< Ending Test >" },
    { 1, dbEndingTestAirride, "Airride" },
    { 1, dbEndingTestUeride, "Ueride" },
    { 1, dbEndingTestCitytrial, "Citytrial" },
    { 10 },
};
