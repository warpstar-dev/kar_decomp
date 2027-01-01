#include "types.h"
#include "game/gmglobal.h"
#include "game/gmscene.h"
#include "game/lbaudio.h"
#include "game/lbnet.h"
#include "game/plclearchecker.h"
#include "game/gmclearchecker.h"
#include "game/gmracecommon.h"

void CityTrial_Init(void) {
    GmGlobal* g = gmGetGlobalP();
    GmCitySettings* s = &gmGetGlobalP()->city;
    s32 i;
    s32 j;
    u32 k;
    GmGlobalEntryAC8* c;

    gmLoadData();
    c = g->ply_desc;
    for (i = 0; i < 4; i++) {
        PlBlk24* p = &s->stats[i];
        switch (s->mode) {
        case 0:
            for (j = 0; j < 9; j++) {
                if (j != 8) {
                    p->a[j] = (-2.0f);
                } else {
                    p->a[j] = 0.0f;
                }
            }
            break;
        case 1:
            for (k = 0; k < 9; k++) {
                p->a[k] = 0.0f;
            }
            break;
        case 2:
            for (k = 0; k < 9; k++) {
                p->a[k] = 0.0f;
            }
            break;
        }
        if (s->from_debug_menu != 0) {
            s->is_bike[i] = c[i].is_bike;
            s->machine_kind[i] = c[i].machine_kind;
        } else {
            s->is_bike[i] = 0;
            s->machine_kind[i] = 1;
            c[i].rider_kind = 0;
        }
    }
    if (s->from_debug_menu == 0) {
        gmSelectRandomStadium();
    }
    gmInitStadiumState();
    gmClearRaceResult();
    if (s->mode != 1) {
        g->options.rule = 5;
        g->options.map = 9;
        g->options.bgm_override = 1;
        g->options.laps = 0;
        g->options.hitpoint = 1;
        g->options.perma_death = 0;
        g->options.boost = 0;
        g->options.body_attack = 1;
        g->options.enemy_req = 0;
        g->options.is_replay = 0;
        if (s->mode == 2) {
            g->options.rule = 6;
            g->options.map = 0x34;
            g->options.enemy_req = 0;
            g->options.item_req = 0;
            g->options.vehicle_req = 1;
            g->options.is_enable_events = 0;
        }
    }
}

void CityTrial_MajorEnter(void) {
    GmGlobal* g = gmGetGlobalP();
    if (g->city.mode != g->city.prev_mode) {
        CitySelect_InitSelectData();
        StadiumSelect_InitSelectData();
    }
    if (g->city.from_debug_menu != 0) {
        if (g->city.mode == 1) {
            CityTrial_ApplyStadiumDesc();
            gmSetIntroFade();
            g->city.step = 7;
            gmSetNextMinor(0x12);
        } else {
            gmSetIntroFade();
            g->city.step = 4;
            gmSetNextMinor(0x12);
        }
    } else {
        CityTrial_SelectFirstMinor(1);
    }
    g->city.prev_step = -1;
    g->city.var_exit_after_unlocks = 0;
    CityTrial_Init();
}

void CityTrial_SelectFirstMinor(s32 arg0) {
    GmGlobal* g = gmGetGlobalP();
    if (CityTrial_CheckToPlayTutorialMovie() == 1) {
        gmClearSoundTestSong();
        CityTrial_SetTutorialMovieShown();
        g->city.step = 0;
        gmSetNextMinor(0x19);
        return;
    }
    lbaudio_LoadInGameSoundBanks();
    g = gmGetGlobalP();
    if (g->city.mode == 1) {
        if (arg0 != 0) {
            StadiumSelect_SetLoadingLeave();
        } else {
            StadiumSelect_ClearLoadingLeave();
        }
        g->city.step = 2;
        gmSetNextMinor(0x15);
        return;
    }
    if (arg0 != 0) {
        CitySelect_SetLoadingLeave();
    } else {
        CitySelect_ClearLoadingLeave();
    }
    g->city.step = 3;
    gmSetNextMinor(0xA);
}

