#include "types.h"
#include "game/gmglobal.h"
#include "game/lbaudio.h"
#include "game/gmclearchecker.h"
#include "game/gmscene.h"

GmSettings374* gmGetTopRideData(void) {
    return &gmGetGlobalP()->top_ride;
}

void gmSetTopRideMode(s8 mode) {
    GmGlobal* g = gmGetGlobalP();
    g->top_ride.prev_mode = g->top_ride.mode;
    g->top_ride.mode = mode;
}

s8 gmGetTopRideMode(void) {
    return gmGetGlobalP()->top_ride.mode;
}

void gmSetTopRideMenuPort(s8 port) {
    gmGetGlobalP()->top_ride.menu_port = port;
}

s8 gmGetTopRideMenuPort(void) {
    return gmGetGlobalP()->top_ride.menu_port;
}

void gmSetTopRideCourseSelect(s8 course_select) {
    gmGetGlobalP()->top_ride.course_select = course_select;
}

s8 gmGetTopRideCourseSelect(void) {
    return gmGetGlobalP()->top_ride.course_select;
}

void gmSetTopRideLoserPort(s8 port) {
    gmGetGlobalP()->top_ride.loser_port = port;
}

s8 gmGetTopRideLoserPort(void) {
    return gmGetGlobalP()->top_ride.loser_port;
}

void gmSetTopRideCourseLaps(s8 course_laps) {
    gmGetGlobalP()->top_ride.course_laps = course_laps;
}

s8 gmGetTopRideCourseLaps(void) {
    return gmGetGlobalP()->top_ride.course_laps;
}

void gmSetTopRideUraBGMPads(u8 pads) {
    GmGlobal* g = gmGetGlobalP();
    g->top_ride.ura_bgm_pads = pads;
}

u8 gmGetTopRideUraBGMPads(void) {
    return gmGetGlobalP()->top_ride.ura_bgm_pads;
}

void gmAddTopRideWin(s8 player) {
    GmGlobal* g = gmGetGlobalP();
    if (g->top_ride.win_count[player] < 99) {
        g->top_ride.win_count[player]++;
    }
}

s8 gmGetTopRideWinCount(s8 player) {
    GmGlobal* g = gmGetGlobalP();
    return g->top_ride.win_count[player];
}

s8 gmIsTopRideCourseSelectOn(void) {
    GmGlobal* g = gmGetGlobalP();
    if (g->top_ride.mode == 0 && g->top_ride.course_select == 1) {
        return FALSE;
    }
    return TRUE;
}

void TopRide_MajorEnter(void)
{
    GmGlobal* gm = gmGetGlobalP();
    GmGlobal* cur = gmGetGlobalP();

    if ((s8)(cur->top_ride.prev_mode ? 1 : 0) != (s8)(cur->top_ride.mode ? 1 : 0)) {
        CSS_topRide_InitSelectData();
        TopRideSelect_InitSelectData();
        gm->top_ride.loser_port = -1;
    }
    gm->top_ride.prev_step = -1;
    TopRide_SelectFirstMinor(1);
    gm->top_ride.var_exit_after_unlocks = 0;
}

void gmInitTopRideDemoRaceInfo(void) {
    gmGetGlobalP();
    gmInitTopRideRaceInfo(3);
}

void TopRide_SelectFirstMinor(s32 arg0) {
    GmGlobal* g = gmGetGlobalP();
    if (TopRide_CheckToPlayTutorialMovie() == 1) {
        gmClearSoundTestSong();
        TopRide_SetTutorialMovieShown();
        g->top_ride.step = 0;
        gmSetNextMinor(0x18);
        return;
    }
    lbaudio_LoadTopRideSoundBanks();
    g = gmGetGlobalP();
    if (gmIsTopRideCourseSelectOn()) {
        if (arg0 != 0) {
            TopRideSelect_SetLoadingLeave();
        } else {
            TopRideSelect_ClearLoadingLeave();
        }
        g->top_ride.step = 3;
        gmSetNextMinor(7);
        return;
    }
    if (arg0 != 0) {
        CSS_topRide_SetLoadingLeave();
    } else {
        CSS_topRide_ClearLoadingLeave();
    }
    g->top_ride.step = 2;
    gmSetNextMinor(9);
    TopRideSelect_PickRandomCourse();
}

