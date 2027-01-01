#include "types.h"
#include "game/gmglobal.h"
#include "game/lbaudio.h"
#include "game/lbnet.h"
#include "game/gmclearchecker.h"
#include "game/gmscene.h"

GmSettings354* gmGetAirRideData(void) {
    return &gmGetGlobalP()->air_ride;
}

void gmSetAirRideMode(s8 mode) {
    GmGlobal* gp = gmGetGlobalP();
    gp->air_ride.prev_mode = gp->air_ride.mode;
    gp->air_ride.mode = mode;
}

s8 gmGetAirRideMode(void) {
    return gmGetGlobalP()->air_ride.mode;
}

void gmSetAirRideMenuPort(s8 port) {
    gmGetGlobalP()->air_ride.menu_port = port;
}

s8 gmGetAirRideMenuPort(void) {
    return gmGetGlobalP()->air_ride.menu_port;
}

void gmSetAirRideCourseSelect(s8 course_select) {
    gmGetGlobalP()->air_ride.course_select = course_select;
}

s8 gmGetAirRideCourseSelect(void) {
    return gmGetGlobalP()->air_ride.course_select;
}

void gmSetAirRideLoserPort(s8 port) {
    gmGetGlobalP()->air_ride.loser_port = port;
}

s8 gmGetAirRideLoserPort(void) {
    return gmGetGlobalP()->air_ride.loser_port;
}

void gmSetSelectedStage(s8 stage_kind) {
    gmGetGlobalP()->air_ride.var_selected_stage = stage_kind;
}

s8 gmGetSelectedStage(void) {
    return gmGetGlobalP()->air_ride.var_selected_stage;
}

void gmSetAirRideUraBGMPads(s32 pads) {
    gmGetGlobalP()->air_ride.ura_bgm_pads = pads;
}

s32 gmGetAirRideUraBGMPads(void) {
    return gmGetGlobalP()->air_ride.ura_bgm_pads;
}

void gmAddAirRideWin(s8 player) {
    GmGlobal* gp = gmGetGlobalP();
    if (gp->air_ride.win_count[player] < 99) {
        gp->air_ride.win_count[player]++;
    }
}

s8 gmGetAirRideWinCount(s8 player) {
    GmGlobal* gp = gmGetGlobalP();
    return gp->air_ride.win_count[player];
}

s8 gmIsAirRideCourseSelectOn(void) {
    GmGlobal* gp = gmGetGlobalP();
    if (gp->air_ride.mode == 0 && gp->air_ride.course_select == 1) {
        return 0;
    }
    return 1;
}

void AirRide_InitDemoOptions(void) {
    GmGlobal* gp = gmGetGlobalP();
    gp->options.body_attack = 0;
    gp->options.item_req = 0;
    gp->options.vehicle_req = 0;
    gp->options.trial_flag = 0;
    gp->options.is_enable_events = 0;
    gp->options.is_replay = 0;
    switch (gmGetAirRideMode()) {
    case 0:
        break;
    case 1:
        gp->options.rule = 4;
        gp->options.laps = 3;
        gp->options.boost = 0;
        gp->options.enemy_req = 1;
        gp->options.game_tempo = 1;
        gp->options.time_limit = 120;
        gp->options.hitpoint = 0;
        gp->options.perma_death = 0;
        break;
    case 2:
        gp->options.rule = 3;
        gp->options.boost = 0;
        gp->options.enemy_req = 0;
        gp->options.game_tempo = 1;
        gp->options.laps = 0;
        gp->options.time_limit = 180;
        gp->options.hitpoint = 0;
        gp->options.perma_death = 0;
        break;
    }
    AirRide_CopySettingsToGame();
}

