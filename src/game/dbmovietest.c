#include "types.h"
#include "game/dbmenu.h"
#include "game/gmglobal.h"
#include "game/gmdialoguestatus.h"

s32 dbMovieTestMenuCallback(s32 ev) {
    if (ev == 0) {
        dbMenuRequestClose(dbMenuGetCurrent());
    }
    return 0;
}

/* The debug top menu's "Movie Test" page. */
static s32 dbMovieTestOpening(s32 ev) {
    if (ev == 1) {
        gmSetNextMajor(1);
        gmExitMinor();
        gmExitMajor();
    }
    return 0;
}

static s32 dbMovieTestHowToPlay(s32 ev) {
    if (ev == 1) {
        gmSetNextMajor(9);
        gmSetSpecialMovie(0);
        gmExitMinor();
        gmExitMajor();
    }
    return 0;
}

static s32 dbMovieTestHowToAirride(s32 ev) {
    if (ev == 1) {
        gmSetNextMajor(9);
        gmSetSpecialMovie(1);
        gmExitMinor();
        gmExitMajor();
    }
    return 0;
}

static s32 dbMovieTestHowToUeride(s32 ev) {
    if (ev == 1) {
        gmSetNextMajor(9);
        gmSetSpecialMovie(2);
        gmExitMinor();
        gmExitMajor();
    }
    return 0;
}

static s32 dbMovieTestHowToCityTrial(s32 ev) {
    if (ev == 1) {
        gmSetNextMajor(9);
        gmSetSpecialMovie(3);
        gmExitMinor();
        gmExitMajor();
    }
    return 0;
}

static s32 dbMovieTestHowToNormalMachineSpecDemo(s32 ev) {
    if (ev == 1) {
        gmSetNextMajor(9);
        gmSetSpecialMovie(4);
        gmExitMinor();
        gmExitMajor();
    }
    return 0;
}

static s32 dbMovieTestHowToHiddenMachineSpecDemo(s32 ev) {
    if (ev == 1) {
        gmSetNextMajor(9);
        gmSetSpecialMovie(5);
        gmExitMinor();
        gmExitMajor();
    }
    return 0;
}

MenuItem dbMovieTestMenuItems[] = {
    { 0, NULL, "< Movie Test >" },
    { 1, dbMovieTestOpening, "Opening" },
    { 1, dbMovieTestHowToPlay, "HowTo Play" },
    { 1, dbMovieTestHowToAirride, "HowTo Airride" },
    { 1, dbMovieTestHowToUeride, "HowTo Ueride" },
    { 1, dbMovieTestHowToCityTrial, "HowTo CityTrial" },
    { 1, dbMovieTestHowToNormalMachineSpecDemo, "HowTo Normal Machine Spec Demo" },
    { 1, dbMovieTestHowToHiddenMachineSpecDemo, "HowTo Hidden Machine Spec Demo" },
    { 10 },
};