static inline void goA(void) {
    GmGlobal* g = gmGetGlobalP();
    if (gmIsTopRideCourseSelectOn()) {
        TopRideSelect_ClearLoadingLeave();
        g->top_ride.step = 3;
        gmSetNextMinor(7);
    } else {
        CSS_topRide_ClearLoadingLeave();
        g->top_ride.step = 2;
        gmSetNextMinor(9);
        TopRideSelect_PickRandomCourse();
    }
}

static inline void goB(void) {
    GmGlobal* g = gmGetGlobalP();
    if (ClearChecker_CheckForNewUnlocks(1) != 0) {
        g->top_ride.step = 7;
        gmSetNextMinor(0x21);
    } else {
        goA();
    }
}

static inline void goC(GmGlobal* g) {
    if (g->top_ride.var_new_record != 0) {
        g->top_ride.var_new_record = 0;
        g->top_ride.step = 6;
        gmSetNextMinor(0x24);
    } else {
        goB();
    }
}

void TopRide_MajorExit(void) {
    GmGlobal* g = gmGetGlobalP();
    s32 buttons;
    s8 state;

    if (gmGetSceneData()->mode_exit != 0) {
        if (g->top_ride.step == 4) {
            gmClearModeExit();
        } else {
            return;
        }
    }
    buttons = gmGetDirection();
    state = g->top_ride.step;
    switch (state) {
    case 0:
        goA();
        break;
    case 1:
        if (g->top_ride.prev_step == 3) {
            goA();
        } else if (g->top_ride.prev_step == 2) {
            CSS_topRide_ClearLoadingLeave();
            g->top_ride.step = 2;
            gmSetNextMinor(9);
        }
        break;
    case 2:
        if (buttons & 0x1000) {
            gmClearSoundTestSong();
            g->top_ride.step = 4;
            gmSetNextMinor(0x13);
        } else if (buttons & 0x200) {
            if (gmIsTopRideCourseSelectOn()) {
                TopRideSelect_ClearLoadingLeave();
                g->top_ride.step = 3;
                gmSetNextMinor(7);
            } else {
                gmSetNextMajor(3);
                gmExitMajor();
            }
        } else if (buttons & 0x10) {
            TopRideSettings_ClearLoadingLeave();
            g->top_ride.step = 1;
            gmSetNextMinor(4);
        }
        break;
    case 3:
        if (buttons & 0x100) {
            CSS_topRide_SetLoadingLeave();
            g->top_ride.step = 2;
            gmSetNextMinor(9);
        } else if (buttons & 0x200) {
            gmSetNextMajor(3);
            gmExitMajor();
        } else if (buttons & 0x10) {
            TopRideSettings_ClearLoadingLeave();
            g->top_ride.step = 1;
            gmSetNextMinor(4);
        }
        break;
    case 4:
        g->top_ride.var_new_record = gmUpdateTopRideRecords();
        g->top_ride.var_new_record = 1;
        if (gmGetGlobalP()->top_ride.mode == 2) {
            goC(g);
        } else if (buttons & 0x200) {
            GmGlobal* g2 = gmGetGlobalP();
            if (ClearChecker_CheckForNewUnlocks(1) != 0) {
                g2->top_ride.var_exit_after_unlocks = 1;
                g2->top_ride.step = 7;
                gmSetNextMinor(0x21);
            } else {
                gmSetNextMajor(3);
                gmExitMajor();
            }
        } else if (gmGetGlobalP()->top_ride.mode == 0) {
            TopRideResult_SetFadeFromWhite();
            g->top_ride.step = 5;
            gmSetNextMinor(0xC);
        } else {
            goC(g);
        }
        break;
    case 5:
        if (gmGetGlobalP()->top_ride.mode == 1) {
            goC(g);
        } else {
            goB();
        }
        break;
    case 6:
        if (gmGetNextMinor() == -1) {
            goB();
        }
        break;
    case 7:
        if (gmIsEndingPending(1) != 0) {
            g->top_ride.step = 8;
            gmSetNextMinor(0x1D);
        }
        if (gmGetNextMinor() == -1) {
            if (g->top_ride.var_exit_after_unlocks != 0) {
                g->top_ride.var_exit_after_unlocks = 0;
                gmSetNextMajor(3);
                gmExitMajor();
            } else {
                goA();
            }
        }
        break;
    case 8:
        gmSetEndingShown(1);
        TitleScreen_SetSkipOpMovieFlag(0);
        gmSetNextMajor(2);
        gmExitMajor();
        break;
    }
    g->top_ride.prev_step = state;
}