static inline void hA(void) {
    GmCitySettings* g = &gmGetGlobalP()->city;
    if (g->mode == 1) {
        StadiumSelect_ClearLoadingLeave();
        g->step = 2;
        gmSetNextMinor(0x15);
    } else {
        CitySelect_ClearLoadingLeave();
        g->step = 3;
        gmSetNextMinor(0xA);
    }
}

static inline void hB(void) {
    GmCitySettings* g = &gmGetGlobalP()->city;
    if (ClearChecker_CheckForNewUnlocks(2) != 0) {
        g->step = 0xA;
        gmSetNextMinor(0x22);
    } else {
        hA();
    }
}

static inline void hC(s8 id) {
    GmCitySettings* g = &gmGetGlobalP()->city;
    if (ClearChecker_CheckForNewUnlocks(2) != 0) {
        g->var_exit_after_unlocks = 1;
        g->step = 0xA;
        gmSetNextMinor(0x22);
    } else {
        gmSetNextMajor(id);
        gmExitMajor();
    }
}

static inline void initPlayers(void) {
    u8* p;
    GmCitySettings* s;
    s32 i;
    s = &gmGetGlobalP()->city;
    p = (u8*)s;
    for (i = 0; i < 4; i++) {
        plApplyStatBonus(i);
        plGetAllStats(i, ((GmCitySettings*)p)->stats); /* p walks the players: &stats[i] */
        s->is_bike[i] = plGetIsBike(i);
        s->machine_kind[i] = plGetMachineKind(i);
        p += sizeof(PlBlk24);
    }
}

void CityTrial_MajorExit(void) {
    GmCitySettings* g = &gmGetGlobalP()->city;
    s32 buttons;
    s8 state;
    s8 id;

    if (gmGetSceneData()->mode_exit != 0) {
        return;
    }
    buttons = gmGetDirection();
    id = ((s32)lbNetIsLinked() == 1) ? 0x13 : 3;
    state = g->step;
    switch (state) {
    case 0:
        hA();
        break;
    case 1:
        CitySelect_ClearLoadingLeave();
        g->step = 3;
        gmSetNextMinor(0xA);
        CityTrial_Init();
        break;
    case 2:
        if (buttons & 0x100) {
            CitySelect_SetLoadingLeave();
            g->step = 3;
            gmSetNextMinor(0xA);
        } else if (buttons & 0x200) {
            if (g->from_debug_menu != 0) {
                g->from_debug_menu = 0;
                gmSetNextMajor(0x10);
                gmExitMajor();
            } else {
                gmSetNextMajor(id);
                gmExitMajor();
            }
        }
        break;
    case 3:
        if (buttons & 0x1000) {
            gmClearSoundTestSong();
            if (g->mode == 1) {
                g->step = 6;
                gmSetNextMinor(0x11);
            } else {
                gmSetIntroFade();
                g->step = 4;
                gmSetNextMinor(0x12);
            }
        } else if (buttons & 0x200) {
            if (g->mode == 1) {
                StadiumSelect_ClearLoadingLeave();
                g->step = 2;
                gmSetNextMinor(0x15);
            } else {
                gmSetNextMajor(id);
                gmExitMajor();
            }
        } else if (buttons & 0x10) {
            CitySettings_ClearLoadingLeave();
            g->step = 1;
            gmSetNextMinor(5);
        }
        break;
    case 4:
        if (g->mode == 2) {
            CityTrial_AddMoveTimeTotal();
            hC(id);
        } else {
            CityTrial_CheckForNewUnlocks();
            if (buttons & 0x100) {
                initPlayers();
                g->step = 5;
                gmSetNextMinor(0x10);
            } else if (buttons & 0x200) {
                if (g->from_debug_menu != 0) {
                    g->from_debug_menu = 0;
                    gmSetNextMajor(0x10);
                    gmExitMajor();
                } else {
                    hC(id);
                }
            } else if (buttons & 0x10) {
                gmClearIntroFade();
                g->step = 4;
                gmSetNextMinor(0x12);
            }
        }
        break;
    case 5:
        g->step = 6;
        gmSetNextMinor(0x11);
        break;
    case 6:
        CityTrial_ApplyStadiumDesc();
        gmSetIntroFade();
        g->step = 7;
        gmSetNextMinor(0x12);
        break;
    case 7:
        if (buttons & 0x100) {
            if (gmAdvanceStadiumRound() != 0) {
                if (g->from_debug_menu != 0) {
                    g->from_debug_menu = 0;
                    gmSetNextMajor(0x10);
                    gmExitMajor();
                } else {
                    CityTrial_CheckStadiumObjectives();
                    g->var_new_record = gmUpdateStadiumRecord();
                    g->var_new_record = 1;
                    ResultScreen_SetFadeFromWhite();
                    g->step = 8;
                    gmSetNextMinor(0xD);
                }
            } else {
                CityTrial_ApplyStadiumDesc();
                gmClearIntroFade();
                g->step = 7;
                gmSetNextMinor(0x12);
            }
        } else if (buttons & 0x200) {
            if (g->from_debug_menu != 0) {
                g->from_debug_menu = 0;
                gmSetNextMajor(0x10);
                gmExitMajor();
            } else {
                hC(id);
            }
        } else if (buttons & 0x10) {
            gmInitStadiumState();
            CityTrial_ApplyStadiumDesc();
            gmClearIntroFade();
            g->step = 7;
            gmSetNextMinor(0x12);
        }
        break;
    case 8:
        if (buttons & 0x1000) {
            if (g->mode == 1) {
                if ((s32)lbNetIsLinked() == 0 && g->var_new_record != 0) {
                    g->var_new_record = 0;
                    g->step = 9;
                    gmSetNextMinor(0x25);
                } else {
                    CityTrial_Init();
                    hB();
                }
            } else {
                CityTrial_Init();
                hB();
            }
        }
        break;
    case 9:
        CityTrial_Init();
        if (gmGetNextMinor() == -1) {
            hB();
        }
        break;
    case 10:
        if (gmIsEndingPending(2) != 0) {
            g->step = 0xB;
            gmSetNextMinor(0x1E);
        }
        if (gmGetNextMinor() == -1) {
            if (g->var_exit_after_unlocks != 0) {
                g->var_exit_after_unlocks = 0;
                gmSetNextMajor(id);
                gmExitMajor();
            } else {
                hA();
            }
        }
        break;
    case 11:
        gmSetEndingShown(2);
        TitleScreen_SetSkipOpMovieFlag(0);
        gmSetNextMajor(2);
        gmExitMajor();
        break;
    }
    g->prev_step = state;
}

