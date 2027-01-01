#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/objalloc.h"
#include "sysdolphin/baselib/archive.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/lobj.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/ifwork.h"
#include "game/lbdvd.h"
#include "game/mnmenu.h"
#include "game/gmglobal.h"
#include "game/plclearchecker.h"
#include "msl/string.h"
#include "game/lbarchive.h"
#include "game/mnglobal.h"
#include "game/lblight.h"
#include "game/iflib.h"
#include "game/gmmain.h"

static struct HSD_Archive* ifCommonArchive[2];
static struct HSD_Archive* ifScreenArchive; /* IfAll11s / 12s / 14s (menu 6, city mode 0, trial flag) or IfAll11 / 12 / 14 */
static struct HSD_Archive* ifCityCommonArchive; /* in City Trial: IfAll2c */
static struct HSD_Archive* ifCityScreenArchive; /* in City Trial: IfAll21 / 22 / 24 */
static struct HSD_Archive* ifStadiumCommonArchive; /* in a stadium: IfAll3c */
static struct HSD_Archive* ifStadiumScreenArchive; /* in a stadium: IfAll31 / 32 / 34 */
static struct HSD_Archive* STRUCT_BYTE4_COUNT_1805DD758;

IfWork* ifGetWork(void)
{
    return &ifWork;
}

struct HSD_Archive** ifGetCommonArchive(void)
{
    return ifCommonArchive;
}

struct HSD_Archive** ifGetScreenArchive(void)
{
    return &ifScreenArchive;
}
char ifAllFileNames[16][12] = {
    "IfAll1c.",
    "IfAll11s.",
    "IfAll12s.",
    "IfAll14s.",
    "IfAll11.",
    "IfAll12.",
    "IfAll14.",
    "IfAll2c.",
    "IfAll21.",
    "IfAll22.",
    "IfAll24.",
    "IfAll3c.",
    "IfAll31.",
    "IfAll32.",
    "IfAll34.",
    "IfAllTmp.",
};

void ifPreloadIfAll(void)
{
    lbDvd_CreatePreloadEntry(2, ifAllFileNames[0], 3, 3, 0, 1, 1, 0x40, 0);
}

#define LOAD(s) lbDvd_CreatePreloadEntry(2, (s), 4, 4, 0, 1, 3, 1, 0)

void ifPreloadIfAllArchives(s32 a, s32 b)
{
    char(*str)[12] = ifAllFileNames;

    if (gmGetCurrentMajor() == 6 && CityTrial_GetCityMode() == 0) {
        switch (a) {
        case 1:
            LOAD(str[1]);
            break;
        case 2:
            LOAD(str[2]);
            break;
        case 3:
        case 4:
            LOAD(str[3]);
            break;
        }
    } else {
        switch (a) {
        case 1:
            LOAD(str[4]);
            break;
        case 2:
            LOAD(str[5]);
            break;
        case 3:
        case 4:
            LOAD(str[6]);
            break;
        }
    }
    switch (b) {
    case 2:
        LOAD(str[7]);
        switch (a) {
        case 1:
            LOAD(str[8]);
            break;
        case 2:
            LOAD(str[9]);
            break;
        case 3:
        case 4:
            LOAD(str[10]);
            break;
        }
        break;
    case 3:
        LOAD(str[11]);
        switch (a) {
        case 1:
            LOAD(str[12]);
            break;
        case 2:
            LOAD(str[13]);
            break;
        case 3:
        case 4:
            LOAD(str[14]);
            break;
        }
        break;
    }
}

struct HSD_Archive** ifGetCityCommonArchive(void)
{
    return &ifCityCommonArchive;
}

struct HSD_Archive** ifGetCityScreenArchive(void)
{
    return &ifCityScreenArchive;
}

struct HSD_Archive** ifGetStadiumCommonArchive(void)
{
    return &ifStadiumCommonArchive;
}

struct HSD_Archive** ifGetStadiumScreenArchive(void)
{
    return &ifStadiumScreenArchive;
}

