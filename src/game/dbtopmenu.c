#include "types.h"
#include "sysdolphin/baselib/synth.h"
#include "game/dbmenu.h"
#include "game/lbaudio.h"
#include "game/gmglobal.h"
#include "game/machine.h"
#include "game/mnmenu.h"
#include "game/lbdebug.h"
#include "game/camera.h"

struct HSD_GObj* dbMenuInitScene(void)
{
    struct HSD_GObj* gobj = dbInitWindows(8, 0x3D, 0, 0x1C, 1, 0x16);

    if (gobj != NULL) {
        dbMenuInit(0);
    }
    return gobj;
}

s32 dbSubMenuCallback(s32 ev)
{
    if (ev == 0) {
        lbaudio_PlayCancelSFX();
        dbMenuRequestClose(dbMenuGetCurrent());
    }
    return 0;
}

void dbRaceStorePlayers(void) {
    s32 a;
    u8 b;
    GmGlobal* g = gmGetGlobalP();
    GmGlobalEntryAC8* p = g->ply_desc;
    s32 i;
    s32 n;
    s32 c;

    for (i = 0; i < 4; i++) {
        PlayerDesc_Init(i);
        p[i].p_kind = dbMenuValues[20 + i];
        p[i].rider_kind = dbMenuValues[24 + i];
        p[i].color = dbMenuValues[36 + i];
        p[i].rumble = dbMenuValues[40 + i];
        p[i].handicap = 8;
        p[i].cpu_level = dbMenuValues[44 + i];
        vcSplitKind(dbMenuValues[32 + i], &a, &b);
        p[i].is_bike = a;
        p[i].machine_kind = b;
        p[i].ply = i;
    }

    n = g->options.player_num;
    for (i = 0; i < 4; i++) {
        if (p[i].p_kind == 4) {
            n++;
        } else if (i >= n) {
            p[i].p_kind = 4;
        }
    }

    c = 0;
    for (i = 0; i < 4; i++) {
        if (p[i].p_kind != 4) {
            c++;
        }
    }
    g->options.player_num = c;
}

static inline void setPads(void) {
    GmGlobalEntryBB8* pad = gmGetGlobalP()->views;
    s32 i;
    for (i = 0; i < 4; i++) {
        PlyViewDesc_Init(i);
        pad[i].flag = dbMenuValues[48 + i];
    }
}

s32 dbRaceNormalMenuCallback(s32 ev) {
    if (ev == 0) {
        lbaudio_PlayCancelSFX();
        dbMenuRequestClose(dbMenuGetCurrent());
    }
    if (ev == 6) {
        GmGlobal* g = gmGetGlobalP();
        gmInitOptions();
        g->options.player_num = dbMenuValues[3];
        g->options.map = dbMenuValues[4];
        g->options.bgm_override = dbMenuValues[5];
        g->options.rule = dbMenuValues[6];
        g->options.laps = dbMenuValues[7];
        g->options.time_limit = dbMenuValues[8];
        g->options.team_battle = dbMenuValues[9];
        g->options.team_attack = dbMenuValues[10];
        g->options.enemy_req = dbMenuValues[11];
        g->options.item_req = dbMenuValues[12];
        g->options.vehicle_req = dbMenuValues[13];
        g->options.trial_flag = dbMenuValues[14];
        g->options.hitpoint = dbMenuValues[15];
        g->options.boost = dbMenuValues[16];
        g->options.body_attack = dbMenuValues[17];
        g->options.is_play_music = dbMenuValues[18];
        g->options.map_debug = dbMenuValues[19];
        gmSetAirRideMode(0);
        dbRaceStorePlayers();
        setPads();
        g = gmGetGlobalP();
        g->air_ride.from_debug_menu = 1;
        lbaudio_PlayKetteiSFX();
        gmSetNextMajor(7);
        gmExitMinor();
        gmExitMajor();
    }
    return 0;
}

s32 dbRaceCitytrialMenuCallback(s32 ev) {
    if (ev == 0) {
        lbaudio_PlayCancelSFX();
        dbMenuRequestClose(dbMenuGetCurrent());
    }
    if (ev == 6) {
        GmGlobal* g = gmGetGlobalP();
        gmInitOptions();
        g->options.player_num = dbMenuValues[3];
        g->options.map = dbMenuValues[4];
        g->options.bgm_override = dbMenuValues[5];
        g->options.rule = dbMenuValues[6];
        g->options.laps = dbMenuValues[7];
        g->options.time_limit = dbMenuValues[8];
        g->options.team_battle = dbMenuValues[9];
        g->options.team_attack = dbMenuValues[10];
        g->options.enemy_req = dbMenuValues[11];
        g->options.item_req = dbMenuValues[12];
        g->options.vehicle_req = dbMenuValues[13];
        g->options.trial_flag = dbMenuValues[14];
        g->options.hitpoint = dbMenuValues[15];
        g->options.boost = dbMenuValues[16];
        g->options.body_attack = dbMenuValues[17];
        g->options.is_play_music = dbMenuValues[18];
        g->options.map_debug = dbMenuValues[19];
        gmSetAirRideMode(0);
        dbRaceStorePlayers();
        setPads();
        g = gmGetGlobalP();
        g->city.from_debug_menu = 1;
        g->options.bgm_override = 1;
        g->options.time_limit = dbMenuValues[53];
        g->options.is_enable_events = dbMenuValues[54];
        g->stadium.kind = dbMenuValues[59];
        lbaudio_PlayKetteiSFX();
        gmSetCityMode(0);
        gmSetNextMajor(6);
        gmExitMinor();
        gmExitMajor();
    }
    return 0;
}