void AirRide_MajorEnter(void)
{
    GmGlobal* g = gmGetGlobalP();
    GmGlobal* g2 = gmGetGlobalP();
    s32 i;

    if ((s8)(g2->air_ride.prev_mode ? 1 : 0) != (s8)(g2->air_ride.mode ? 1 : 0)) {
        CSS_airRide_InitSelectData();
        AirRideSelect_InitSelectData();
        g->air_ride.loser_port = -1;
    }
    g->air_ride.prev_step = -1;
    AirRide_SelectFirstMinor(1);
    g->air_ride.var_exit_after_unlocks = 0;
    g2 = gmGetGlobalP();
    g2->options.player_num = 1;
    g2->options.view_num = 1;
    for (i = 0; i < 4; i++) {
        PlayerDesc_Init(i);
    }
    for (i = 0; i < 4; i++) {
        PlyViewDesc_Init(i);
    }
    g = gmGetGlobalP();
    g->options.body_attack = 0;
    g->options.item_req = 0;
    g->options.vehicle_req = 0;
    g->options.trial_flag = 0;
    g->options.is_enable_events = 0;
    g->options.is_replay = 0;
    switch (gmGetGlobalP()->air_ride.mode) {
    case 0:
        break;
    case 1:
        g->options.rule = 4;
        g->options.laps = 3;
        g->options.boost = 0;
        g->options.enemy_req = 1;
        g->options.game_tempo = 1;
        g->options.time_limit = 0x78;
        g->options.hitpoint = 0;
        g->options.perma_death = 0;
        break;
    case 2:
        g->options.rule = 3;
        g->options.boost = 0;
        g->options.enemy_req = 0;
        g->options.game_tempo = 1;
        g->options.laps = 0;
        g->options.time_limit = 0xB4;
        g->options.hitpoint = 0;
        g->options.perma_death = 0;
        break;
    }
    AirRide_CopySettingsToGame();
    AirRideSettings_StoreValues();
    gmClearRaceResult();
}

void AirRide_SelectFirstMinor(s32 arg0) {
    GmGlobal* gp = gmGetGlobalP();
    if (AirRide_CheckToPlayTutorialMovie() == 1) {
        gmClearSoundTestSong();
        AirRide_SetTutorialMovieShown();
        gp->air_ride.step = 0;
        gmSetNextMinor(0x17);
        return;
    }
    lbaudio_LoadInGameSoundBanks();
    gp = gmGetGlobalP();
    if (gmIsAirRideCourseSelectOn()) {
        if (arg0 != 0) {
            AirRideSelect_SetLoadingLeave();
        } else {
            AirRideSelect_ClearLoadingLeave();
        }
        gp->air_ride.step = 2;
        gmSetNextMinor(6);
        return;
    }
    if (arg0 != 0) {
        CSS_airRide_SetLoadingLeave();
    } else {
        CSS_airRide_ClearLoadingLeave();
    }
    gp->air_ride.step = 3;
    gmSetNextMinor(8);
    AirRideSelect_PickRandomCourse();
}

static inline void enterMain(void) {
    GmGlobal* g = gmGetGlobalP();
    if (gmIsAirRideCourseSelectOn()) {
        AirRideSelect_ClearLoadingLeave();
        g->air_ride.step = 2;
        gmSetNextMinor(6);
    } else {
        CSS_airRide_ClearLoadingLeave();
        g->air_ride.step = 3;
        gmSetNextMinor(8);
        AirRideSelect_PickRandomCourse();
    }
}

static inline void tryNext(void) {
    GmGlobal* g = gmGetGlobalP();
    if (ClearChecker_CheckForNewUnlocks(0) != 0) {
        g->air_ride.step = 8;
        gmSetNextMinor(0x20);
    } else {
        enterMain();
    }
}

static inline void reset(void) {
    GmGlobal* g = gmGetGlobalP();
    g->options.body_attack = 0;
    g->options.item_req = 0;
    g->options.vehicle_req = 0;
    g->options.trial_flag = 0;
    g->options.is_enable_events = 0;
    g->options.is_replay = 0;
    switch (gmGetGlobalP()->air_ride.mode) {
    case 0:
        break;
    case 1:
        g->options.rule = 4;
        g->options.laps = 3;
        g->options.boost = 0;
        g->options.enemy_req = 1;
        g->options.game_tempo = 1;
        g->options.time_limit = 0x78;
        g->options.hitpoint = 0;
        g->options.perma_death = 0;
        break;
    case 2:
        g->options.rule = 3;
        g->options.boost = 0;
        g->options.enemy_req = 0;
        g->options.game_tempo = 1;
        g->options.laps = 0;
        g->options.time_limit = 0xB4;
        g->options.hitpoint = 0;
        g->options.perma_death = 0;
        break;
    }
    AirRide_CopySettingsToGame();
    AirRideSettings_StoreValues();
    gmClearRaceResult();
}

static inline void setup(s32 k) {
    GmGlobal* p = gmGetGlobalP();
    s32 i;
    p->options.is_replay = 1;
    for (i = 0; i < 4; i++) {
        if (i == k) {
            p->views[i].flag = 3;
        } else {
            p->views[i].flag = 0;
        }
    }
}