void ifShowAllPlayerPanels(void)
{
    IfWork* p = &ifWork;
    s32 i;
    s32 j;

    for (i = 0; i < 4; i++) {
        ifShowCityStats(i);
        ifShowBoost(i);
        ifShowSpeed(i);
        ifShowAbility(i);
        ifShowAbilityEfx(i);
        ifShowRanking(i);
        ifShowLapCount(i);
        for (j = 0; j < 3; j++) {
            ifRaceRecordShow(i, j);
        }
        for (j = 0; j < 5; j++) {
            ifShowPlyNum(i, j);
            ifShowPlyIcon(i, j);
        }
        ifShowLapRec(i);
        ifShowHp(i);
        ifShowWrongWay(i);
        ifShowWarningFall(i);
        ifShowReadyGo(i);
        ifShowFinalLap(i);
        for (j = 0; j < 32; j++) {
            ifShowEnemyAbility(i, j);
        }
        ifShowKeyLever(i);
        ifShowKeyBom(i);
        ifShowKeyPla(i);
        ifShowPlyNm(i);
        ifShowBoostCut(i);
        ifShowBoostBreak(i);
        ifShowWalkKby(i);
        ifShowDamage(i);
        ifShowRetire(i);
        ifShowDistance(i);
        for (j = 0; j < 32; j++) {
            ifShowBoxCt(i, j);
        }
        ifShowWarpstarCt();
        ifShowIgetCt(i);
        ifShowEventmarkCt(i);
        ifShowMapkirby4(i);
        ifShowSafe(i);
        ifShowOut(i);
        ifShowSignalGo(i);
        ifShowHeight(i);
        ifShowWidth(i);
        ifShowStIcon(i);
        ifShowScorePt(i);
        ifShowScorePs(i);
        ifShowScoreHj(i);
        ifShowScoreAg(i);
        ifShowLapPt(i);
        ifShowLapTen(i);
        ifShowDmIcon(i);
        ifShowLegendaryPieces(i);
    }
    ifShowTimer();
    for (j = 0; j < 4; j++) {
        ifShowCitymapEvent(j);
    }
    if (p->screen_split <= 1) {
        ifShowCourseLineMap();
        ifShowMmapstart();
        ifShowMap();
        ifShowMapbase();
    }
    if (p->screen_split <= 1 || p->screen_split == 2) {
        ifShowCitymap();
        for (i = 0; i < 5; i++) {
            ifShowMiniMapDot(i);
        }
    }
    ifShowRound();
    ifShowFrame();
    ifShowMapbase4();
    ifShowEventCt();
    ifShowCpGoal();
}

void ifHideAllPlayerPanels(void)
{
    IfWork* p = &ifWork;
    s32 i;
    s32 j;

    for (i = 0; i < 4; i++) {
        ifHideCityStats(i);
        ifHideBoost(i);
        ifHideSpeed(i);
        ifHideAbility(i);
        ifHideAbilityEfx(i);
        ifHideRanking(i);
        ifHideLapCount(i);
        for (j = 0; j < 3; j++) {
            ifRaceRecordHide(i, j);
        }
        for (j = 0; j < 5; j++) {
            ifHidePlyNum(i, j);
            ifHidePlyIcon(i, j);
        }
        ifHideLapRec(i);
        ifHideHp(i);
        ifHideWrongWay(i);
        ifHideWarningFall(i);
        ifHideReadyGo(i);
        ifHideFinalLap(i);
        for (j = 0; j < 32; j++) {
            ifHideEnemyAbility(i, j);
        }
        ifHideKeyLever(i);
        ifHideKeyBom(i);
        ifHideKeyPla(i);
        ifHidePlyNm(i);
        ifHideBoostCut(i);
        ifHideBoostBreak(i);
        ifHideWalkKby(i);
        ifHideDamage(i);
        ifHideRetire(i);
        ifHideDistance(i);
        for (j = 0; j < 32; j++) {
            ifHideBoxCt(i, j);
        }
        ifHideWarpstarCt();
        ifHideIgetCt(i);
        ifHideEventmarkCt(i);
        ifHideMapkirby4(i);
        ifHideSafe(i);
        ifHideOut(i);
        ifHideSignalGo(i);
        ifHideHeight(i);
        ifHideWidth(i);
        ifHideStIcon(i);
        ifHideScorePt(i);
        ifHideScorePs(i);
        ifHideScoreHj(i);
        ifHideScoreAg(i);
        ifHideLapPt(i);
        ifHideLapTen(i);
        ifHideDmIcon(i);
        ifHideLegendaryPieces(i);
    }
    ifHideTimer();
    for (j = 0; j < 4; j++) {
        ifHideCitymapEvent(j);
    }
    if (p->screen_split <= 1) {
        ifHideCourseLineMap();
        ifHideMmapstart();
        ifHideMap();
        ifHideMapbase();
    }
    if (p->screen_split <= 1 || p->screen_split == 2) {
        ifHideCitymap();
        for (i = 0; i < 5; i++) {
            ifHideMiniMapDot(i);
        }
    }
    ifHideRound();
    ifHideFrame();
    ifHideMapbase4();
    ifHideEventCt();
    ifHideCpGoal();
}

void fn_ifHideRoundUiWithRaceVariantToggle(void)
{
    ifHideAllPlayerPanels();
    if (gmGetCurrentMajor() == 4 && gmGetAirRideMode() == 2) {
        ifShowTimer();
    } else if (gmGetCurrentMajor() == 4 && gmGetAirRideMode() == 1) {
        ifShowTimer();
    } else {
        ifHideTimer();
    }
}

void ifHideRoundUiAndSharedPanels(void)
{
    s32 i;

    ifHideAllPlayerPanels();
    if (ifWork.screen_split <= 1 || (ifWork.screen_split == 4 && gmGetPlyViewNum() == 3)) {
        for (i = 0; i < 5; i++) {
            ifHideMiniMapDot(i);
        }
        ifHideCourseLineMap();
        ifHideMmapstart();
        ifHideCitymap();
        ifHideMap();
        ifHideMapbase();
    }
}