s32 dbRaceStadiumMenuCallback(s32 ev) {
    if (ev == 0) {
        lbaudio_PlayCancelSFX();
        dbMenuRequestClose(dbMenuGetCurrent());
    }
    if (ev == 6) {
        GmGlobal* g = gmGetGlobalP();
        gmInitOptions();
        g->options.player_num = dbMenuValues[3];
        g->options.map = dbMenuValues[4];
        g->options.bgm_override = dbMenuValues[5];
        g->options.rule = dbMenuValues[6];
        g->options.laps = dbMenuValues[7];
        g->options.time_limit = dbMenuValues[8];
        g->options.team_battle = dbMenuValues[9];
        g->options.team_attack = dbMenuValues[10];
        g->options.enemy_req = dbMenuValues[11];
        g->options.item_req = dbMenuValues[12];
        g->options.vehicle_req = dbMenuValues[13];
        g->options.trial_flag = dbMenuValues[14];
        g->options.hitpoint = dbMenuValues[15];
        g->options.boost = dbMenuValues[16];
        g->options.body_attack = dbMenuValues[17];
        g->options.is_play_music = dbMenuValues[18];
        g->options.map_debug = dbMenuValues[19];
        gmSetAirRideMode(0);
        dbRaceStorePlayers();
        setPads();
        g = gmGetGlobalP();
        g->city.from_debug_menu = 1;
        g->options.bgm_override = 1;
        g->options.time_limit = dbMenuValues[53];
        g->options.is_enable_events = dbMenuValues[54];
        g->stadium.kind = dbMenuValues[59];
        lbaudio_PlayKetteiSFX();
        gmSetCityMode(1);
        gmSetNextMajor(6);
        gmExitMinor();
        gmExitMajor();
    }
    return 0;
}

/* The debug top menu (dbTopMenuItems) and its race, option and clear-checker pages: the callbacks of their item tables. */
s32 debug_openRace3DMode(s32 ev);
s32 debug_openRace2DMode(s32 ev);
s32 dbOptionModeOpen(s32 ev);
s32 dbClearcheckOpen(s32 ev);
s32 dbOptionHudSelect(s32 ev);
s32 dbSoundTestOpen(s32 ev);
s32 dbRumbleTestOpen(s32 ev);
s32 dbMovieTestOpen(s32 ev);
s32 dbMemCardTestOpen(s32 ev);
s32 dbEndingTestOpen(s32 ev);
s32 dbLanEmulateOpen(s32 ev);
s32 dbLanTestOpen(s32 ev);
s32 dbSyncTestOpen(s32 ev);
s32 dbRaceNormalOpen(s32 ev);
s32 dbRaceCitytrialOpen(s32 ev);
s32 dbRaceStadiumOpen(s32 ev);
s32 dbRaceNormalOpenKindSel(s32 ev);
s32 dbRaceNormalOpenRiderSel(s32 ev);
s32 dbRaceNormalOpenVehicleType(s32 ev);
s32 dbRaceNormalOpenPlColorSel(s32 ev);
s32 dbRaceNormalOpenRumbleSel(s32 ev);
s32 dbRaceNormalOpenCpuLvSel(s32 ev);
s32 dbRaceNormalOpenCameraFlag(s32 ev);
s32 dbRaceNormalStart(s32 ev);
s32 dbRaceCityOpenKindSel(s32 ev);
s32 dbRaceCityOpenRiderSel(s32 ev);
s32 dbRaceCityOpenVehicleKind(s32 ev);
s32 dbRaceCityOpenVehicleType(s32 ev);
s32 dbRaceCityOpenPlColorSel(s32 ev);
s32 dbRaceCityOpenRumbleSel(s32 ev);
s32 dbRaceCityOpenCpuLvSel(s32 ev);
s32 dbRaceCityOpenCameraFlag(s32 ev);
s32 dbRaceCityOpenStartposSel(s32 ev);
s32 dbRaceCitytrialStart(s32 ev);
s32 dbRaceStadiumStart(s32 ev);
s32 dbOptionSound(s32 ev);
s32 dbClearcheckAllFlagOn(s32 ev);

static char* dbVehicleTypeNameTable[26];

/* The values the pages edit (MenuItem.val); the start items copy them to GmGlobal. */
s32 dbMenuValues[60] = {
    0, 0, 2, 1, 0, 1, 0, 0, 60, 0, 0, 1,
    1, 1, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 1, 2, 3, 1, 1, 1, 1, 8, 8, 8, 8,
    1, 0, 0, 0, 4, 300, 1, 0, 0, 0, 0, 0,
};

static char* dbOffOnNameTable[2] = {
    "Off", "On",
};

MenuItem dbTopMenuItems[] = {
    { 0, NULL, "< Top Menu >" },
    { 1, debug_openRace3DMode, "Race3D Mode   >" },
    { 1, debug_openRace2DMode, "Race2D Mode   >" },
    { 1, dbOptionModeOpen, "Option Mode   >" },
    { 1, dbClearcheckOpen, "Clearcheck    >" },
    { 1, dbSoundTestOpen, "Sound Test    >" },
    { 1, dbRumbleTestOpen, "Rumble Test   >" },
    { 1, dbMovieTestOpen, "Movie Test    >" },
    { 1, dbMemCardTestOpen, "MemCard Test  >" },
    { 1, dbEndingTestOpen, "Ending Test   >" },
    { 1, dbLanEmulateOpen, "Lan Emulate   >" },
    { 1, dbLanTestOpen, "Lan Menu Test >" },
    { 1, dbSyncTestOpen, "Sync Test   >" },
    { 10 },
};

static MenuItem dbRaceModeMenuItems[] = {
    { 0, NULL, "< 3D Mode >" },
    { 1, dbRaceNormalOpen, "Normal    >" },
    { 1, dbRaceCitytrialOpen, "Citytrial >" },
    { 1, dbRaceStadiumOpen, "Stadium   >" },
    { 10 },
};