void AirRide_MajorExit(void) {
    GmGlobal* g = gmGetGlobalP();
    s32 buttons;
    s8 menu;
    s8 state;

    if (gmGetSceneData()->mode_exit != 0) {
        return;
    }
    buttons = gmGetDirection();
    menu = (s32)lbNetIsLinked() == 1 ? 0x13 : 3;
    state = g->air_ride.step;
    switch (state) {
    case 0:
        enterMain();
        break;
    case 1:
        if (g->air_ride.prev_step == 2) {
            enterMain();
        } else if (g->air_ride.prev_step == 3) {
            CSS_airRide_ClearLoadingLeave();
            g->air_ride.step = 3;
            gmSetNextMinor(8);
        }
        break;
    case 2:
        if (buttons & 0x100) {
            CSS_airRide_SetLoadingLeave();
            g->air_ride.step = 3;
            gmSetNextMinor(8);
        } else if (buttons & 0x200) {
            gmSetNextMajor(menu);
            gmExitMajor();
        } else if (buttons & 0x10) {
            AirRideSettings_ClearLoadingLeave();
            g->air_ride.step = 1;
            gmSetNextMinor(3);
        }
        break;
    case 3:
        if (buttons & 0x1000) {
            gmClearSoundTestSong();
            gmSetIntroFade();
            g->air_ride.step = 4;
            gmSetNextMinor(0x12);
        } else if (buttons & 0x200) {
            if (gmIsAirRideCourseSelectOn()) {
                AirRideSelect_ClearLoadingLeave();
                g->air_ride.step = 2;
                gmSetNextMinor(6);
            } else {
                gmSetNextMajor(menu);
                gmExitMajor();
            }
        } else if (buttons & 0x10) {
            AirRideSettings_ClearLoadingLeave();
            g->air_ride.step = 1;
            gmSetNextMinor(3);
        }
        break;
    case 4:
        AirRide_CheckRaceFinishObjectives();
        g->air_ride.var_new_record = gmUpdateAirRideRecords();
        g->air_ride.var_new_record = 1;
        if (buttons & 0x100) {
            if (gmGetGlobalP()->air_ride.mode == 0) {
                setup(0);
                g->air_ride.step = 5;
                gmSetNextMinor(0x12);
            } else {
                reset();
                if (g->air_ride.var_new_record != 0) {
                    g->air_ride.var_new_record = 0;
                    g->air_ride.step = 7;
                    gmSetNextMinor(0x23);
                } else {
                    tryNext();
                }
            }
        } else if (buttons & 0x200) {
            if (gmGetGlobalP()->air_ride.mode == 0 || gmGetGlobalP()->air_ride.mode == 1) {
                GmGlobal* p = gmGetGlobalP();
                if (ClearChecker_CheckForNewUnlocks(0) != 0) {
                    p->air_ride.var_exit_after_unlocks = 1;
                    p->air_ride.step = 8;
                    gmSetNextMinor(0x20);
                } else {
                    gmSetNextMajor(menu);
                    gmExitMajor();
                }
            } else {
                reset();
                if (g->air_ride.var_new_record != 0) {
                    g->air_ride.var_new_record = 0;
                    g->air_ride.step = 7;
                    gmSetNextMinor(0x23);
                } else {
                    tryNext();
                }
            }
        } else if (buttons & 0x10) {
            reset();
            gmClearIntroFade();
            g->air_ride.step = 4;
            gmSetNextMinor(0x12);
        }
        break;
    case 5:
        gmSetReplay(0);
        if (buttons & 0x100) {
            AirRideResult_SetFadeFromWhite();
            g->air_ride.step = 6;
            gmSetNextMinor(0xB);
        }
        break;
    case 6:
        reset();
        if (gmGetGlobalP()->air_ride.mode == 0) {
            tryNext();
        } else if (g->air_ride.var_new_record != 0) {
            g->air_ride.var_new_record = 0;
            g->air_ride.step = 7;
            gmSetNextMinor(0x23);
        } else {
            tryNext();
        }
        break;
    case 7:
        if (gmGetNextMinor() == -1) {
            tryNext();
        }
        break;
    case 8:
        if (gmIsEndingPending(0) != 0) {
            g->air_ride.step = 9;
            gmSetNextMinor(0x1C);
        }
        if (gmGetNextMinor() == -1) {
            if (g->air_ride.var_exit_after_unlocks != 0) {
                g->air_ride.var_exit_after_unlocks = 0;
                gmSetNextMajor(menu);
                gmExitMajor();
            } else {
                enterMain();
            }
        }
        break;
    case 9:
        gmSetEndingShown(0);
        TitleScreen_SetSkipOpMovieFlag(0);
        gmSetNextMajor(2);
        gmExitMajor();
        break;
    }
    g->air_ride.prev_step = state;
}
