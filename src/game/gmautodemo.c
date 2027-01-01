/* the title screen's auto-demo flow */
#include "types.h"
#include "sysdolphin/baselib/debug.h"
#include "dolphin/os/OSError.h"
#include "game/mnmenu.h"
#include "game/gmglobal.h"
#include "game/gmscene.h"

static inline void nextDemo(void) {
    GmGlobal* g = gmGetGlobalP();
    g->auto_demo.kind++;
    if (g->auto_demo.kind >= 4) {
        g->auto_demo.kind = 0;
    }
    switch (g->auto_demo.kind) {
    case 0:
    case 1:
    case 2:
    case 3:
        g->auto_demo.step = 0;
        gmSetNextMinor(0);
        break;
    case -1:
    default:
        OSReport("autodemo kind none.");
        __assert("gmautodemo.c", 0x341, "0");
        break;
    }
}

static inline void clearEntries(void) {
    GmGlobal* g;
    gmGetGlobalP();
    g = gmGetGlobalP();
    g->views[0].flag = 0;
    g->views[1].flag = 0;
    g->views[2].flag = 0;
    g->views[3].flag = 0;
    g->views[0].flag = 4;
}

void TitleScreen_MajorExit(void) {
    GmGlobal* g = gmGetGlobalP();
    GmGlobal* g2;
    u32 btn;
    s8 st;
    s32 i;

    gmGetSceneData();
    btn = gmGetDirection();
    st = g->auto_demo.step;
    switch (st) {
    case 0:
        if (btn & 0x100) {
            gmSetNextMajor(3);
            gmExitMajor();
        } else if (btn & 0x200) {
            g->auto_demo.kind = 0;
            TitleScreen_SetSkipOpMovieFlag(0);
            nextDemo();
        } else if (btn & 0x10) {
            switch (gmGetGlobalP()->auto_demo.kind) {
            case 0:
                gmGetGlobalP();
                gmSetAirRideMode(0);
                AirRide_InitDemoOptions();
                AirRide_CopySettingsToGame();
                TitleScreen_SetupDemoMachines();
                AirRide_RandomStageSelect();
                clearEntries();
                break;
            case 1:
                gmGetGlobalP();
                gmSetCityMode(0);
                CityTrial_Init();
                gmInitCityOptions();
                TitleScreen_SetupCityDemoMachines();
                clearEntries();
                break;
            case 2:
                gmGetGlobalP();
                gmSetAirRideMode(0);
                AirRide_InitDemoOptions();
                AirRide_CopySettingsToGame();
                TitleScreen_SetupDemoMachines();
                AirRide_RandomStageSelect();
                clearEntries();
                break;
            case 3:
                gmGetGlobalP();
                gmSetTopRideMode(0);
                for (i = 0; i < 4; i++) {
                    gmSetTopRidePlayerKind(i, 1);
                    gmSetTopRideColor(i, i);
                    gmSetTopRideHandicap(i, 1);
                    gmSetTopRidePort(i, i);
                    gmSetTopRideCpuLevel(i, 2);
                    gmSetTopRideMachine(i, 0);
                }
                TopRide_RandomStageSelect();
                gmInitTopRideDemoRaceInfo();
                break;
            case -1:
            default:
                OSReport("autodemo kind none.");
                __assert("gmautodemo.c", 0x306, "0");
                break;
            }
            g2 = gmGetGlobalP();
            switch (g2->auto_demo.kind) {
            case 0:
                g2->auto_demo.step = 1;
                gmClearIntroFade();
                gmSetNextMinor(0x12);
                break;
            case 1:
                g2->auto_demo.step = 1;
                gmClearIntroFade();
                gmSetNextMinor(0x12);
                break;
            case 2:
                g2->auto_demo.step = 1;
                gmClearIntroFade();
                gmSetNextMinor(0x12);
                break;
            case 3:
                g2->auto_demo.step = 1;
                gmSetNextMinor(0x13);
                break;
            case -1:
            default:
                OSReport("autodemo kind none.");
                __assert("gmautodemo.c", 0x368, "0");
                break;
            }
        }
        break;
    case 1:
        if (btn & 0x100) {
            TitleScreen_SetSkipOpMovieFlag(1);
            nextDemo();
        } else if (btn & 0x200) {
            g2 = gmGetGlobalP();
            switch (g2->auto_demo.kind) {
            case 0:
                g2->auto_demo.step = 2;
                gmSetNextMinor(0x16);
                break;
            case 1:
                g2->auto_demo.step = 2;
                gmSetNextMinor(0x19);
                break;
            case 2:
                g2->auto_demo.step = 2;
                gmSetNextMinor(0x17);
                break;
            case 3:
                g2->auto_demo.step = 2;
                gmSetNextMinor(0x18);
                break;
            case -1:
            default:
                OSReport("autodemo kind none.");
                __assert("gmautodemo.c", 0x38C, "0");
                break;
            }
        }
        break;
    case 2:
        if (btn & 0x100) {
            TitleScreen_SetSkipOpMovieFlag(1);
            nextDemo();
        } else if (btn & 0x10) {
            g2 = gmGetGlobalP();
            switch (g2->auto_demo.kind) {
            case 0:
                TitleScreen_SetSkipOpMovieFlag(1);
                nextDemo();
                break;
            case 1:
                g2->auto_demo.step = 3;
                gmSetNextMinor(0x1A);
                break;
            case 2:
                TitleScreen_SetSkipOpMovieFlag(1);
                nextDemo();
                break;
            case 3:
                if ((gmIsRiderUnlocked(1) || fn_gmIsAirRideMovieUnlocked(1)) &&
                    (gmIsRiderUnlocked(2) || fn_gmIsAirRideMovieUnlocked(2)) &&
                    CityTrial_CheckLegendaryMachineUnlocked(4) && CityTrial_CheckLegendaryMachineUnlocked(8))
                {
                    g2->auto_demo.step = 3;
                    gmSetNextMinor(0x1B);
                } else {
                    TitleScreen_SetSkipOpMovieFlag(0);
                    nextDemo();
                }
                break;
            case -1:
            default:
                OSReport("autodemo kind none.");
                __assert("gmautodemo.c", 0x3BC, "0");
                break;
            }
        }
        break;
    case 3:
        if (btn & 0x100) {
            TitleScreen_SetSkipOpMovieFlag(1);
            nextDemo();
        } else if (btn & 0x10) {
            switch (gmGetGlobalP()->auto_demo.kind) {
            case 0:
                TitleScreen_SetSkipOpMovieFlag(1);
                nextDemo();
                break;
            case 1:
                TitleScreen_SetSkipOpMovieFlag(0);
                nextDemo();
                break;
            case 2:
                TitleScreen_SetSkipOpMovieFlag(1);
                nextDemo();
                break;
            case 3:
                TitleScreen_SetSkipOpMovieFlag(0);
                nextDemo();
                break;
            case -1:
            default:
                OSReport("autodemo kind none.");
                __assert("gmautodemo.c", 0x3E0, "0");
                break;
            }
        }
        break;
    }
    g->auto_demo.prev_step = st;
}
