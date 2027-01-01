/* The debug index menu: one page per kind of thing a rider can be given (DbCommon.dat name tables) and the clear-checker counters. */
#include "types.h"
#include "game/gmglobal.h"
#include "game/plclearcheckerlib.h"
#include "game/plclearchecker.h"
#include "game/plwork.h"
#include "game/rdstate.h"
#include "game/rider.h"
#include "game/lbdebug.h"
#include "game/mnmenu.h"

static LbDbgIndexMenu lbDbgIndexMenu;

void dbIndexMenuPrintAirRideCounters(void) {
    GmClearChecker0* cc;
    char** p;
    s32 i;
    s32 j;
    s32 val;

    cc = gmGetClearcheckerAirRideP();
    (void*)gmGetGlobalP();
    p = dbGetAirRideCounterLabels();
    for (i = 0; i < 9; i++) {
        dbSetCursor(lbDbgIndexMenu.menu, 0, i);
        dbPutString(lbDbgIndexMenu.menu, "%s", p[i]);
    }
    for (i = 1; i < 9; i++) {
        for (j = 0; j < 4; j++) {
            val = 0;
            if (plGetPKind(j) == 0 || (plGetPKind(j) == 1 && gmIsTimeAttackEnded())) {
                switch (i) {
                case 1:
                    val = gmGetRaceLap(j);
                    break;
                case 2:
                    val = plGetTotalTimeSpentAirborne(j);
                    break;
                case 3:
                    val = plGetEnemyDefeatTotal(j);
                    val += plGetSwallowNum(j);
                    break;
                case 4:
                    val = plGetSwallowNum(j);
                    break;
                case 5:
                    val = plGetEnemyDefeatNum(j, 0xf);
                    val += plGetEnemyDefeatNum(j, 0x15);
                    break;
                case 6:
                    val = plGetEnemyDefeatNum(j, 0x10);
                    break;
                case 7:
                    val = plGetRivalHitNum(j, 0x10);
                    break;
                case 8:
                    val = plGetSwordSwingNum(j);
                    break;
                }
            }
            dbSetCursor(lbDbgIndexMenu.menu, j * 7 + 0xb, i);
            dbPutString(lbDbgIndexMenu.menu, "%6d", val);
        }
        val = 0;
        switch (i) {
        case 1:
            val = cc->lap_total;
            break;
        case 2:
            val = cc->airborne_time_total;
            break;
        case 3:
            val = cc->enemy_defeat_total;
            break;
        case 4:
            val = cc->swallow_total;
            break;
        case 5:
            val = cc->star_shot_total;
            break;
        case 6:
            val = cc->spin_defeat_total;
            break;
        case 7:
            val = cc->spin_hit_total;
            break;
        case 8:
            break;
        }
        dbSetCursor(lbDbgIndexMenu.menu, j * 7 + 0xb, i);
        dbPutString(lbDbgIndexMenu.menu, "%6d", val);
    }
}