void ifShowRoundUiAndSharedPanels(void)
{
    s32 i;

    ifShowAllPlayerPanels();
    if (ifWork.screen_split <= 1 || (ifWork.screen_split == 4 && gmGetPlyViewNum() == 3)) {
        for (i = 0; i < 5; i++) {
            ifShowMiniMapDot(i);
        }
        ifShowCourseLineMap();
        ifShowMmapstart();
        ifShowCitymap();
        ifShowMap();
        ifShowMapbase();
    }
}

void ifEnableHudDraw(void)
{
    ifWork.draw_enabled = 1;
}

void ifDisableHudDraw(void)
{
    ifWork.draw_enabled = 0;
}

s32 ifIsHudDrawEnabled(void)
{
    return ifWork.draw_enabled;
}

#define IFALL_NAME(index) ifAllFileNames[(index)]

IfWork ifWork;
HSD_ObjAllocData ifData_alloc_data;
HSD_ObjAllocData ifCourseLineMap_alloc_data;

static inline HSD_GObj* mk_ct(void) { return GObj_Create(0x1B, 1, 0); }
void ifInit(void)
{
    HSD_GObj* gobj;
    s32 player;
    HSD_LObj* lobj;
    SceneDesc* scene_data;
    IfWork* ws;
    HSD_LightDesc* light_desc;

    ws = &ifWork;
    memset(ws, 0, sizeof(IfWork));

    switch ((s8) gmGetPlyViewNum()) {
    case 1:
        ws->screen_split = 1;
        break;
    case 2:
        ws->screen_split = 2;
        break;
    default:
        ws->screen_split = 4;
        break;
    }

    for (player = 0; player < 4; player++) {
        ws->player[player] = gmGetViewPly(player);
    }

    ifWork.draw_enabled = 1;
    lbArchive_LoadGameFile(ifCommonArchive, IFALL_NAME(0));
    lbArchive_LoadSections(ifCommonArchive[0], &scene_data, "ScInfGpanel_scene_data", 0);
    ifWork.gpanel_scene_data = scene_data;

    HSD_ObjAllocInit(&ifData_alloc_data, 0xE4, 4);
    HSD_ObjAllocInit(&ifCourseLineMap_alloc_data, 0x600, 4);

    ifInitPlayerHUD();
    ifInitIndicatorHUD();

    {
        IfWork* const w = &ifWork;
        light_desc = w->gpanel_scene_data->lights[0]->desc;
        gobj = mk_ct();
        lobj = HSD_LObjLoadDesc(light_desc);
        GObj_AddObject(gobj, HSD_GObj_LightKind, lobj);
        GObj_SetupGXLink(gobj, HSD_GObj_LObjCallback, 0x11, 1);
        w->light = gobj;
    }
}