static char* dbBgmNameTable[68] = {
    "Music0", "Music1", "Music2", "Music3",
};

static char* dbRuleNameTable[22] = {
    "Lap", "Time", "Coin", "Freerun", "Timeattack", "Freecity", "Timecity", "Zeroyon", "Air Glider", "Sky Darts",
    "Flick Royal", "High Jump", "Just Goal", "Battle Royal", "Death Match", "Single Lap", "Single Time",
    "Coin Battle", "Dedede Match", "Dedede Royal", "Chicken", "Container",
};

static char* dbLapNumNameTable[100] = {
    "Default", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16", "17", "18",
    "19", "20", "21", "22", "23", "24", "25", "26", "27", "28", "29", "30", "31", "32", "33", "34", "35", "36",
    "37", "38", "39", "40", "41", "42", "43", "44", "45", "46", "47", "48", "49", "50", "51", "52", "53", "54",
    "55", "56", "57", "58", "59", "60", "61", "62", "63", "64", "65", "66", "67", "68", "69", "70", "71", "72",
    "73", "74", "75", "76", "77", "78", "79", "80", "81", "82", "83", "84", "85", "86", "87", "88", "89", "90",
    "91", "92", "93", "94", "95", "96", "97", "98", "99",
};

static MenuItem dbRaceNormalMenuItems[] = {
    { 0, NULL, "< Race Normal Mode >" },
    { 1, dbRaceNormalStart, "Race Start   >" },
    { 3, NULL, "Player Num   :", NULL, &dbMenuValues[3], 1.0f, 4.0f, 1.0f },
    { 2, NULL, "Stage Sel    :", NULL, &dbMenuValues[4], 0.0f, 59.0f },
    { 1, dbRaceNormalOpenKindSel, "Kind Sel     >" },
    { 1, dbRaceNormalOpenRiderSel, "Rider Sel    >" },
    { 1, dbRaceNormalOpenVehicleType, "Vehicle Type >" },
    { 1, dbRaceNormalOpenPlColorSel, "PlColor Sel  >" },
    { 1, dbRaceNormalOpenRumbleSel, "Rumble Sel   >" },
    { 1, dbRaceNormalOpenCpuLvSel, "Cpu Lv Sel   >" },
    { 1, dbRaceNormalOpenCameraFlag, "Camera flag  >" },
    { 2, NULL, "BGM Sel      :", dbBgmNameTable, &dbMenuValues[5], 0.0f, 68.0f },
    { 2, NULL, "BGM Flag     :", dbOffOnNameTable, &dbMenuValues[18], 0.0f, 2.0f },
    { 2, NULL, "Rule Sel     :", dbRuleNameTable, &dbMenuValues[6], 0.0f, 22.0f },
    { 2, NULL, "Lap Num      :", dbLapNumNameTable, &dbMenuValues[7], 0.0f, 99.0f },
    { 3, NULL, "Time Num     :", NULL, &dbMenuValues[8], 1.0f, 9999.0f, 10.0f },
    { 2, NULL, "Team Battle  :", dbOffOnNameTable, &dbMenuValues[9], 0.0f, 2.0f },
    { 2, NULL, "Team Attack  :", dbOffOnNameTable, &dbMenuValues[10], 0.0f, 2.0f },
    { 2, NULL, "Enemy Req    :", dbOffOnNameTable, &dbMenuValues[11], 0.0f, 2.0f },
    { 2, NULL, "Item Req     :", dbOffOnNameTable, &dbMenuValues[12], 0.0f, 2.0f },
    { 2, NULL, "Vehicle Req  :", dbOffOnNameTable, &dbMenuValues[13], 0.0f, 2.0f },
    { 2, NULL, "Trial Flag   :", dbOffOnNameTable, &dbMenuValues[14], 0.0f, 2.0f },
    { 2, NULL, "Hitpoint     :", dbOffOnNameTable, &dbMenuValues[15], 0.0f, 2.0f },
    { 3, NULL, "Boost        :", NULL, &dbMenuValues[16], 0.0f, 2.0f, 1.0f },
    { 2, NULL, "Bodyattack   :", dbOffOnNameTable, &dbMenuValues[17], 0.0f, 2.0f },
    { 2, NULL, "Map Debug    :", dbOffOnNameTable, &dbMenuValues[19], 0.0f, 2.0f },
    { 10 },
};

static char* dbStadiumNameTable[24] = {
    "Zeroyon1", "Zeroyon2", "Zeroyon3", "Zeroyon4", "AirGlider", "PointStrike", "HighJump", "BattleRoyal1",
    "BattleRoyal2", "DeathMatch1", "DeathMatch2", "DeathMatch3", "DeathMatch4", "DeathMatch5", "SingleRace1",
    "SingleRace2", "SingleRace3", "SingleRace4", "SingleRace5", "SingleRace6", "SingleRace7", "SingleRace8",
    "SingleRace9", "VsDedede",
};