void dbIndexMenuPrintCityTrialCounters(void) {
    GmClearChecker2* cc;
    char** p;
    s32 i;
    s32 j;
    GmRaceState* g;
    u32 val;

    cc = gmGetClearcheckerCityP();
    g = &gmGetGlobalP()->race;
    p = dbGetCityTrialCounterLabels();
    for (i = 0; i < 0xb; i++) {
        dbSetCursor(lbDbgIndexMenu.menu, 0, i);
        dbPutString(lbDbgIndexMenu.menu, "%s", p[i]);
    }
    for (i = 1; i < 0xb; i++) {
        for (j = 0; j < 4; j++) {
            val = 0;
            if (plGetPKind(j) == 0 || (plGetPKind(j) == 1 && gmIsTimeAttackEnded())) {
                switch (i) {
                case 1:
                    val = 11.428572f * plGetTotalDistance(j) / 100.0f;
                    break;
                case 2:
                    val = plGetItemCollectTotal(j);
                    break;
                case 3:
                    val = plGetBoxCollectTotal(j);
                    break;
                case 4:
                    if (gmGetRule() == 0xd) {
                        val = g->score[j];
                    }
                    break;
                case 5:
                    if (gmGetRule() == 9) {
                        val = g->score[j];
                    }
                    break;
                case 6:
                    val = plGetFireworkKONum(j);
                    break;
                case 7:
                    val = plGetGoldSpikeKONum(j);
                    break;
                case 8:
                    val = plGetSensorBombKONum(j);
                    break;
                case 9:
                    if (gmGetRule() == 0xe) {
                        val = g->score[j];
                    }
                    break;
                case 10:
                    val = plGetTotalTimeSpentMoving(j);
                    break;
                }
            }
            dbSetCursor(lbDbgIndexMenu.menu, j * 7 + 0xb, i);
            dbPutString(lbDbgIndexMenu.menu, "%6d", val);
        }
        switch (i) {
        case 1:
            val = 11.428572f * cc->distance_total / 100.0f;
            break;
        case 2:
            val = cc->item_total;
            break;
        case 3:
            val = cc->box_total;
            break;
        case 4:
            val = cc->melee_score_total;
            break;
        case 5:
            val = cc->target_flight_score_total;
            break;
        case 6:
            val = cc->firework_ko_total;
            break;
        case 7:
            val = cc->gold_spike_ko_total;
            break;
        case 8:
            val = cc->sensor_bomb_ko_total;
            break;
        case 9:
            val = cc->derby_score_total;
            break;
        case 10:
            val = cc->move_time_total;
            break;
        }
        dbSetCursor(lbDbgIndexMenu.menu, j * 7 + 0xb, i);
        dbPutString(lbDbgIndexMenu.menu, "%6d", val);
    }
}

void dbIndexMenuPrint(void) {
    dbEraseAllText(lbDbgIndexMenu.menu);
    dbSetCursor(lbDbgIndexMenu.menu, 0, 0);
    switch (lbDbgIndexMenu.mode) {
    case 0: {
        char** c = dbGetCopyNames();
        dbPutString(lbDbgIndexMenu.menu, "%s", c[lbDbgIndexMenu.idx[0] + 1]);
    }
        break;
    case 1:
        dbPutString(lbDbgIndexMenu.menu, "%s", dbGetStatNames()[lbDbgIndexMenu.idx[1]]);
        break;
    case 2:
        dbPutString(lbDbgIndexMenu.menu, "%s", dbGetTrapNames()[lbDbgIndexMenu.idx[2]]);
        break;
    case 3:
        dbPutString(lbDbgIndexMenu.menu, "%s", dbGetMachineKindNames()[lbDbgIndexMenu.idx[3]]);
        break;
    case 4:
        dbPutString(lbDbgIndexMenu.menu, "%s", fn_dbGetVsNames()[lbDbgIndexMenu.idx[4]]);
        break;
    case 5:
        {
            u8 id = gmGetCurrentMajor();
            if (id == 4) {
                dbIndexMenuPrintAirRideCounters();
            } else if (id == 6) {
                dbIndexMenuPrintCityTrialCounters();
            }
        }
        break;
    }
}

static inline void stepAllRiders(void) {
    s32 i;
    for (i = 0; i < 5; i++) {
        HSD_GObj* rider = plGetRiderGObj(i);
        if (rider != NULL) {
            dbRiderDrawCycleA(rider);
        }
    }
}

/* The index menu's pad step for one port: X + D-pad up toggles the free movement of the port's rider, X + left / right
 * step the rider debug displays; in the index mode L + right / left step the page (mode), L + down / up the page's
 * entry, and L + A gives the entry (copy ability, patch, item, machine, legendary machine) to the port's rider. */