void ifLoadHUDFile(void) {
    char(*m)[12] = ifAllFileNames;
    HSD_Archive** x = &ifScreenArchive;
    HSD_Archive** y;

    if (gmGetCurrentMajor() == 6 && CityTrial_GetCityMode() == 0 && gmIsInCity() == 1) {
        switch (ifWork.screen_split) {
        case 1:
            lbArchive_LoadGameFile(x, m[1]);
            break;
        case 2:
            lbArchive_LoadGameFile(x, m[2]);
            break;
        default:
            lbArchive_LoadGameFile(x, m[3]);
            break;
        }
    } else {
        switch (ifWork.screen_split) {
        case 1:
            lbArchive_LoadGameFile(x, m[4]);
            break;
        case 2:
            lbArchive_LoadGameFile(x, m[5]);
            break;
        default:
            lbArchive_LoadGameFile(x, m[6]);
            break;
        }
    }
    ifLoadBoostSceneModels();
    ifLoadSpeedSceneModels();
    ifIndexTimerSymbols();
    ifIndexPlyNumSymbols();
    ifIndexPlIconSymbols();
    ifIndexAbilitySymbols();
    ifLoadAbilityEfxSceneModels();
    ifInitHPHUD();
    ifIndexWarningFallSymbol();
    ifInitReadyGo();
    ifIndexMapPlySymbol();
    ifLoadMmapstartSceneModels();
    ifLoadCitymapSceneModels();
    ifLoadCitymapEventSceneModels();
    ifLoadMapbaseSceneModels();
    ifLoadKeyLeverSceneModels();
    ifLoadKeyBomSceneModels();
    ifLoadKeyPlaSceneModels();
    ifLoadPlyNmSceneModels();
    ifLoadFrameSceneModels();
    ifLoadGposSceneModels();
    ifLoadBoostCutSceneModels();
    ifLoadBoostBreakSceneModels();
    ifIndexWalkKirbySymbol();
    ifLoadDamageSceneModels();
    ifLoadRetireSceneModels();
    ifLoadPauseCtSceneModels();
    ifLoadPausePmCtSceneModels();
    ifLoadPauseGaugeCtSceneModels();
    if (gmGetCurrentMajor() != 6 || CityTrial_GetCityMode() != 0 || gmIsInCity() != 1) {
        ifLoadRankingSceneModels();
        ifLoadLapCountSceneModels();
        ifLoadLapTimeSceneModels();
        ifLoadLapRecSceneModels();
        ifLoadWrongWaySceneModels();
        ifLoadFinalLapSceneModels();
        ifLoadMapSceneModels();
        ifLoadEnemyAbilitySceneModels();
        ifLoadMapbase4SceneModels();
        ifLoadMapkirby4SceneModels();
        ifLoadPauseSceneModels();
        ifLoadCpGoalSceneModels();
        ifLoadReplaySceneModels();
        ifLoadDistanceSceneModels();
    }
    if (gmGetCurrentMajor() == 4) {
        if (gmGetAirRideMode() == 2) {
            ifLoadResultFreeSceneModels();
        }
        if (gmGetAirRideMode() == 1) {
            ifLoadResultTimeScoreSceneModels();
            ifLoadResultTimeNewSceneModels();
        }
    }
    if (gmIsInCity() == 1) {
        lbArchive_LoadGameFile(&ifCityCommonArchive, m[7]);
        y = &ifCityScreenArchive;
        switch (ifWork.screen_split) {
        case 1:
            lbArchive_LoadGameFile(y, m[8]);
            break;
        case 2:
            lbArchive_LoadGameFile(y, m[9]);
            break;
        default:
            lbArchive_LoadGameFile(y, m[10]);
            break;
        }
        ifLoadBoxCtSceneModels();
        ifCreateWarpstarCt();
        ifLoadIgetCtSceneModels();
        ifLoadEventCtSceneModels();
        ifLoadEventmarkCtSceneModels();
        ifIndexLegendaryPiecesSymbols();
        ifLoadSisCitytrialData();
        ifCreateEventTextCanvas();
    }
    if (gmIsInStadium() == 1) {
        lbArchive_LoadGameFile(&ifStadiumCommonArchive, m[11]);
        y = &ifStadiumScreenArchive;
        switch (ifWork.screen_split) {
        case 1:
            lbArchive_LoadGameFile(y, m[12]);
            break;
        case 2:
            lbArchive_LoadGameFile(y, m[13]);
            break;
        default:
            lbArchive_LoadGameFile(y, m[14]);
            break;
        }
        ifLoadRoundSceneModels();
        ifLoadSafeSceneModels();
        ifLoadOutSceneModels();
        ifLoadSignalGoSceneModels();
        ifLoadHeightSceneModels();
        ifLoadWidthSceneModels();
        ifLoadStIconSceneModels();
        ifLoadScorePtSceneModels();
        ifLoadScorePsSceneModels();
        ifLoadScoreHjSceneModels();
        ifLoadScoreAgSceneModels();
        ifLoadLapPtSceneModels();
        ifLoadLapTenSceneModels();
        ifLoadDmIconSceneModels();
    }
}

void ifInitMap(void) {
    IfWork* p = &ifWork;

    if ((s32)gmGetGlobalP()->options.map == 0x35) {
        return;
    }
    if (p->screen_split <= 1 || (p->screen_split == 4 && gmGetPlyViewNum() == 3)) {
        ifInitMapCamera();
        ifInitMapDotsCamera();
        ifCreateMapbase();
        if (gmIsInCity() == 1) {
            ifCreateMiniMap();
        } else if (gmIsAirRideCourse() == 1) {
            ifCreateMap();
        } else {
            if (gmIsInStadium() == 1) {
                switch (gmGetCurrentStadiumGroup()) {
                case 1:
                case 2:
                case 3:
                case 4:
                case 5:
                case 7:
                    return;
                case 6:
                    break;
                }
            }
            ifCreateCourseLineMap(p->screen_split);
        }
        if (gmIsInCity() == 0) {
            ifCreateMmapstart();
        }
        ifCreateAllMiniMapDot();
    } else {
        ifCreateFrame();
        if (gmIsInCity() == 0) {
            if (gmIsInStadium() == 1) {
                switch (gmGetCurrentStadiumGroup()) {
                case 0:
                case 6:
                    break;
                default:
                    return;
                }
            }
            ifCreateMapbase4();
            ifCreateAllMapkirby4();
        } else if ((s32)p->screen_split == 2) {
            ifInitMapCamera();
            ifInitMapDotsCamera();
            ifCreateMiniMap();
            ifCreateAllMiniMapDot();
        }
    }
}