static MenuItem dbRaceCitytrialMenuItems[] = {
    { 0, NULL, "< Race Citytrial Mode >" },
    { 1, dbRaceCitytrialStart, "Trial Start  >" },
    { 3, NULL, "Player Num   :", NULL, &dbMenuValues[3], 1.0f, 4.0f, 1.0f },
    { 2, NULL, "Stadium Sel  :", dbStadiumNameTable, &dbMenuValues[59], 0.0f, 24.0f },
    { 1, dbRaceCityOpenKindSel, "Kind Sel     >" },
    { 1, dbRaceCityOpenRiderSel, "Rider Sel    > X" },
    { 1, dbRaceCityOpenVehicleKind, "Vehicle Kind >" },
    { 1, dbRaceCityOpenVehicleType, "Vehicle Type >" },
    { 1, dbRaceCityOpenPlColorSel, "PlColor Sel  >" },
    { 1, dbRaceCityOpenRumbleSel, "Rumble Sel   >" },
    { 1, dbRaceCityOpenCpuLvSel, "Cpu Lv Sel   >" },
    { 1, dbRaceCityOpenCameraFlag, "Camera flag  >" },
    { 1, dbRaceCityOpenStartposSel, "Startpos Sel >" },
    { 3, NULL, "Time Num     :", NULL, &dbMenuValues[53], 1.0f, 9999.0f, 10.0f },
    { 2, NULL, "Enemy Req    :", dbOffOnNameTable, &dbMenuValues[11], 0.0f, 2.0f },
    { 2, NULL, "Item Req     :", dbOffOnNameTable, &dbMenuValues[12], 0.0f, 2.0f },
    { 2, NULL, "Vehicle Req  :", dbOffOnNameTable, &dbMenuValues[13], 0.0f, 2.0f },
    { 2, NULL, "Event Flag   :", dbOffOnNameTable, &dbMenuValues[54], 0.0f, 2.0f },
    { 10 },
};

static MenuItem dbRaceStadiumMenuItems[] = {
    { 0, NULL, "< Race Stadium Mode >" },
    { 1, dbRaceStadiumStart, "Stadium Start  >" },
    { 3, NULL, "Player Num   :", NULL, &dbMenuValues[3], 1.0f, 4.0f, 1.0f },
    { 2, NULL, "Stadium Sel  :", dbStadiumNameTable, &dbMenuValues[59], 0.0f, 24.0f },
    { 1, dbRaceCityOpenKindSel, "Kind Sel     >" },
    { 1, dbRaceCityOpenRiderSel, "Rider Sel    >" },
    { 1, dbRaceCityOpenVehicleKind, "Vehicle Kind >" },
    { 1, dbRaceCityOpenVehicleType, "Vehicle Type >" },
    { 1, dbRaceCityOpenPlColorSel, "PlColor Sel  >" },
    { 1, dbRaceCityOpenRumbleSel, "Rumble Sel   >" },
    { 1, dbRaceCityOpenCpuLvSel, "Cpu Lv Sel   >" },
    { 1, dbRaceCityOpenCameraFlag, "Camera flag  >" },
    { 3, NULL, "Time Num     :", NULL, &dbMenuValues[53], 1.0f, 9999.0f, 10.0f },
    { 2, NULL, "Enemy Req    :", dbOffOnNameTable, &dbMenuValues[11], 0.0f, 2.0f },
    { 2, NULL, "Item Req     :", dbOffOnNameTable, &dbMenuValues[12], 0.0f, 2.0f },
    { 10 },
};

static char* dbPlayerKindNameTable[5] = {
    "Human", "Cpu", "Demo  X", "Boss  X", "None",
};

static MenuItem dbRacePlayerKindMenuItems[] = {
    { 0, NULL, "< Player Kind >" },
    { 2, NULL, "1P :", dbPlayerKindNameTable, &dbMenuValues[20], 0.0f, 5.0f },
    { 2, NULL, "2P :", dbPlayerKindNameTable, &dbMenuValues[21], 0.0f, 5.0f },
    { 2, NULL, "3P :", dbPlayerKindNameTable, &dbMenuValues[22], 0.0f, 5.0f },
    { 2, NULL, "4P :", dbPlayerKindNameTable, &dbMenuValues[23], 0.0f, 5.0f },
    { 10 },
};

static char* dbRiderKindNameTable[3] = {
    "Kirby", "Dedede", "Metaknight",
};

static MenuItem dbRaceRiderKindMenuItems[] = {
    { 0, NULL, "< Rider Kind >" },
    { 2, NULL, "1P :", dbRiderKindNameTable, &dbMenuValues[24], 0.0f, 3.0f },
    { 2, NULL, "2P :", dbRiderKindNameTable, &dbMenuValues[25], 0.0f, 3.0f },
    { 2, NULL, "3P :", dbRiderKindNameTable, &dbMenuValues[26], 0.0f, 3.0f },
    { 2, NULL, "4P :", dbRiderKindNameTable, &dbMenuValues[27], 0.0f, 3.0f },
    { 10 },
};

static char* dbVehicleKindNameTable[2] = {
    "StarNormal", "KirbyWheel",
};

static MenuItem dbRaceVehicleKindMenuItems[] = {
    { 0, NULL, "< Vehicle Kind >" },
    { 2, NULL, "1P :", dbVehicleKindNameTable, &dbMenuValues[28], 0.0f, 2.0f },
    { 2, NULL, "2P :", dbVehicleKindNameTable, &dbMenuValues[29], 0.0f, 2.0f },
    { 2, NULL, "3P :", dbVehicleKindNameTable, &dbMenuValues[30], 0.0f, 2.0f },
    { 2, NULL, "4P :", dbVehicleKindNameTable, &dbMenuValues[31], 0.0f, 2.0f },
    { 10 },
};

static MenuItem dbRaceVehicleTypeMenuItems[] = {
    { 0, NULL, "< Vehicle Type >" },
    { 2, NULL, "1P :", dbVehicleTypeNameTable, &dbMenuValues[32], 0.0f, 26.0f },
    { 2, NULL, "2P :", dbVehicleTypeNameTable, &dbMenuValues[33], 0.0f, 26.0f },
    { 2, NULL, "3P :", dbVehicleTypeNameTable, &dbMenuValues[34], 0.0f, 26.0f },
    { 2, NULL, "4P :", dbVehicleTypeNameTable, &dbMenuValues[35], 0.0f, 26.0f },
    { 10 },
};