void dbIndexMenuInput(s32 port) {
    u32 hold = db_ButtonsDown(port);
    u32 trig = db_ButtonsPressed(port);
    u32 repeat = db_ButtonsRepeat(port);

    if ((hold & 0x400) && (trig & 8)) {
        s32 player = plGetFromControllerIndex(port);
        if (player != 5) {
            dbRiderToggleFreeMove(plGetRiderGObj(player));
        }
    }
    if ((hold & 0x400) && (trig & 2)) {
        stepAllRiders();
    }
    if ((hold & 0x400) && (trig & 1)) {
        s32 player = plGetFromControllerIndex(port);
        if (player != 5) {
            dbRiderDrawCycleB(plGetRiderGObj(player));
        }
    }
    if (dbIsModeIndex()) {
        if (!lbDbgIndexMenu.shown) {
            dbIndexMenuShow();
        }
        if (hold & 0x40) {
            s32 mode = lbDbgIndexMenu.mode;
            if (repeat & 2) {
                mode++;
                if (mode > 5) {
                    mode = 0;
                }
            } else if (repeat & 1) {
                mode--;
                if (mode < 0) {
                    mode = 5;
                }
            }
            lbDbgIndexMenu.mode = mode;
            switch (mode) {
            case 0:
                if (repeat & 4) {
                    lbDbgIndexMenu.idx[0]++;
                    if (lbDbgIndexMenu.idx[0] > COPYKIND_SHUFFLE) {
                        lbDbgIndexMenu.idx[0] = COPYKIND_NONE;
                    }
                } else if (repeat & 8) {
                    lbDbgIndexMenu.idx[0]--;
                    if (lbDbgIndexMenu.idx[0] < COPYKIND_NONE) {
                        lbDbgIndexMenu.idx[0] = COPYKIND_SHUFFLE;
                    }
                }
                if (trig & 0x100) {
                    s32 player = plGetFromControllerIndex(port);
                    if (player != 5 && plGetMachineGObj(player) != NULL) {
                        HSD_GObj* rider = plGetRiderGObj(player);
                        if (RiderGObj_CanPickUpCopy(rider)) {
                            if (lbDbgIndexMenu.idx[0] != COPYKIND_SHUFFLE) {
                                RiderGObj_GiveAbility(rider, lbDbgIndexMenu.idx[0]);
                            } else {
                                dbRiderStartCopyShuffle(rider);
                            }
                        }
                    }
                }
                break;
            case 1:
                if (repeat & 4) {
                    lbDbgIndexMenu.idx[1]++;
                    if (lbDbgIndexMenu.idx[1] > PLSTAT_ALL) {
                        lbDbgIndexMenu.idx[1] = 0;
                    }
                } else if (repeat & 8) {
                    lbDbgIndexMenu.idx[1]--;
                    if (lbDbgIndexMenu.idx[1] < 0) {
                        lbDbgIndexMenu.idx[1] = PLSTAT_ALL;
                    }
                }
                if (repeat & 0x300) {
                    s32 player = plGetFromControllerIndex(port);
                    if (player != 5) {
                        s32 n = (repeat & 0x100) ? 1 : -1;
                        if (lbDbgIndexMenu.idx[1] == PLSTAT_ALL) {
                            s32 i;
                            for (i = 0; i <= PLSTAT_HPMAX; i++) {
                                RiderGObj_GiveStat(plGetRiderGObj(player), i, n);
                            }
                        } else {
                            RiderGObj_GiveStat(plGetRiderGObj(player), lbDbgIndexMenu.idx[1], n);
                        }
                    }
                }
                break;
            case 2:
                if (repeat & 4) {
                    lbDbgIndexMenu.idx[2]++;
                    if (lbDbgIndexMenu.idx[2] > 3) {
                        lbDbgIndexMenu.idx[2] = 0;
                    }
                } else if (repeat & 8) {
                    lbDbgIndexMenu.idx[2]--;
                    if (lbDbgIndexMenu.idx[2] < 0) {
                        lbDbgIndexMenu.idx[2] = 3;
                    }
                }
                if (trig & 0x100) {
                    s32 player = plGetFromControllerIndex(port);
                    if (player != 5 && plGetMachineGObj(player) != NULL) {
                        HSD_GObj* rider = plGetRiderGObj(player);
                        if (RiderGObj_CanPickUpPowerup(rider)) {
                            RiderGObj_GivePowerup(rider, lbDbgIndexMenu.idx[2]);
                        }
                    }
                }
                break;
            case 3:
                if (repeat & 4) {
                    lbDbgIndexMenu.idx[3]++;
                    if (lbDbgIndexMenu.idx[3] > 25) {
                        lbDbgIndexMenu.idx[3] = 0;
                    }
                } else if (repeat & 8) {
                    lbDbgIndexMenu.idx[3]--;
                    if (lbDbgIndexMenu.idx[3] < 0) {
                        lbDbgIndexMenu.idx[3] = 25;
                    }
                }
                if (trig & 0x100) {
                    s32 player = plGetFromControllerIndex(port);
                    if (player != 5) {
                        dbSpawnMachine(player, lbDbgIndexMenu.idx[3]);
                    }
                }
                break;
            case 4:
                if (repeat & 4) {
                    lbDbgIndexMenu.idx[4]++;
                    if (lbDbgIndexMenu.idx[4] > 1) {
                        lbDbgIndexMenu.idx[4] = 0;
                    }
                } else if (repeat & 8) {
                    lbDbgIndexMenu.idx[4]--;
                    if (lbDbgIndexMenu.idx[4] < 0) {
                        lbDbgIndexMenu.idx[4] = 1;
                    }
                }
                if (trig & 0x100) {
                    s32 player = plGetFromControllerIndex(port);
                    HSD_GObj* machine = plGetMachineGObj(player);
                    if (machine != NULL) {
                        HSD_GObj* rider = plGetRiderGObj(player);
                        if (gmIsInCity() && Rider_GetKind(rider) == 0) {
                            dbMachineStartLegendaryAssembly(machine, lbDbgIndexMenu.idx[4], player);
                        }
                    }
                }
                break;
            case 5:
                break;
            }
        }
    } else if (lbDbgIndexMenu.shown) {
        dbIndexMenuHide();
    }
}