void ifCreateRoundUiForRule(void)
{
    s8 slot;
    s8 player;
    IfWork* work = &ifWork;

    if ((s8) gmIsReplay() == 1) {
        ifCreateReplayUi();
        return;
    }
    if ((s8) gmIsTitleMode() != 0) {
        fn_ifCreateTitleDemoUi();
        return;
    }

    for (player = 0; player < 4; player++) {
        if (plIsViewOn(player) != 0) {
            slot = work->player[(s8)player];
            if (slot != -1) {
                s8 view = plGetViewIndex(player);
                ifInitPromptCamera(player, view);
                ifCreateCityStats(slot, player);
            }
        }
    }

    if (work->screen_split >= 2) {
        ifCreatePlyViewPos();
    }

    switch ((s8) gmGetRule()) {
    case 7:
    case 15:
        ifInitMap();
        for (player = 0; player < 4; player++) {
            if (plIsViewOn(player) != 0) {
                slot = work->player[(s8)player];
                if (slot != -1) {
                    ifCreatePlacementNumberElement(slot, player);
                }
            }
        }
        break;
    case 13:
        for (player = 0; player < 4; player++) {
            ifCreateStIcon(work->player[(s8)player], player);
        }
        break;
    case 0:
        ifInitMap();
        for (player = 0; player < 4; player++) {
            if (plIsViewOn(player) != 0) {
                slot = work->player[(s8)player];
                if (slot != -1) {
                    ifCreatePlacementNumberElement(slot, player);
                    ifCreateLapNumElement(slot, player);
                    if (work->screen_split <= 1) {
                        ifCreateLapRec(slot, player);
{ s32 index;
                        for (index = 0; index < 3; index++) {
                            ifRaceRecordCreate(slot, player, index);
                        }}
                    }
                }
            }
        }
        break;
    case 1:
        ifInitMap();
        for (player = 0; player < 4; player++) {
            if (plIsViewOn(player) != 0) {
                slot = work->player[(s8)player];
                if (slot != -1) {
                    ifCreatePlacementNumberElement(slot, player);
                    ifCreateDistance(slot, player);
                }
            }
        }
        break;
    case 3:
        ifInitMap();
        for (player = 0; player < 4; player++) {
            if (plIsViewOn(player) != 0) {
                slot = work->player[(s8)player];
                if (slot != -1) {
                    ifCreateLapNumElement(slot, player);
                    if (work->screen_split <= 1) {
                        ifCreateLapRec(slot, player);
{ s32 index;
                        for (index = 0; index < 3; index++) {
                            ifRaceRecordCreate(slot, player, index);
                        }}
                    }
                }
            }
        }
        break;
    case 4:
        ifInitMap();
        for (player = 0; player < 4; player++) {
            if (plIsViewOn(player) != 0) {
                slot = work->player[(s8)player];
                if (slot != -1) {
                    ifCreateLapNumElement(slot, player);
                    if (work->screen_split <= 1) {
                        ifCreateLapRec(slot, player);
{ s32 index;
                        for (index = 0; index < 3; index++) {
                            ifRaceRecordCreate(slot, player, index);
                        }}
                    }
                }
            }
        }
        break;
    case 9:
        ifInitMap();
        for (player = 0; player < 4; player++) {
            if (work->player[(s8)player] != -1) {
                Game_CreateTargetFlightPointsTotalElement(player);
            }
        }
        break;
    case 11:
        ifInitMap();
        for (player = 0; player < 4; player++) {
            if (work->player[(s8)player] != -1) {
                Game_CreateLapPt(player);
            }
        }
        break;
    case 5:
        ifInitMap();
        for (player = 0; player < 4; player++) {
            if (work->player[(s8)player] != -1) {
                Game_CreateLegendaryPiecesPositionModel(player);
            }
        }
        break;
    case 6:
        ifInitMap();
        break;
    case 14:
        ifInitMap();
        for (player = 0; player < 4; player++) {
            if (work->player[(s8)player] != -1) {
                Game_CreateDmIcon(player);
            }
        }
        break;
    case 8:
        ifInitMap();
        break;
    default:
        break;
    }

    ifCreateTimer();
    for (player = 0; player < 4; player++) {
        if (plIsViewOn(player) != 0) {
            slot = work->player[(s8)player];
            if (slot != -1) {
                ifCreateSpeedometerInner(slot, player);
                ifCreateSpeedometerOuter(slot, player);
                ifCreateAllPlyNum(slot, player);
                ifCreateAllPlIcons(slot, player);
                if (gmIsDamageEnabled() != 0) {
                    ifCreateHPBar(slot, player);
                }
                if (work->screen_split >= 2) {
                    ifCreatePlyNm(slot, player);
                }
            }
        }
    }
}

void Game_CreateReadyGoElement(s32 idx) {
    IfWork* p = &ifWork;
    if (plIsViewOn(idx) != 0) {
        s32 v = p->player[idx];
        if (v != -1) {
            ifCreateReadyGoElement(v, idx, 0);
        }
    }
}

void Game_CreateWrongWay(s32 player) {
    s32 idx;
    IfWork* p;

    if (gmGetCurrentMajor() != 6 || CityTrial_GetCityMode() != 0 || gmIsInCity() != 1) {
        p = &ifWork;
        if (p->player[0] == player) {
            idx = 0;
        } else if (p->player[1] == player) {
            idx = 1;
        } else if (p->player[2] == player) {
            idx = 2;
        } else if (p->player[3] == player) {
            idx = 3;
        } else {
            idx = -1;
        }
        if (plIsViewOn(idx) != 0) {
            ifCreateWrongWay(player, idx);
        }
    }
}