static MenuItem dbRacePlayerColorMenuItems[] = {
    { 0, NULL, "< Player Color >" },
    { 3, NULL, "1P :", NULL, &dbMenuValues[36], 0.0f, 7.0f, 1.0f },
    { 3, NULL, "2P :", NULL, &dbMenuValues[37], 0.0f, 7.0f, 1.0f },
    { 3, NULL, "3P :", NULL, &dbMenuValues[38], 0.0f, 7.0f, 1.0f },
    { 3, NULL, "4P :", NULL, &dbMenuValues[39], 0.0f, 7.0f, 1.0f },
    { 10 },
};

static MenuItem dbRacePlayerRumbleMenuItems[] = {
    { 0, NULL, "< Player Rumble >" },
    { 3, NULL, "1P :", NULL, &dbMenuValues[40], 0.0f, 1.0f, 1.0f },
    { 3, NULL, "2P :", NULL, &dbMenuValues[41], 0.0f, 1.0f, 1.0f },
    { 3, NULL, "3P :", NULL, &dbMenuValues[42], 0.0f, 1.0f, 1.0f },
    { 3, NULL, "4P :", NULL, &dbMenuValues[43], 0.0f, 1.0f, 1.0f },
    { 10 },
};

static MenuItem dbRacePlayerCpuLvMenuItems[] = {
    { 0, NULL, "< Player Cpu Lv >" },
    { 3, NULL, "1P :", NULL, &dbMenuValues[44], 0.0f, 8.0f, 1.0f },
    { 3, NULL, "2P :", NULL, &dbMenuValues[45], 0.0f, 8.0f, 1.0f },
    { 3, NULL, "3P :", NULL, &dbMenuValues[46], 0.0f, 8.0f, 1.0f },
    { 3, NULL, "4P :", NULL, &dbMenuValues[47], 0.0f, 8.0f, 1.0f },
    { 10 },
};

static char* dbCameraFlagNameTable[4] = {
    "Off", "On", "Live", "Replay",
};

static MenuItem dbRaceCameraFlagMenuItems[] = {
    { 0, NULL, "< Camera flag >" },
    { 2, NULL, "1P :", dbCameraFlagNameTable, &dbMenuValues[48], 0.0f, 4.0f, 1.0f },
    { 2, NULL, "2P :", dbCameraFlagNameTable, &dbMenuValues[49], 0.0f, 4.0f, 1.0f },
    { 2, NULL, "3P :", dbCameraFlagNameTable, &dbMenuValues[50], 0.0f, 4.0f, 1.0f },
    { 2, NULL, "4P :", dbCameraFlagNameTable, &dbMenuValues[51], 0.0f, 4.0f, 1.0f },
    { 10 },
};

static char* dbStartposNameTable[17] = {
    "Random", "0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15",
};

static MenuItem dbRaceStartposSelMenuItems[] = {
    { 0, NULL, "< Startpos Sel >" },
    { 2, NULL, "1P :", dbStartposNameTable, &dbMenuValues[55], 0.0f, 17.0f },
    { 2, NULL, "2P :", dbStartposNameTable, &dbMenuValues[56], 0.0f, 17.0f },
    { 2, NULL, "3P :", dbStartposNameTable, &dbMenuValues[57], 0.0f, 17.0f },
    { 2, NULL, "4P :", dbStartposNameTable, &dbMenuValues[58], 0.0f, 17.0f },
    { 10 },
};

static char* dbBoostNameTable[3] = {
    "None", "Low X", "Hi  X",
};

static char* dbSoundModeNameTable[4] = {
    "Mono", "Stereo", "Surround", "Dpl2",
};

static MenuItem dbOptionModeMenuItems[] = {
    { 0, NULL, "< Option Mode >" },
    { 2, NULL, "Boost Select :", dbBoostNameTable, &dbMenuValues[1], 0.0f, 3.0f },
    { 1, dbOptionHudSelect, "HUD Select   > X" },
    { 2, dbOptionSound, "Sound        :", dbSoundModeNameTable, &dbMenuValues[2], 0.0f, 4.0f },
    { 10 },
};

static MenuItem dbClearcheckMenuItems[] = {
    { 0, NULL, "< Clearcheck >" },
    { 1, dbClearcheckAllFlagOn, "All Flag On >" },
    { 10 },
};

s32 debug_openRace3DMode(s32 ev) {
    dbRaceNormalMenuItems[3].options = dbGetStageNames();
    if (ev == 1) {
        Menu* m = dbMenuGetCurrent();
        lbaudio_PlayKetteiSFX();
        debug_openSubMenu(m, dbRaceModeMenuItems, -0x3C, 0);
        dbMenuSetCallback(dbMenuGetCurrent(), dbSubMenuCallback);
    }
    return 0;
}

s32 debug_openRace2DMode(s32 ev) {
    if (ev == 1) {
        lbaudio_PlayKetteiSFX();
        gmSetNextMajor(8);
        gmExitMinor();
        gmExitMajor();
    }
    return 0;
}

s32 dbOptionModeOpen(s32 ev) {
    if (ev == 1) {
        Menu* m = dbMenuGetCurrent();
        lbaudio_PlayKetteiSFX();
        debug_openSubMenu(m, dbOptionModeMenuItems, -0x3C, 0);
        dbMenuSetCallback(dbMenuGetCurrent(), dbSubMenuCallback);
    }
    return 0;
}

s32 dbClearcheckOpen(s32 ev) {
    if (ev == 1) {
        Menu* m = dbMenuGetCurrent();
        lbaudio_PlayKetteiSFX();
        debug_openSubMenu(m, dbClearcheckMenuItems, -0x3C, 0);
        dbMenuSetCallback(dbMenuGetCurrent(), dbSubMenuCallback);
    }
    return 0;
}