void fn_dbIndexMenuUpdate(void) {
}

void dbIndexMenuHide(void) {
    LbDbgIndexMenu* s = &lbDbgIndexMenu;
    if (s->menu != NULL) {
        s->menu->flags |= 0x40;
        s->menu->flags |= 0x80;
        s->shown = 0;
    }
}

void dbIndexMenuShow(void) {
    LbDbgIndexMenu* s = &lbDbgIndexMenu;
    if (s->menu != NULL) {
        s->menu->flags &= ~0x40;
        s->menu->flags &= ~0x80;
        s->shown = 1;
    }
}

static inline void hide(LbDbgIndexMenu* s) {
    if (lbDbgIndexMenu.menu != NULL) {
        lbDbgIndexMenu.menu->flags |= 0x40;
        lbDbgIndexMenu.menu->flags |= 0x80;
        s->shown = 0;
    }
}

static inline void setupWindow(DbgWin* menu) {
    GXColor bg = { 0x00, 0x00, 0x00, 0x40 };
    GXColor text = { 0xFF, 0xFF, 0xFF, 0xFF };

    menu->flags &= ~0x10;
    dbSetBGColor(lbDbgIndexMenu.menu, bg);
    dbSetTextColor(lbDbgIndexMenu.menu, text);
    dbSetCellSize(lbDbgIndexMenu.menu, 12.0f, 16.0f);
}

void dbIndexMenuInit(void) {
    LbDbgIndexMenu* s = &lbDbgIndexMenu;
    DbgWin* menu;

    s->mode = 0;
    s->idx[0] = -1;
    s->idx[1] = 9;
    s->idx[2] = 0;
    s->idx[4] = 0;
    menu = dbCreateTextWindow(0, 0, 0x14, 0x33, 0xB, dbIndexMenuPrint);
    lbDbgIndexMenu.menu = menu;
    if (menu != NULL) {
        setupWindow(menu);
        hide(s);
    }
}