void Game_CreateFinalLap(s32 player) {
    s32 idx;
    IfWork* p;

    if (gmGetCurrentMajor() != 6 || CityTrial_GetCityMode() != 0 || gmIsInCity() != 1) {
        p = &ifWork;
        if (p->player[0] == player) {
            idx = 0;
        } else if (p->player[1] == player) {
            idx = 1;
        } else if (p->player[2] == player) {
            idx = 2;
        } else if (p->player[3] == player) {
            idx = 3;
        } else {
            idx = -1;
        }
        if (plIsViewOn(idx) != 0) {
            ifCreateFinalLap(player, idx);
        }
    }
}

void Game_CreateRound(s8 kind) {
    ifCreateRound(kind);
}

void Game_SetMapkirby4RateLimits(void) {
    ifSetMapkirby4RateLimits();
}

void ifCreatePauseAll(s32 port) {
    s32 i;
    s32 v;
    s32 j;
    IfWork* p = &ifWork;

    if (gmGetCurrentMajor() == 4 || gmGetCurrentMajor() == 7) {
        if (gmGetAirRideMode() == 2) {
            ifCreateResultFree(port);
            return;
        }
        ifCreatePause(port);
        return;
    }
    ifCreatePauseCt(port);
    if (CityTrial_GetCityMode() == 0 && Pause_CheckStatsUnlocked() != 0) {
        for (i = 0; i < 4; i++) {
            if (plIsViewOn(i) != 0) {
                v = p->player[i];
                if (v != -1) {
                    ifCreateStatChart(v, i);
                    for (j = 0; j < 9; j++) {
                        ifCreatePauseGaugeCt(v, i, j);
                    }
                }
            }
        }
    }
}

void ifUnpause(void) {
    if (DbIsExpoBuild != 0) {
        ifDestroyPause();
        return;
    }
    if (gmIsInCity() == 0 && gmIsInStadium() == 0) {
        if (gmGetAirRideMode() == 2) {
            ifDestroyResultFree();
            return;
        }
        ifDestroyPause();
        return;
    }
    ifDestroyPauseCt();
    ifRemovePauseHUD();
    ifDestroyAllStatCharts();
}

void ifCreateReplayUi(void) {
    s32 i;

    ifCreateReplay();
    for (i = 0; i < 4; i++) {
        plGetCameraFlag(i);
    }
}

void fn_ifCreateTitleDemoUi(void) {
    s32 i;

    for (i = 0; i < 4; i++) {
        if (plGetCameraFlag(i) != 4) {
            plGetCameraFlag(i);
        }
    }
}

void Game_CreateRetire(s32 player) {
    s32 idx;
    IfWork* p = &ifWork;

    if (p->player[0] == player) {
        idx = 0;
    } else if (p->player[1] == player) {
        idx = 1;
    } else if (p->player[2] == player) {
        idx = 2;
    } else if (p->player[3] == player) {
        idx = 3;
    } else {
        idx = -1;
    }
    if (plIsViewOn(idx) != 0) {
        ifCreateRetire(player, idx);
    }
}

void Game_CreateSignalGoElement(s32 idx) {
    IfWork* p = &ifWork;
    if (plIsViewOn(idx) != 0) {
        ifCreateSignalGoElement(p->player[idx], idx);
    }
}

void Game_CreateHighJumpOpponentHeightElement(s32 idx) {
    ifCreateHighJumpOpponentHeightElement(ifWork.player[idx], idx);
}

void Game_CreateFlightDistanceMachineIconElement(s32 idx) {
    ifCreateFlightDistanceMachineIconElement(ifWork.player[idx], idx);
}

void Game_CreateTargetFlightPointsElement(s32 idx) {
    IfWork* p = &ifWork;
    if (plIsViewOn(idx) != 0) {
        ifCreateTargetFlightPointsElement(p->player[idx], idx);
    }
}

void Game_CreateScoreHj(s32 idx) {
    IfWork* p = &ifWork;
    if (plIsViewOn(idx) != 0) {
        ifCreateScoreHj(p->player[idx], idx);
    }
}

void Game_CreateScoreAg(s32 idx) {
    IfWork* p = &ifWork;
    if (plIsViewOn(idx) != 0) {
        ifCreateScoreAg(p->player[idx], idx);
    }
}

void Game_CreateLapPt(s32 idx) {
    IfWork* p = &ifWork;
    if (plIsViewOn(idx) != 0) {
        ifCreateLapPt(p->player[idx], idx);
    }
}

void Game_CreateTargetFlightPointsTotalElement(s32 idx) {
    IfWork* p = &ifWork;
    if (plIsViewOn(idx) != 0) {
        ifCreateTargetFlightPointsTotalElement(p->player[idx], idx);
    }
}