void CityTrial_ApplyStadiumDesc(void) {
    GmCitySettings* src = gmGetCityData();
    GmGlobal* g0 = gmGetGlobalP();
    GmGlobal* g;
    GmStadiumDesc* ents;
    gmLoadData();
    g = gmGetGlobalP();
    ents = gmGetDataAll()->stadium_desc;
    g->options.rule = ents[g0->stadium.kind].rule;
    g->options.map = ents[g0->stadium.kind].map;
    g->options.bgm_override = 1;
    g->options.laps = 1;
    g->options.hitpoint = ents[g0->stadium.kind].hitpoint;
    g->options.perma_death = ents[g0->stadium.kind].perma_death;
    g->options.boost = 0;
    g->options.body_attack = ents[g0->stadium.kind].body_attack;
    g->options.enemy_req = 1;
    g->options.item_req = 1;
    g->options.vehicle_req = 0;
    g->options.trial_flag = 0;
    g->options.game_tempo = 1;
    g->options.is_enable_events = 0;
    g->options.is_replay = 0;
    if (gmGetCityMode() == 0) {
        g->options.game_tempo = src->game_tempo;
    }
    if (src->from_debug_menu == 0) {
        g->options.time_limit = ents[g0->stadium.kind].time_limit;
    }
}

void gmInitStadiumState(void) {
    GmStadiumState* s = &gmGetGlobalP()->stadium;
    int i;
    s->round = 0;
    for (i = 0; i < 10; i++) s->score[0][i] = 0; /* all 5 x 2 */
    if (gmGetCurrentCityMode() == 0) s->var_stat_ofs = -2; else s->var_stat_ofs = 0;
}

s8 gmAdvanceStadiumRound(void) {
    GmStadiumState* s = &gmGetGlobalP()->stadium;
    s->round++;
    switch (gmGetRule()) {
    case 9:
        return s->round >= 2;
    case 11:
        return s->round >= 2;
    case 10:
    default:
        return 1;
    }
}