s32 dbOptionHudSelect(s32 ev) {
    if (ev == 1) {
        lbaudio_PlayBeepSFX();
    }
    return 0;
}

s32 dbSoundTestOpen(s32 ev) {
    dbSoundTestLoadNameTable();
    if (ev == 1) {
        Menu* m = dbMenuGetCurrent();
        lbaudio_PlayKetteiSFX();
        debug_openSubMenu(m, dbSoundTestMenuItems, -0x3C, 0);
        dbMenuSetCallback(dbMenuGetCurrent(), dbSoundTestMenuCallback);
    }
    return 0;
}

s32 dbRumbleTestOpen(s32 ev) {
    if (ev == 1) {
        Menu* m = dbMenuGetCurrent();
        lbaudio_PlayKetteiSFX();
        debug_openSubMenu(m, dbRumbleTestMenuItems, -0x3C, 0);
        dbMenuSetCallback(dbMenuGetCurrent(), dbRumbleTestMenuCallback);
    }
    return 0;
}

s32 dbMovieTestOpen(s32 ev) {
    if (ev == 1) {
        Menu* m = dbMenuGetCurrent();
        lbaudio_PlayKetteiSFX();
        debug_openSubMenu(m, dbMovieTestMenuItems, -0x3C, 0);
        dbMenuSetCallback(dbMenuGetCurrent(), dbMovieTestMenuCallback);
    }
    return 0;
}

s32 dbMemCardTestOpen(s32 ev) {
    if (ev == 1) {
        Menu* m = dbMenuGetCurrent();
        lbaudio_PlayKetteiSFX();
        debug_openSubMenu(m, dbMemCardTestMenuItems, -0x3C, 0);
        dbMenuSetCallback(dbMenuGetCurrent(), dbMemCardTestMenuCallback);
    }
    return 0;
}

s32 dbEndingTestOpen(s32 ev) {
    if (ev == 1) {
        Menu* m = dbMenuGetCurrent();
        lbaudio_PlayKetteiSFX();
        debug_openSubMenu(m, dbEndingTestMenuItems, -0x3C, 0);
        dbMenuSetCallback(dbMenuGetCurrent(), dbMovieTestMenuCallback);
    }
    return 0;
}

s32 dbLanEmulateOpen(s32 ev) {
    if (ev == 1) {
        Menu* m = dbMenuGetCurrent();
        lbaudio_PlayKetteiSFX();
        debug_openSubMenu(m, dbLanEmulateMenuItems, -0x3C, 0);
        dbMenuSetCallback(dbMenuGetCurrent(), dbLanMenuCallback);
    }
    return 0;
}

s32 dbLanTestOpen(s32 ev) {
    if (ev == 1) {
        Menu* m = dbMenuGetCurrent();
        lbaudio_PlayKetteiSFX();
        debug_openSubMenu(m, dbLanTestMenuItems, -0x3C, 0);
        dbMenuSetCallback(dbMenuGetCurrent(), dbLanMenuCallback);
    }
    return 0;
}

s32 dbSyncTestOpen(s32 ev) {
    if (ev == 1) {
        Menu* m = dbMenuGetCurrent();
        lbaudio_PlayKetteiSFX();
        debug_openSubMenu(m, dbSyncTestMenuItems, -0x3C, 0);
        dbMenuSetCallback(dbMenuGetCurrent(), dbSyncTestMenuCallback);
    }
    return 0;
}

s32 dbRaceNormalOpen(s32 ev) {
    lbaudio_BuildHpsBasenameTable(dbGetBgmNameTable());
    if (ev == 1) {
        Menu* m = dbMenuGetCurrent();
        lbaudio_PlayKetteiSFX();
        debug_openSubMenu(m, dbRaceNormalMenuItems, -0x3C, 0);
        dbMenuSetCallback(dbMenuGetCurrent(), dbRaceNormalMenuCallback);
    }
    return 0;
}

s32 dbRaceCitytrialOpen(s32 ev) {
    if (ev == 1) {
        Menu* m = dbMenuGetCurrent();
        lbaudio_PlayKetteiSFX();
        debug_openSubMenu(m, dbRaceCitytrialMenuItems, -0x3C, 0);
        dbMenuSetCallback(dbMenuGetCurrent(), dbRaceCitytrialMenuCallback);
    }
    return 0;
}

s32 dbRaceStadiumOpen(s32 ev) {
    if (ev == 1) {
        Menu* m = dbMenuGetCurrent();
        lbaudio_PlayKetteiSFX();
        debug_openSubMenu(m, dbRaceStadiumMenuItems, -0x3C, 0);
        dbMenuSetCallback(dbMenuGetCurrent(), dbRaceStadiumMenuCallback);
    }
    return 0;
}

void* dbGetBgmNameTable(void) {
    return dbBgmNameTable;
}

s32 dbRaceNormalOpenKindSel(s32 ev) {
    if (ev == 1) {
        Menu* m = dbMenuGetCurrent();
        lbaudio_PlayKetteiSFX();
        debug_openSubMenu(m, dbRacePlayerKindMenuItems, -0x3C, 0);
        dbMenuSetCallback(dbMenuGetCurrent(), dbRaceNormalMenuCallback);
    }
    return 0;
}

s32 dbRaceNormalOpenRiderSel(s32 ev) {
    if (ev == 1) {
        Menu* m = dbMenuGetCurrent();
        lbaudio_PlayKetteiSFX();
        debug_openSubMenu(m, dbRaceRiderKindMenuItems, -0x3C, 0);
        dbMenuSetCallback(dbMenuGetCurrent(), dbRaceNormalMenuCallback);
    }
    return 0;
}