void Game_CreateDmIcon(s32 idx) {
    IfWork* p = &ifWork;
    if (plIsViewOn(idx) != 0) {
        ifCreateDmIcon(p->player[idx], idx);
    }
}

void Game_CreateLegendaryPiecesPositionModel(s32 idx) {
    IfWork* p = &ifWork;
    if (plIsViewOn(idx) != 0) {
        ifCreateLegendaryPiecesPositionModel(p->player[idx], idx);
    }
}

void Game_CreateHitIconElement(s32 idx, s32 arg1, s32 arg2) {
    IfWork* p = &ifWork;
    if (gmIsReplay() == 0) {
        switch (gmIsTitleMode()) {
        case 0:
            if (gmIsTimeAttackEnded() == 0 && plIsViewOn(idx) != 0) {
                ifCreateHitIconElement(p->player[idx], idx, arg1, arg2);
            }
            break;
        }
    }
}

void Game_CreateEventCt(s32 kind, s32 arg1) {
    if (gmIsInCity() != 0 || gmIsInStadium() != 0) {
        ifCreateEventCt(kind, arg1, 1);
    }
}

void ifCreateEventMessage(Vec3* pos) {
    s32 i;
    IfWork* p = &ifWork;

    if (gmIsInCity() != 0 || gmIsInStadium() != 0) {
        for (i = 0; i < 4; i++) {
            if (plIsViewOn(i) != 0) {
                s32 v = p->player[i];
                if (v != -1) {
                    ifCreateMessage(v, i, pos);
                }
            }
        }
        if (p->screen_split <= 1 || p->screen_split == 2 || (p->screen_split == 4 && gmGetPlyViewNum() == 3)) {
            ifCreateCitymapEvent(0, pos);
        }
    }
}

void ifSetEventMessagePos(Vec3* pos) {
    s32 i;

    if (gmIsInCity() != 0 || gmIsInStadium() != 0) {
        for (i = 0; i < 4; i++) {
            ifSetEventmarkCtPos(i, pos);
        }
        ifSetCitymapEventPos(0, pos);
    }
}

void ifDestroyEventMessage(void) {
    ifDestroyAllEventmarkCt();
    ifDestroyAllCitymapEvent();
}

void ifCreateTimeUp(s32 player) {
    s32 idx;
    IfWork* p = &ifWork;

    if (p->player[0] == player) {
        idx = 0;
    } else if (p->player[1] == player) {
        idx = 1;
    } else if (p->player[2] == player) {
        idx = 2;
    } else if (p->player[3] == player) {
        idx = 3;
    } else {
        idx = -1;
    }
    if (plIsViewOn(idx) != 0) {
        ifCreateReadyGoElement(player, idx, 1);
    }
}

void ifStopAllHpSfx(void) {
    s32 idx;
    s32 i;
    IfWork* p = &ifWork;

    for (i = 0; i < 4; i++) {
        if (p->player[0] == i) {
            idx = 0;
        } else if (p->player[1] == i) {
            idx = 1;
        } else if (p->player[2] == i) {
            idx = 2;
        } else if (p->player[3] == i) {
            idx = 3;
        } else {
            idx = -1;
        }
        if (plIsViewOn(idx) != 0) {
            ifStopHpSfx(idx);
        }
    }
}

void ifCreateFinish(s32 player) {
    s32 idx;
    IfWork* p = &ifWork;

    if (p->player[0] == player) {
        idx = 0;
    } else if (p->player[1] == player) {
        idx = 1;
    } else if (p->player[2] == player) {
        idx = 2;
    } else if (p->player[3] == player) {
        idx = 3;
    } else {
        idx = -1;
    }
    if (gmGetCurrentMajor() == 4 && gmGetAirRideMode() == 1) {
        ifCreateTimeAttackResult(idx);
        ifHideTimer();
        return;
    }
    if (plIsViewOn(idx) != 0) {
        ifCreateReadyGoElement(player, idx, 2);
    }
}

void ifCreateTimeAttackResult(s32 idx) {
    GmTimeRecord14 record;
    s32 ok;
    IfWork* p = &ifWork;

    if (plIsViewOn(idx) != 0) {
        s32 v = p->player[idx];
        if (v != -1) {
            ifHideAllPlayerPanels();
            ifCreateResultTimeScore(v);
            if (gmGetAirRideRecord(4, gmGetMap(), &record) == 1) {
                if (gmGetRaceTime(v) < record.time) {
                    ok = 1;
                } else {
                    ok = 0;
                }
            } else {
                ok = 1;
            }
            if (ok != 0) {
                ifCreateResultTimeNew(v);
            }
        }
    }
}

void Game_CreateEnemyAbility(struct HSD_GObj* gobj) {
    if (gmIsReplay() == 0) {
        switch (gmIsTitleMode()) {
        case 0:
            if (gmIsTimeAttackEnded() == 0 && (gmGetCurrentMajor() != 6 || CityTrial_GetCityMode() != 0 || gmIsInCity() != 1)) {
                ifCreateEnemyAbility(gobj);
            }
            break;
        }
    }
}

void Game_DestroyEnemyAbility(struct HSD_GObj* gobj) {
    ifDestroyEnemyAbilityForEnemy(gobj);
}

void Game_ShowEnemyAbility(HSD_GObj* gobj) {
    ifShowEnemyAbilityForEnemy(gobj);
}

void Game_HideEnemyAbility(HSD_GObj* gobj) {
    ifHideEnemyAbilityForEnemy(gobj);
}

void fn_Game_DestroyBoxCt(struct HSD_GObj* gobj) {
    ifDestroyBoxCtForItem(gobj);
}

static inline void freePlayerGObjs(IfWork* work) {
    s32 i;
    for (i = 0; i < 4; i++) {
        if (work->prompt_cameras[i] != NULL) {
            HSD_GObjFree(work->prompt_cameras[i]);
            work->prompt_cameras[i] = NULL;
        }
    }
}
static inline IfWork* __ir1(IfWork* v) { return v; }
static inline IfWork* __ir1_w1(IfWork* v) { return __ir1(v); }
void ifDestroyAllStadiumHUD(void)
{
    IfWork* work = __ir1_w1(&ifWork);

    if (work->hud_camera != NULL) {
        HSD_GObjFree(work->hud_camera);
        work->hud_camera = NULL;
    }

    if (work->x10 != NULL) {
        HSD_GObjFree(work->x10);
        work->x10 = NULL;
    }

    freePlayerGObjs(work);

    if (work->indicator_camera != NULL) {
        HSD_GObjFree(work->indicator_camera);
        work->indicator_camera = NULL;
    }

    if (work->map_camera != NULL) {
        HSD_GObjFree(work->map_camera);
        work->map_camera = NULL;
    }

    if (work->map_dots_camera != NULL) {
        HSD_GObjFree(work->map_dots_camera);
        work->map_dots_camera = NULL;
    }

    if (work->light != NULL) {
        HSD_GObjFree(work->light);
        work->light = NULL;
    }

    ifCommonArchive[0] = NULL;
    ifScreenArchive = NULL;
    ifCityCommonArchive = NULL;
    ifCityScreenArchive = NULL;
    ifStadiumCommonArchive = NULL;
    ifStadiumScreenArchive = NULL;
    STRUCT_BYTE4_COUNT_1805DD758 = NULL;

    ifDestroyEventText();
    ifDestroyAllCityStats();
    ifDestroyAllBoost();
    ifDestroyAllSpeed();
    ifDestroyTimer();
    ifDestroyAllPlyNum();
    ifDestroyAllPlIcons();
    ifDestroyAllAbility();
    ifDestroyAllAbilityEfx();
    ifDestroyAllRanking();
    ifDestroyAllLapCount();
    ifRaceRecordDestroyAll();
    ifDestroyAllLapRec();
    ifDestroyAllHp();
    ifDestroyAllWrongWay();
    ifDestroyAllWarningFall();
    ifDestroyAllReadyGo();
    ifDestroyAllFinalLap();
    ifDestroyCourseLineMap();
    ifDestroyAllMiniMapDot();
    ifDestroyMmapstartMarker();
    ifDestroyCitymap();
    ifDestroyAllCitymapEvent();
    ifDestroyMap();
    ifDestroyMapbase();
    ifDestroyAllEnemyAbility();
    ifDestroyAllKeyLever();
    ifDestroyAllKeyBom();
    ifDestroyAllKeyPla();
    fn_80124750();
    fn_80124798();
    ifDestroyAllPlyNm();
    ifDestroyFrame();
    ifDestroyPlyViewPos();
    ifDestroyMapbase4();
    ifDestroyAllMapkirby4();
    ifDestroyPause();
    ifDestroyCpGoal();
    ifDestroyAllBoostCut();
    ifDestroyAllBoostBreak();
    ifDestroyAllWalkKby();
    ifDestroyAllDamage();
    ifDestroyAllRetire();
    ifDestroyRound();
    ifDestroyAllBoxCt();
    ifDestroyWarpstarCt();
    ifDestroyAllIgetCt();
    ifDestroyEventCt();
    ifDestroyAllEventmarkCt();
    ifDestroyPauseCt();
    ifRemovePauseHUD();
    ifDestroyAllStatCharts();
    ifDestroyResultFree();
    ifDestroyReplay();
    ifDestroyAllDistance();
    ifDestroyAllSafe();
    ifDestroyAllOut();
    ifDestroyAllSignalGo();
    ifDestroyAllHeight();
    ifDestroyAllWidth();
    ifDestroyAllStIcon();
    ifDestroyAllScorePt();
    ifDestroyAllScorePs();
    ifDestroyAllScoreHj();
    ifDestroyAllScoreAg();
    ifDestroyAllLapPt();
    ifDestroyAllLapTen();
    ifDestroyAllDmIcon();
    ifDestroyAllLegendaryPieces();
}