s32 dbRaceNormalOpenVehicleType(s32 ev) {
    dbCopyMachineKindNames(dbVehicleTypeNameTable);
    if (ev == 1) {
        Menu* m = dbMenuGetCurrent();
        lbaudio_PlayKetteiSFX();
        debug_openSubMenu(m, dbRaceVehicleTypeMenuItems, -0x3C, 0);
        dbMenuSetCallback(dbMenuGetCurrent(), dbRaceNormalMenuCallback);
    }
    return 0;
}

s32 dbRaceNormalOpenPlColorSel(s32 ev) {
    if (ev == 1) {
        Menu* m = dbMenuGetCurrent();
        lbaudio_PlayKetteiSFX();
        debug_openSubMenu(m, dbRacePlayerColorMenuItems, -0x3C, 0);
        dbMenuSetCallback(dbMenuGetCurrent(), dbRaceNormalMenuCallback);
    }
    return 0;
}

s32 dbRaceNormalOpenRumbleSel(s32 ev) {
    if (ev == 1) {
        Menu* m = dbMenuGetCurrent();
        lbaudio_PlayKetteiSFX();
        debug_openSubMenu(m, dbRacePlayerRumbleMenuItems, -0x3C, 0);
        dbMenuSetCallback(dbMenuGetCurrent(), dbRaceNormalMenuCallback);
    }
    return 0;
}

s32 dbRaceNormalOpenCpuLvSel(s32 ev) {
    if (ev == 1) {
        Menu* m = dbMenuGetCurrent();
        lbaudio_PlayKetteiSFX();
        debug_openSubMenu(m, dbRacePlayerCpuLvMenuItems, -0x3C, 0);
        dbMenuSetCallback(dbMenuGetCurrent(), dbRaceNormalMenuCallback);
    }
    return 0;
}

s32 dbRaceNormalOpenCameraFlag(s32 ev) {
    if (ev == 1) {
        Menu* m = dbMenuGetCurrent();
        lbaudio_PlayKetteiSFX();
        debug_openSubMenu(m, dbRaceCameraFlagMenuItems, -0x3C, 0);
        dbMenuSetCallback(dbMenuGetCurrent(), dbRaceNormalMenuCallback);
    }
    return 0;
}

s32 dbRaceNormalStart(s32 ev) {
    if (ev == 1) {
        GmGlobal* g = gmGetGlobalP();
        gmInitOptions();
        g->options.player_num = dbMenuValues[3];
        g->options.map = dbMenuValues[4];
        g->options.bgm_override = dbMenuValues[5];
        g->options.rule = dbMenuValues[6];
        g->options.laps = dbMenuValues[7];
        g->options.time_limit = dbMenuValues[8];
        g->options.team_battle = dbMenuValues[9];
        g->options.team_attack = dbMenuValues[10];
        g->options.enemy_req = dbMenuValues[11];
        g->options.item_req = dbMenuValues[12];
        g->options.vehicle_req = dbMenuValues[13];
        g->options.trial_flag = dbMenuValues[14];
        g->options.hitpoint = dbMenuValues[15];
        g->options.boost = dbMenuValues[16];
        g->options.body_attack = dbMenuValues[17];
        g->options.is_play_music = dbMenuValues[18];
        g->options.map_debug = dbMenuValues[19];
        gmSetAirRideMode(0);
        dbRaceStorePlayers();
        setPads();
        g = gmGetGlobalP();
        g->air_ride.from_debug_menu = 1;
        lbaudio_PlayKetteiSFX();
        gmSetNextMajor(7);
        gmExitMinor();
        gmExitMajor();
    }
    return 0;
}

s32 dbRaceCityOpenKindSel(s32 ev) {
    if (ev == 1) {
        Menu* m = dbMenuGetCurrent();
        lbaudio_PlayKetteiSFX();
        debug_openSubMenu(m, dbRacePlayerKindMenuItems, -0x3C, 0);
        dbMenuSetCallback(dbMenuGetCurrent(), dbRaceCitytrialMenuCallback);
    }
    return 0;
}

s32 dbRaceCityOpenRiderSel(s32 ev) {
    if (ev == 1) {
        Menu* m = dbMenuGetCurrent();
        lbaudio_PlayKetteiSFX();
        debug_openSubMenu(m, dbRaceRiderKindMenuItems, -0x3C, 0);
        dbMenuSetCallback(dbMenuGetCurrent(), dbRaceCitytrialMenuCallback);
    }
    return 0;
}

s32 dbRaceCityOpenVehicleKind(s32 ev) {
    if (ev == 1) {
        Menu* m = dbMenuGetCurrent();
        lbaudio_PlayKetteiSFX();
        debug_openSubMenu(m, dbRaceVehicleKindMenuItems, -0x3C, 0);
        dbMenuSetCallback(dbMenuGetCurrent(), dbRaceCitytrialMenuCallback);
    }
    return 0;
}

s32 dbRaceCityOpenVehicleType(s32 ev) {
    dbCopyMachineKindNames(dbVehicleTypeNameTable);
    if (ev == 1) {
        Menu* m = dbMenuGetCurrent();
        lbaudio_PlayKetteiSFX();
        debug_openSubMenu(m, dbRaceVehicleTypeMenuItems, -0x3C, 0);
        dbMenuSetCallback(dbMenuGetCurrent(), dbRaceCitytrialMenuCallback);
    }
    return 0;
}

s32 dbRaceCityOpenPlColorSel(s32 ev) {
    if (ev == 1) {
        Menu* m = dbMenuGetCurrent();
        lbaudio_PlayKetteiSFX();
        debug_openSubMenu(m, dbRacePlayerColorMenuItems, -0x3C, 0);
        dbMenuSetCallback(dbMenuGetCurrent(), dbRaceCitytrialMenuCallback);
    }
    return 0;
}

s32 dbRaceCityOpenRumbleSel(s32 ev) {
    if (ev == 1) {
        Menu* m = dbMenuGetCurrent();
        lbaudio_PlayKetteiSFX();
        debug_openSubMenu(m, dbRacePlayerRumbleMenuItems, -0x3C, 0);
        dbMenuSetCallback(dbMenuGetCurrent(), dbRaceCitytrialMenuCallback);
    }
    return 0;
}

s32 dbRaceCityOpenCpuLvSel(s32 ev) {
    if (ev == 1) {
        Menu* m = dbMenuGetCurrent();
        lbaudio_PlayKetteiSFX();
        debug_openSubMenu(m, dbRacePlayerCpuLvMenuItems, -0x3C, 0);
        dbMenuSetCallback(dbMenuGetCurrent(), dbRaceCitytrialMenuCallback);
    }
    return 0;
}

s32 dbRaceCityOpenCameraFlag(s32 ev) {
    if (ev == 1) {
        Menu* m = dbMenuGetCurrent();
        lbaudio_PlayKetteiSFX();
        debug_openSubMenu(m, dbRaceCameraFlagMenuItems, -0x3C, 0);
        dbMenuSetCallback(dbMenuGetCurrent(), dbRaceCitytrialMenuCallback);
    }
    return 0;
}

s32 dbRaceCityOpenStartposSel(s32 ev) {
    if (ev == 1) {
        Menu* m = dbMenuGetCurrent();
        lbaudio_PlayKetteiSFX();
        debug_openSubMenu(m, dbRaceStartposSelMenuItems, -0x3C, 0);
        dbMenuSetCallback(dbMenuGetCurrent(), dbRaceCitytrialMenuCallback);
    }
    return 0;
}

s32 dbRaceCitytrialStart(s32 ev) {
    if (ev == 1) {
        GmGlobal* g = gmGetGlobalP();
        gmInitOptions();
        g->options.player_num = dbMenuValues[3];
        g->options.map = dbMenuValues[4];
        g->options.bgm_override = dbMenuValues[5];
        g->options.rule = dbMenuValues[6];
        g->options.laps = dbMenuValues[7];
        g->options.time_limit = dbMenuValues[8];
        g->options.team_battle = dbMenuValues[9];
        g->options.team_attack = dbMenuValues[10];
        g->options.enemy_req = dbMenuValues[11];
        g->options.item_req = dbMenuValues[12];
        g->options.vehicle_req = dbMenuValues[13];
        g->options.trial_flag = dbMenuValues[14];
        g->options.hitpoint = dbMenuValues[15];
        g->options.boost = dbMenuValues[16];
        g->options.body_attack = dbMenuValues[17];
        g->options.is_play_music = dbMenuValues[18];
        g->options.map_debug = dbMenuValues[19];
        gmSetAirRideMode(0);
        dbRaceStorePlayers();
        setPads();
        g = gmGetGlobalP();
        g->city.from_debug_menu = 1;
        g->options.bgm_override = 1;
        g->options.time_limit = dbMenuValues[53];
        g->options.is_enable_events = dbMenuValues[54];
        g->stadium.kind = dbMenuValues[59];
        lbaudio_PlayKetteiSFX();
        gmSetCityMode(0);
        gmSetNextMajor(6);
        gmExitMinor();
        gmExitMajor();
    }
    return 0;
}

s32 dbRaceStadiumStart(s32 ev) {
    if (ev == 1) {
        GmGlobal* g = gmGetGlobalP();
        gmInitOptions();
        g->options.player_num = dbMenuValues[3];
        g->options.map = dbMenuValues[4];
        g->options.bgm_override = dbMenuValues[5];
        g->options.rule = dbMenuValues[6];
        g->options.laps = dbMenuValues[7];
        g->options.time_limit = dbMenuValues[8];
        g->options.team_battle = dbMenuValues[9];
        g->options.team_attack = dbMenuValues[10];
        g->options.enemy_req = dbMenuValues[11];
        g->options.item_req = dbMenuValues[12];
        g->options.vehicle_req = dbMenuValues[13];
        g->options.trial_flag = dbMenuValues[14];
        g->options.hitpoint = dbMenuValues[15];
        g->options.boost = dbMenuValues[16];
        g->options.body_attack = dbMenuValues[17];
        g->options.is_play_music = dbMenuValues[18];
        g->options.map_debug = dbMenuValues[19];
        gmSetAirRideMode(0);
        dbRaceStorePlayers();
        setPads();
        g = gmGetGlobalP();
        g->city.from_debug_menu = 1;
        g->options.bgm_override = 1;
        g->options.time_limit = dbMenuValues[53];
        g->options.is_enable_events = dbMenuValues[54];
        g->stadium.kind = dbMenuValues[59];
        lbaudio_PlayKetteiSFX();
        gmSetCityMode(1);
        gmSetNextMajor(6);
        gmExitMinor();
        gmExitMajor();
    }
    return 0;
}

s32 dbOptionSound(s32 ev) {
    s32 x;
    if (ev == 6) {
        dbMenuValues[2] = HSD_SynthGetSoundMode();
    }
    x = dbMenuValues[2];
    if (!(x != 1 && x != 0 && x != 2 && x != 3 && x != 4)) {
        HSD_SynthSetSoundMode(x);
    }
    return 0;
}

s32 dbClearcheckAllFlagOn(s32 ev) {
    if (ev == 1) {
        gmSetAllClearcheckerFlags();
        lbaudio_PlayKetteiSFX();
    }
    return 0;
}
