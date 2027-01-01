#ifndef GAME_IFWORK_H
#define GAME_IFWORK_H

/*
 * The UI (HUD) work block: ifWork (.bss, 0xE44 bytes), returned by ifGetWork.  Most of it is
 * scene-model sets as in game/mnglobal.h: `DynamicModelDesc** scene_models` (one per archive) followed by the element
 * GObjs, nested as the If*SceneSet types below, each member named after the ScInf archive its
 * loader stores there.  The remaining xNNN members have no naming evidence yet.
 */

#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "dolphin/mtxtypes.h"
#include "game/iflib.h"

struct SceneDesc;

/*
 * HUD scene-model sets (as MnSceneSet / MnPlySceneSet in game/mnglobal.h): the loader stores the
 * ScInfXxx_scene_models pointer (lbArchive_LoadSections(*ifGetScreenArchive(), &set, "ScInfXxx<N>_scene_models", 0),
 * one archive symbol per player count; a NULL-terminated DynamicModelDesc* list, sctypes.h) and the element creators
 * build gobj[player] from (*scene_models)->joint and restart its anims from *scene_models.  Member names below are the archive symbols loaded into each set.
 */
typedef struct IfSceneSet {
    /* 0x0 */ DynamicModelDesc** scene_models;
    /* 0x4 */ HSD_GObj* gobj;
} IfSceneSet;

typedef struct IfPlySceneSet {
    /* 0x0 */ DynamicModelDesc** scene_models;
    /* 0x4 */ HSD_GObj* gobj[4];
} IfPlySceneSet; /* size 0x14 */

/* Three alternative scene-model sets (one per message kind) sharing the per-player GObjs. */
typedef struct IfPlySceneSet3 {
    /* 0x00 */ DynamicModelDesc** scene_models[3];
    /* 0x0C */ HSD_GObj* gobj[4];
} IfPlySceneSet3; /* size 0x1C */

/* The same with one GObj. */
typedef struct IfSceneSet3 {
    /* 0x00 */ DynamicModelDesc** scene_models[3];
    /* 0x0C */ HSD_GObj* gobj;
} IfSceneSet3; /* size 0x10 */

typedef struct IfSceneSet5 {
    /* 0x00 */ DynamicModelDesc** scene_models;
    /* 0x04 */ HSD_GObj* gobj[5];
} IfSceneSet5; /* size 0x18 */

/* A per-player set plus the shared ScInfStarIcon set (ifLoadHeightSceneModels / ifLoadWidthSceneModels / ifLoadStIconSceneModels load both): players
 * without their own view get a star icon too; star_slot = that player's index among them. */
typedef struct IfPlyStarSceneSet {
    /* 0x00 */ DynamicModelDesc** scene_models;
    /* 0x04 */ DynamicModelDesc** star_models;  /* ScInfStarIcon */
    /* 0x08 */ HSD_GObj* gobj[4];
    /* 0x18 */ HSD_GObj* star_gobj[4];
    /* 0x28 */ u8 star_slot[4]; /* per player, its index among the star-icon players (ifLoadStIconSceneModels /
                                  * ifheight.c / ifwidth.c count them); ifCreateStIcon places the icon 5 units down
                                  * per slot with screen_split 1, 15 right with 2 */
} IfPlyStarSceneSet; /* size 0x2C */

/*
 * per-character sets.  scene_models[kind][n]: kind 0 = ScInfXxx, 1 = ScInfXxxd, 2 = ScInfXxxm (the element
 * creators pick the kind by gmGetPlyRiderKind(player) == 1 / 2), n = the 1/2/4-player archive (ScInfXxx / Xxx2 / Xxx4).
 * The loaders store them as one table (&p[0..8], d/m not in City Trial's city).
 */
typedef struct IfPlyCharSceneSet {
    /* 0x00 */ DynamicModelDesc** scene_models[3][3];
    /* 0x24 */ HSD_GObj* gobj[4];
} IfPlyCharSceneSet; /* size 0x34 */

/* The same with the ScInfXxx and ScInfXxxd kinds only (ScInfBoost / ScInfBoostd). */
typedef struct IfPlyCharSceneSet2 {
    /* 0x00 */ DynamicModelDesc** scene_models[2][3];
    /* 0x18 */ HSD_GObj* gobj[4];
} IfPlyCharSceneSet2; /* size 0x28 */

/* One GObj per (player view, player): the player number / icon markers drawn over the other racers. */
typedef struct IfPlyNumSceneSet {
    /* 0x00 */ DynamicModelDesc** scene_models;
    /* 0x04 */ HSD_GObj* gobj[4][5];
} IfPlyNumSceneSet; /* size 0x54 */

/* The same with the three kinds (ScInfPlicon / ScInfPlicond / ScInfPliconm). */
typedef struct IfPlyIconSceneSet {
    /* 0x00 */ DynamicModelDesc** scene_models[3];
    /* 0x0C */ HSD_GObj* gobj[4][5];
} IfPlyIconSceneSet; /* size 0x5C */

/* One scene-model set per copy ability, in the loader's order: fir whl slp swd bmb pla ndl mik frz trn win
 * (ScInfAbilityXxx); the element creator (ifCreateAbilityHUD) addresses the set from x0. */
typedef struct IfAbilitySceneSet {
    /* 0x00 */ void* x0;
    /* 0x04 */ DynamicModelDesc** scene_models[11];
    /* 0x30 */ HSD_GObj* gobj[4];
} IfAbilitySceneSet; /* size 0x40 */

/* Three GObjs per player (ScInfLaptime). */
typedef struct IfLapTimeSceneSet {
    /* 0x00 */ DynamicModelDesc** scene_models;
    /* 0x04 */ HSD_GObj* gobj[4][3];
} IfLapTimeSceneSet; /* size 0x34 */

/* 32 element GObjs per player (the enemy ability / box counter icons). */
typedef struct IfPlySceneSet32 {
    /* 0x000 */ DynamicModelDesc** scene_models;
    /* 0x004 */ HSD_GObj* gobj[4][32];
} IfPlySceneSet32; /* size 0x204 */

/* Nine element GObjs per player (ScInfPausegaugect: the pause stat charts). */
typedef struct IfPlySceneSet9 {
    /* 0x00 */ DynamicModelDesc** scene_models;
    /* 0x04 */ HSD_GObj* gobj[4][9];
} IfPlySceneSet9; /* size 0x94 */

/* Multi-player only per-character set: scene_models[kind][n], kind as IfPlyCharSceneSet, n 0 = ScInfXxx2, 1 = Xxx4. */
typedef struct IfPlyCharSceneSetMP {
    /* 0x00 */ DynamicModelDesc** scene_models[3][2];
    /* 0x18 */ HSD_GObj* gobj[4];
} IfPlyCharSceneSetMP; /* size 0x28 */

/* Two player-count archives of a one-GObj element (ScInfXxx2 / Xxx4; ScInfMap / Map4: 1 player / 3-4 players). */
typedef struct IfSceneSet2 {
    /* 0x0 */ DynamicModelDesc** scene_models[2];
    /* 0x8 */ HSD_GObj* gobj;
} IfSceneSet2; /* size 0xC */

/* The item-get counters: scene_models[0] = ScInfIgetXxxct, [1] = ScInfIgetXxxdwnct, for the ten stats in the
 * loader's order Attack Maxsp Accel Turn Charge Wait Defense Flight Hp All. */
typedef struct IfIgetSceneSet {
    /* 0x00 */ DynamicModelDesc** scene_models[2][10];
    /* 0x50 */ HSD_GObj* gobj[4];
} IfIgetSceneSet; /* size 0x60 */

/* ScInfWarpstarct (ifCreateWarpstarCt): one model JObj per vehicle kind (indexed by vcGetKind(), loaded with that kind's
 * frame) and 23 counter JObjs per player view, all rendered by the one GObj; flags = the model's JObj flags. */
typedef struct IfWarpstarSceneSet {
    /* 0x000 */ DynamicModelDesc** scene_models;
    /* 0x004 */ HSD_GObj* gobj;
    /* 0x008 */ u32 flags;
    /* 0x00C */ struct HSD_JObj* jobj[26];
    /* 0x074 */ struct HSD_JObj* ply_jobj[4][23];
} IfWarpstarSceneSet; /* size 0x1E4 */

/* ScInfDamageP (p_models) and ScInfDamageE (e_models), loaded together; eight hit icons per player. */
typedef struct IfDamageSceneSet {
    /* 0x00 */ DynamicModelDesc** p_models;
    /* 0x04 */ DynamicModelDesc** e_models;
    /* 0x08 */ HSD_GObj* gobj[4][8];
} IfDamageSceneSet; /* size 0x88 */

/* The legendary machine pieces (ifIndexLegendaryPiecesSymbols, ScInfSpXxx1/2/4 by player count): the position marker, the effect and
 * the A/B/C part models of the Hydra and the Dragoon; one GObj per player (ifCreateLegendaryPiecesPositionModel). */
typedef struct IfLegendarySceneSet {
    /* 0x00 */ DynamicModelDesc** pos_models;        /* ScInfSpPos */
    /* 0x04 */ DynamicModelDesc** efx_models;        /* ScInfSpEfx */
    /* 0x08 */ DynamicModelDesc** hydra_models[3];   /* ScInfSpHydraA / B / C */
    /* 0x14 */ DynamicModelDesc** dragoon_models[3]; /* ScInfSpDragoonA / B / C */
    /* 0x20 */ HSD_GObj* gobj[4];
} IfLegendarySceneSet; /* size 0x30 */

/* ScInfDmIconPos (pos_models) and ScInfDmIcon (models), loaded together. */
typedef struct IfDmIconSceneSet {
    /* 0x00 */ DynamicModelDesc** pos_models;
    /* 0x04 */ DynamicModelDesc** models;
    /* 0x08 */ HSD_GObj* gobj[4];
} IfDmIconSceneSet; /* size 0x18 */

typedef struct IfWork {
    /* 0x000 */ s8 screen_split;   /* the HUD's screen split, 1 / 2 / 4 (4 also with three players: ifHideRoundUiAndSharedPanels); ifLoadHUDFile picks
                         * IfAll11 / IfAll12 / IfAll14 (and the 1s / 2x / 3x sets) by it */
    /* 0x001 */ s8 player[4]; /* per HUD view, the player whose elements it shows, -1 = none (ifInit:
                               * gmGetViewPly(view), gm GmGlobalEntryBB8.ply); the ifCreate* wrappers pass player[view]
                               * as the element's player and the view as its view_player, ifCreateTimeUp ..
                               * ifCreateTimeAttackResult find the view showing a player */
    /* 0x005 */ s8 draw_enabled;                 /* the HUD cameras GX-render only while it is set (ifHudCameraGX / ifIndicatorCameraGX via ifIsHudDrawEnabled); ifEnableHudDraw / ifDisableHudDraw set / clear it; ifInit sets it to 1 */
    u8 pad6[0x8 - 0x6];
    /* 0x008 */ struct SceneDesc* gpanel_scene_data; /* ScInfGpanel_scene_data (ifInit): cameras[0] = the HUD cameras' desc
                                                     * (ifInitPlayerHUD / ifInitPromptCamera / ifInitMapCamera), lights = ifInit's light */
    /* 0x00C */ HSD_GObj* hud_camera; /* ifInitPlayerHUD's camera GObj (gpanel_scene_data's camera desc, GX link prios 0x220000); ifDestroyAllStadiumHUD frees it */
    /* 0x010 */ HSD_GObj* x10;
    /* 0x014 */ HSD_GObj* prompt_cameras[4]; /* per player, ifInitPromptCamera's camera GObj (the same desc, fitted to the player's view by screen_split) */
    /* 0x024 */ HSD_GObj* indicator_camera; /* ifInitIndicatorHUD's camera GObj (desc var_ifIndicatorCameraDesc, GX link prios 0x40000) */
    /* 0x028 */ HSD_GObj* map_camera;  /* ifInitMapCamera's camera GObj; the map markers project through it */
    /* 0x02C */ HSD_GObj* map_dots_camera; /* ifInitMapDotsCamera's camera GObj (desc var_ifIndicatorCameraDesc, GX link prios 0x100000) */
    /* 0x030 */ HSD_GObj* light;       /* ifInit: the LObj of gpanel_scene_data's light */
    /* 0x034 */ HSD_GObj* citystats_gobj[4]; /* per view, the City Trial stat display element (ifCreateCityStats,
                                           * IfData.u.citystats); other elements copy its shown bit */
    /* 0x044 */ u8 event_canvas; /* the SIS text canvas ifCreateEventTextCanvas makes */
    u8 pad45[0x48 - 0x45];
    /* 0x048 */ struct HSD_Text* event_text; /* ifSetEventText's text on event_canvas (string arg0; replaced on each call, ifDestroyEventText destroys it) */
    /* 0x04C */ struct HSD_Text* var_event_texts[3]; /* destroyed with event_text (ifDestroyEventText); nothing creates them */
    /* 0x058 */ IfPlyCharSceneSet2 boost; /* ScInfBoost(2/4) + ScInfBoostd(2/4) */
    /* 0x080 */ IfPlyCharSceneSet speed;  /* ScInfSpeed / Speedd / Speedm (2/4) */
    /* 0x0B4 */ DynamicModelDesc** time_models; /* ScInfTime_scene_models (ifIndexTimerSymbols): ifCreateTimer's model with one player */
    /* 0x0B8 */ DynamicModelDesc** time4_models; /* ScInfTime4_scene_models: ifCreateTimer's model with more players */
    /* 0x0BC */ HSD_GObj* time_gobj; /* the timer element ifCreateTimer makes (ifShowTimer / ifHideTimer show / hide it, ifDestroyTimer destroys it) */
    /* 0x0C0 */ IfPlyNumSceneSet plynum;   /* ScInfPlynum */
    u8 pad114[0x13C - 0x114];
    /* 0x13C */ IfPlyIconSceneSet plicon;  /* ScInfPlicon / Plicond / Pliconm */
    /* 0x198 */ IfAbilitySceneSet ability;     /* ScInfAbilityfir..win */
    /* 0x1D8 */ IfPlyCharSceneSet2 abilityefx; /* ScInfAbilityefx(2/4) + ScInfAbilityefxd(2/4) */
    /* 0x200 */ IfPlySceneSet3 ranking;        /* ScInfRanking / 2 / 4 */
    /* 0x21C */ IfPlySceneSet3 lapcount;       /* ScInfLapcount / 2 / 4 */
    /* 0x238 */ IfLapTimeSceneSet laptime;     /* ScInfLaptime */
    /* 0x26C */ IfPlySceneSet laprec;          /* ScInfLaprec */
    /* 0x280 */ IfPlyCharSceneSet hp;      /* ScInfHp / Hpd / Hpm (2/4) */
    /* 0x2B4 */ IfPlySceneSet wrongway;    /* ScInfWrongway */
    /* 0x2C8 */ IfPlySceneSet warningfall; /* ScInfWarningfall */
    /* 0x2DC */ IfPlySceneSet3 readygo;    /* ScInfReadygo / ScInfTimeup / ScInfFinish (ifInitReadyGo) */
    /* 0x2F8 */ IfPlySceneSet finallap;    /* ScInfFinallap */
    /* 0x30C */ HSD_GObj* course_line_map;            /* the course line map renderer (ifCreateCourseLineMap) */
    /* 0x310 */ IfSceneSet5 mmapply;       /* ScInfMmapply: the mini-map player markers */
    /* 0x328 */ IfSceneSet mmapstart;      /* ScInfMmapstart */
    /* 0x330 */ IfSceneSet citymap;         /* ScInfCitymap */
    /* 0x338 */ IfPlySceneSet citymapevent; /* ScInfCitymapevent */
    /* 0x34C */ IfSceneSet2 map;            /* ScInfMap / Map4 */
    /* 0x358 */ IfSceneSet mapbase;         /* ScInfMapbase */
    u8 pad360[0x374 - 0x360];
    /* 0x374 */ IfPlySceneSet32 enemyability; /* ScInfEnemyAbility */
    /* 0x578 */ IfPlySceneSet keylever;   /* ScInfKeyLever */
    /* 0x58C */ IfPlySceneSet keybom;     /* ScInfKeyBom */
    /* 0x5A0 */ IfPlySceneSet keypla;     /* ScInfKeyPla */
    /* 0x5B4 */ IfPlySceneSet3 boostcut;  /* ScInfBoostcut / 2 / 4 */
    /* 0x5D0 */ IfPlyCharSceneSet boostbreak; /* ScInfBoostbreak / d / m (2/4) */
    /* 0x604 */ IfPlySceneSet3 walkkby;   /* ScInfWalkkby / 2 / 4 */
    /* 0x620 */ IfSceneSet3 pausect;      /* ScInfPausect / 2 / 4 */
    /* 0x630 */ IfPlySceneSet3 pausepmct; /* ScInfPausepmct / 2 / 4 */
    /* 0x64C */ IfPlySceneSet9 pausegaugect; /* ScInfPausegaugect (ifLoadPauseGaugeCtSceneModels; the stat charts: ifDestroyPauseGaugeCt / ifDestroyAllStatCharts) */
    /* 0x6E0 */ IfSceneSet resultfree;      /* ScInfResultfree (ifLoadResultFreeSceneModels; element 0x44: ifCreateResultFree) */
    /* 0x6E8 */ IfSceneSet resulttimescore; /* ScInfResulttimescore (ifLoadResultTimeScoreSceneModels; element 0x46: ifCreateResultTimeScore) */
    /* 0x6F0 */ IfSceneSet resulttimenew;   /* ScInfResulttimenew (ifLoadResultTimeNewSceneModels; element 0x47: ifCreateResultTimeNew) */
    /* 0x6F8 */ IfSceneSet replay;          /* ScInfReplay (ifLoadReplaySceneModels, common archive; element 0x4A: ifCreateReplay) */
    /* 0x700 */ IfPlySceneSet distance;   /* ScInfDistance1/2/4 */
    /* 0x714 */ IfSceneSet3 round;        /* ScInfRound1/2/3 (ifround.c) */
    /* 0x724 */ IfPlySceneSet32 boxct;     /* ScInfBoxct */
    /* 0x928 */ IfWarpstarSceneSet warpstarct; /* ScInfWarpstarct */
    /* 0xB0C */ IfPlyCharSceneSetMP plynm;  /* ScInfPlynm / Plynmd / Plynmm (2/4) */
    /* 0xB34 */ IfSceneSet2 frame;          /* ScInfFrame2 / 4 */
    /* 0xB40 */ IfSceneSet2 gpos;           /* ScInfGpos2 / 4 */
    /* 0xB4C */ IfSceneSet mapbase4;        /* ScInfMapbase4 */
    /* 0xB54 */ IfPlySceneSet3 map4;        /* ScInfMapkirby4 / Mapd4 / Mapm4 */
    /* 0xB70 */ IfSceneSet3 pause;          /* ScInfPause / 2 / 4 */
    /* 0xB80 */ IfIgetSceneSet igetct;      /* ScInfIget*ct / *dwnct */
    /* 0xBE0 */ IfSceneSet2 eventct;        /* ScInfEventct / Event4ct */
    /* 0xBEC */ IfPlySceneSet3 eventmarkct; /* ScInfEventmarkct / 2 / 4 */
    u8 padC08[0xC10 - 0xC08];
    /* 0xC10 */ IfPlySceneSet safe;      /* ScInfSafe1/2/4 */
    /* 0xC24 */ IfPlySceneSet out;       /* ScInfOut1/2/4 */
    /* 0xC38 */ IfPlySceneSet retire;    /* ScInfRetire1/2/4 */
    /* 0xC4C */ IfPlySceneSet signalgo;  /* ScInfSignalGo1/2/4 */
    /* 0xC60 */ IfPlyStarSceneSet height; /* ScInfHeight1/2/4 + ScInfStarIcon */
    /* 0xC8C */ IfPlyStarSceneSet width;  /* ScInfWidth1/2/4 + ScInfStarIcon */
    /* 0xCB8 */ IfPlyStarSceneSet sticon; /* ScInfStIcon1/2/4 + ScInfStarIcon */
    /* 0xCE4 */ IfPlySceneSet scorept;   /* ScInfScorePt1/2/4 */
    /* 0xCF8 */ IfPlySceneSet scoreps;   /* ScInfScorePs1/2/4 */
    /* 0xD0C */ IfPlySceneSet scorehj;   /* ScInfScoreHj1/2/4 */
    /* 0xD20 */ IfPlySceneSet scoreag;   /* ScInfScoreAg1/2/4 */
    /* 0xD34 */ IfPlySceneSet lappt;     /* ScInfLapPt1/2/4 */
    /* 0xD48 */ IfPlySceneSet lapten;    /* ScInfLapTen1/2/4 */
    /* 0xD5C */ IfSceneSet cpgoal;       /* ScInfCPGoal/2/4 */
    /* 0xD64 */ IfDamageSceneSet damage;  /* ScInfDamageP / DamageE (2/4) */
    /* 0xDEC */ IfLegendarySceneSet sp;    /* ScInfSpPos / SpEfx / SpHydraA..C / SpDragoonA..C (1/2/4) */
    /* 0xE1C */ IfDmIconSceneSet dmicon;  /* ScInfDmIconPos / DmIcon (2/4) */
    u8 padE34[0xE38 - 0xE34];
    /* 0xE38 */ HSD_GObj* xE38;
    u8 padE3C[0xE40 - 0xE3C];
    /* 0xE40 */ HSD_GObj* xE40;
} IfWork; /* size 0xE44 */

#ifdef __cplusplus
extern "C" {
#endif

extern IfWork ifWork;
IfWork* ifGetWork(void);
/* the hud archives (0x80112050 / 0x80112058): the address of the HSD_Archive* slot (two slots for the common archive)
 * that ifLoadHUDFile fills. */
struct HSD_Archive;
struct HSD_Archive** ifGetCommonArchive(void);
struct HSD_Archive** ifGetScreenArchive(void);

/* the if functions (0x80112044..0x80131318; besides ifround no DOL file string pins their files), address order. */
void ifPreloadIfAll(void);
void ifPreloadIfAllArchives(s32 a, s32 b);
struct HSD_Archive** ifGetCityCommonArchive(void);
struct HSD_Archive** ifGetCityScreenArchive(void);
struct HSD_Archive** ifGetStadiumCommonArchive(void);
struct HSD_Archive** ifGetStadiumScreenArchive(void);
void ifShowAllPlayerPanels(void);
void ifHideAllPlayerPanels(void);
void fn_ifHideRoundUiWithRaceVariantToggle(void);
void ifHideRoundUiAndSharedPanels(void);
void ifShowRoundUiAndSharedPanels(void);
void ifEnableHudDraw(void);
void ifDisableHudDraw(void);
s32 ifIsHudDrawEnabled(void);
void ifInit(void);
void ifLoadHUDFile(void);
void ifInitMap(void);
void ifCreateRoundUiForRule(void);
void Game_CreateReadyGoElement(s32 idx);
void Game_CreateWrongWay(s32 player);
void Game_CreateFinalLap(s32 player);
void Game_CreateRound(s8 kind);
void Game_SetMapkirby4RateLimits(void);
void ifCreatePauseAll(s32 port);
void ifUnpause(void);
void ifCreateReplayUi(void);
void fn_ifCreateTitleDemoUi(void);
void Game_CreateRetire(s32 player);
void Game_CreateSignalGoElement(s32 idx);
void Game_CreateHighJumpOpponentHeightElement(s32 idx);
void Game_CreateFlightDistanceMachineIconElement(s32 idx);
void Game_CreateTargetFlightPointsElement(s32 idx);
void Game_CreateScoreHj(s32 idx);
void Game_CreateScoreAg(s32 idx);
void Game_CreateLapPt(s32 idx);
void Game_CreateTargetFlightPointsTotalElement(s32 idx);
void Game_CreateDmIcon(s32 idx);
void Game_CreateLegendaryPiecesPositionModel(s32 idx);
void Game_CreateHitIconElement(s32 idx, s32 arg1, s32 arg2);
void Game_CreateEventCt(s32 kind, s32 arg1);
u8 ifGetMachineIconFrame(s8 a, s8 b);
void ifHudCameraGX(struct HSD_GObj* gobj, u32 pass);
void ifInitPlayerHUD(void);
void ifIndicatorCameraGX(struct HSD_GObj* gobj, u32 pass);
void ifInitIndicatorHUD(void);
void ifInitMapDotsCamera(void);
void ifInitPromptCamera(s32 i, s32 view);
void ifMapCameraThink(struct HSD_GObj* gobj);
f32 ifMapCamera_cos(f32 x);
f32 ifMapCamera_sin(f32 x);
void ifInitMapCamera(void);
void ifCreateEventTextCanvas(void);
void ifDestroyEventText(void);
void ifLoadSisCitytrialData(void);
void ifSetEventText(s8 sis_idx);
void ifShowCityStats(s32 i);
void ifHideCityStats(s32 i);
void ifUpdateVisibleItemIcons(struct HSD_GObj* gobj, s32 arg1, s32 arg2);
void ifCreateCityStats(s32 idx, s32 sub);
void ifClearCityStatsKeyBomShown(s8 i);
void ifClearCityStatsKeyPlaShown(s8 i);
void ifDestroyAllCityStats(void);
void ifShowBoost(s32 i);
void ifHideBoost(s32 i);
void ifUpdateBoostCharge(struct HSD_GObj* gobj);
void ifLoadBoostSceneModels(void);
void ifCreateSpeedometerOuter(s32 idx, s32 sub);
void ifDestroyAllBoost(void);
void ifShowSpeed(s32 i);
void ifHideSpeed(s32 i);
void ifSpeedometerInnerThink(struct HSD_GObj* gobj);
void ifLoadSpeedSceneModels(void);
void ifCreateSpeedometerInner(s32 player, s32 view_player);
void ifDestroyAllSpeed(void);
void ifShowTimer(void);
void ifHideTimer(void);
void ifTimerUpdate(struct HSD_GObj* gobj);
void ifIndexTimerSymbols(void);
void ifCreateTimer(void);
void ifDestroyTimer(void);
void ifShowAbility(s32 i);
void ifHideAbility(s32 i);
s32 ifGetEnemyAbilityAnimIndex(s32 x);
void ifAbilityThink(struct HSD_GObj* gobj);
void ifIndexAbilitySymbols(void);
void ifCreateAbilityHUD(s32 player, s32 slot, s32 state);
void ifDestroyAllAbility(void);
void ifShowAbilityEfx(s32 i);
void ifHideAbilityEfx(s32 i);
void ifAbilityEfxThink(struct HSD_GObj* gobj);
void ifLoadAbilityEfxSceneModels(void);
void ifCreateAbilityEfx(s32 player, s32 view_player);
void ifDestroyAbilityEfx(s8 i);
void ifDestroyAllAbilityEfx(void);
void ifShowRanking(s32 i);
void ifHideRanking(s32 i);
void ifRankingThink(struct HSD_GObj* gobj);
void ifLoadRankingSceneModels(void);
void ifCreatePlacementNumberElement(s32 player, s32 view_player);
void ifDestroyAllRanking(void);
void ifShowLapCount(s32 i);
void ifHideLapCount(s32 i);
void ifLoadLapCountSceneModels(void);
void ifCreateLapNumElement(s32 slot, s32 idx);
void ifDestroyAllLapCount(void);
void ifRaceRecordShow(s32 i, s32 j);
void ifRaceRecordHide(s32 i, s32 j);
void ifRaceRecordThink(struct HSD_GObj* gobj);
void ifLoadLapTimeSceneModels(void);
void ifRaceRecordCreate(s32 player, s32 idx, s32 lap);
void ifRaceRecordDestroyAll(void);
void ifShowLapRec(s32 i);
void ifHideLapRec(s32 i);
void ifLapRecThink(struct HSD_GObj* gobj);
void ifLoadLapRecSceneModels(void);
void ifCreateLapRec(s32 player, s32 idx);
void ifDestroyAllLapRec(void);
void ifShowWrongWay(s32 i);
void ifHideWrongWay(s32 i);
void ifWrongWayThink(struct HSD_GObj* gobj);
void ifLoadWrongWaySceneModels(void);
void ifCreateWrongWay(s32 player, s32 idx);
void ifDestroyWrongWay(s8 i);
void ifDestroyAllWrongWay(void);
void ifShowWarningFall(s32 i);
void ifHideWarningFall(s32 i);
void ifWarningFallThink(struct HSD_GObj* gobj);
void ifIndexWarningFallSymbol(void);
void ifCreateWarningFall(s32 player, s32 idx);
void ifDestroyWarningFall(s8 i);
void ifDestroyAllWarningFall(void);
void ifShowReadyGo(s32 i);
void ifHideReadyGo(s32 i);
void ifInitReadyGo(void);
void ifCreateReadyGoElement(s32 player, s32 idx, s32 kind);
void ifDestroyReadyGo(s8 i);
void ifDestroyAllReadyGo(void);
void ifShowFinalLap(s32 i);
void ifHideFinalLap(s32 i);
void ifFinalLapThink(struct HSD_GObj* gobj);
void ifLoadFinalLapSceneModels(void);
void ifCreateFinalLap(s32 player, s32 idx);
void ifDestroyAllFinalLap(void);
void ifShowRound(void);
void ifHideRound(void);
void ifRoundThink(struct HSD_GObj* gobj);
void ifLoadRoundSceneModels(void);
void ifCreateRound(s8 round);
void ifDestroyRound(void);
void ifShowCourseLineMap(void);
void ifHideCourseLineMap(void);
void fn_ifCourseLineMapNoopProc(HSD_GObj* gobj);
void ifCreateCourseLineMap(s32 kind);
void ifDestroyCourseLineMap(void);
void ifShowMiniMapDot(s32 i);
void ifHideMiniMapDot(s32 i);
void ifIndexMapPlySymbol(void);
void ifCreateMiniMapDot(s32 slot);
void ifCreateAllMiniMapDot(void);
void ifDestroyMiniMapDot(s32 i);
void ifDestroyAllMiniMapDot(void);
void ifShowMmapstart(void);
void ifHideMmapstart(void);
void ifLoadMmapstartSceneModels(void);
void ifCreateMmapstart(void);
void ifDestroyMmapstartMarker(void);
void ifShowHp(s32 i);
void ifHideHp(s32 i);
void ifInitHPHUD(void);
void ifCreateHPBar(s32 idx, s32 slot);
void ifStopHpSfx(s32 i);
void ifDestroyAllHp(void);
void ifShowPlyNum(s32 i, s32 j);
void ifHidePlyNum(s32 i, s32 j);
void ifPlyNumThink(struct HSD_GObj* gobj);
void ifIndexPlyNumSymbols(void);
void ifCreatePlyNum(int a, int i, int target, int mode);
void ifCreateAllPlyNum(s32 a, s32 i);
void ifDestroyPlyNum(s32 i, s32 j);
void ifDestroyAllPlyNum(void);
void ifShowPlyIcon(s32 i, s32 j);
void ifHidePlyIcon(s32 i, s32 j);
void ifIndexPlIconSymbols(void);
void ifCreateAllPlIcons(s32 arg0, s32 arg1);
void ifDestroyAllPlIcons(void);
void ifShowEnemyAbility(s32 a, s32 b);
void ifHideEnemyAbility(s32 a, s32 b);
void ifEnemyAbilityThink(HSD_GObj* gobj);
void ifLoadEnemyAbilitySceneModels(void);
struct HSD_GObj;
void ifCreateEnemyAbility(struct HSD_GObj* enemy);
void ifHideEnemyAbilityForEnemy(HSD_GObj* enemy);
void ifShowEnemyAbilityForEnemy(HSD_GObj* enemy);
void ifDestroyAllEnemyAbility(void);
void ifShowBoxCt(s32 a, s32 b);
void ifHideBoxCt(s32 a, s32 b);
void ifLoadBoxCtSceneModels(void);
BOOL ifIsBoxIndicatorVisible(HSD_GObj* id, s32 player, s32 port);
void ifCreateBoxIndicator(struct HSD_GObj* item, s32 c, s32 i);
void ifRemoveBoxIndicator(struct HSD_GObj* item, s32 unused, s32 p);
void ifDestroyAllBoxCt(void);
void ifShowWarpstarCt(void);
void ifHideWarpstarCt(void);
void ifCreateWarpstarCt(void);
void ifDestroyWarpstarCt(void);
s32 ifGetWarpstarAnimFrame(s32 i);
void ifShowKeyLever(s32 i);
void ifHideKeyLever(s32 i);
void ifLoadKeyLeverSceneModels(void);
void ifCreateKeyLever(s32 a, s32 idx);
void ifDestroyKeyLever(s32 i);
void ifDestroyAllKeyLever(void);
void ifShowKeyBom(s32 i);
void ifHideKeyBom(s32 i);
void ifLoadKeyBomSceneModels(void);
void ifCreateKeyBom(s32 player, s32 idx);
void ifDestroyKeyBom(s32 idx);
void ifDestroyAllKeyBom(void);
void ifShowKeyPla(s32 idx);
void ifHideKeyPla(s32 idx);
void ifLoadKeyPlaSceneModels(void);
void ifCreateKeyPla(s32 player, s32 idx);
void ifDestroyKeyPla(s32 idx);
void ifDestroyAllKeyPla(void);
void ifShowBoostCut(s32 idx);
void ifHideBoostCut(s32 idx);
void ifBoostCutThink(struct HSD_GObj* gobj);
void ifLoadBoostCutSceneModels(void);
void ifCreateBoostCut(s32 player, s32 idx);
void ifDestroyBoostCut(s32 idx);
void ifDestroyAllBoostCut(void);
void ifShowBoostBreak(s32 idx);
void ifHideBoostBreak(s32 idx);
void ifLoadBoostBreakSceneModels(void);
void ifCreateBoostBreak(s32 player, s32 idx);
void ifDestroyBoostBreak(s32 idx);
void ifDestroyAllBoostBreak(void);
void ifShowWalkKby(s32 idx);
void ifHideWalkKby(s32 idx);
void ifIndexWalkKirbySymbol(void);
void ifCreateWalkKby(s32 player, s32 idx);
void ifDestroyWalkKby(s32 idx);
void ifDestroyAllWalkKby(void);
void fn_80124750(void);
void fn_80124798(void);
void ifShowCitymap(void);
void ifHideCitymap(void);
void ifMiniMapThink(HSD_GObj* gobj);
void ifLoadCitymapSceneModels(void);
void ifCreateMiniMap(void);
void ifDestroyCitymap(void);
void ifShowCitymapEvent(s32 idx);
void ifHideCitymapEvent(s32 idx);
void ifLoadCitymapEventSceneModels(void);
void ifCreateCitymapEvent(s32 idx, struct Vec3* v);
void ifSetCitymapEventPos(s32 idx, struct Vec3* v);
void ifSetEventmarkCtPos(s32 i, struct Vec3* v);
void ifDestroyAllCitymapEvent(void);
void ifShowMap(void);
void ifHideMap(void);
void ifMapThink(HSD_GObj* gobj);
void ifLoadMapSceneModels(void);
void ifCreateMap(void);
void ifDestroyMap(void);
void ifShowMapbase(void);
void ifHideMapbase(void);
void ifMapbaseThink(HSD_GObj* gobj);
void ifLoadMapbaseSceneModels(void);
void ifCreateMapbase(void);
void ifDestroyMapbase(void);
void ifShowFrame(void);
void ifHideFrame(void);
void ifFrameThink(HSD_GObj* gobj);
void ifLoadFrameSceneModels(void);
void ifCreateFrame(void);
void ifDestroyFrame(void);
void ifGposThink(HSD_GObj* gobj);
void ifLoadGposSceneModels(void);
void ifCreatePlyViewPos(void);
void ifDestroyPlyViewPos(void);
void ifShowPlyNm(s32 idx);
void ifHidePlyNm(s32 idx);
void ifLoadPlyNmSceneModels(void);
void ifCreatePlyNm(s32 kind, s32 idx);
void ifDestroyAllPlyNm(void);
void ifShowMapbase4(void);
void ifHideMapbase4(void);
void fn_ifMapbase4Think(HSD_GObj* gobj);
void ifLoadMapbase4SceneModels(void);
void ifCreateMapbase4(void);
void ifDestroyMapbase4(void);
void ifShowMapkirby4(s32 i);
void ifHideMapkirby4(s32 i);
void ifLoadMapkirby4SceneModels(void);
void ifCreateMapkirby4(unsigned int port);
void ifCreateAllMapkirby4(void);
void ifSetMapkirby4RateLimits(void);
void ifDestroyAllMapkirby4(void);
void ifShowIgetCt(s32 i);
void ifHideIgetCt(s32 i);
void ifLoadIgetCtSceneModels(void);
void ifDestroyIgetCt(s8 i);
void ifDestroyAllIgetCt(void);
void ifShowEventCt(void);
void ifHideEventCt(void);
void ifLoadEventCtSceneModels(void);
void ifCreateEventCt(s32 kind, s32 arg, s32 a2);
void ifDestroyEventCt(void);
void ifShowEventmarkCt(s32 i);
void ifHideEventmarkCt(s32 i);
void ifEventmarkCtThink(struct HSD_GObj* gobj);
void ifLoadEventmarkCtSceneModels(void);
void ifCreateMessage(s32 player, s32 idx, struct Vec3* pos);
void ifDestroyAllEventmarkCt(void);
void ifPauseThink(struct HSD_GObj* gobj);
void ifLoadPauseSceneModels(void);
void ifCreatePause(s32 kind);
void ifDestroyPause(void);
void ifPauseCtThink(struct HSD_GObj* gobj);
void ifLoadPauseCtSceneModels(void);
void ifCreatePauseCt(s32 kind);
void ifDestroyPauseCt(void);
void ifPausePmCtThink(struct HSD_GObj* gobj);
void ifLoadPausePmCtSceneModels(void);
void ifCreateStatChart(s32 a, s32 b);
void ifDestroyPausePmCt(s32 idx);
void ifRemovePauseHUD(void);
void ifLoadPauseGaugeCtSceneModels(void);
void ifDestroyPauseGaugeCt(s32 a, s32 b);
void ifDestroyAllStatCharts(void);
void ifResultFreeThink(struct HSD_GObj* gobj);
void ifLoadResultFreeSceneModels(void);
void ifCreateResultFree(s32 player);
void ifDestroyResultFree(void);
void ifLoadReplaySceneModels(void);
void ifCreateReplay(void);
void ifDestroyReplay(void);
void ifResultTimeScoreThink(struct HSD_GObj* gobj);
void ifLoadResultTimeScoreSceneModels(void);
void ifCreateResultTimeScore(s32 player);
void ifLoadResultTimeNewSceneModels(void);
void ifCreateResultTimeNew(s32 player);
void ifShowCpGoal(void);
void ifHideCpGoal(void);
void ifCpGoalThink(struct HSD_GObj* gobj);
void ifLoadCpGoalSceneModels(void);
void ifCreateOpponentFinishElement(s32 idx);
void ifDestroyCpGoal(void);
void ifShowDamage(s32 idx);
void ifHideDamage(s32 idx);
void ifDamageThink(struct HSD_GObj* gobj);
void ifLoadDamageSceneModels(void);
void ifCreateHitIconElement(s32 a, s32 b, s32 c, s32 d);
void ifDestroyAllDamage(void);
void ifShowLegendaryPieces(s32 idx);
void ifHideLegendaryPieces(s32 idx);
void ifIndexLegendaryPiecesSymbols(void);
void ifCreateLegendaryPiecesPositionModel(s32 a, s32 b);
void ifDestroyAllLegendaryPieces(void);
void ifShowHeight(s32 idx);
void ifHideHeight(s32 idx);
void ifHeightThink(struct HSD_GObj* gobj);
void ifLoadHeightSceneModels(void);
void ifCreateHighJumpOpponentHeightElement(s32 player, s32 idx);
void ifDestroyAllHeight(void);
void ifShowWidth(s32 i);
void ifHideWidth(s32 i);
void ifWidthThink(struct HSD_GObj* gobj);
void ifLoadWidthSceneModels(void);
void ifCreateFlightDistanceMachineIconElement(s32 player, s32 idx);
void ifDestroyAllWidth(void);
void ifShowDistance(s32 i);
void ifHideDistance(s32 i);
void ifDistanceThink(struct HSD_GObj* gobj);
void ifLoadDistanceSceneModels(void);
void ifCreateDistance(s32 player, s32 idx);
void ifDestroyAllDistance(void);
void ifShowStIcon(s32 i);
void ifHideStIcon(s32 i);
void ifStIconThink(struct HSD_GObj* gobj);
void ifLoadStIconSceneModels(void);
void ifCreateStIcon(s32 player, s32 idx);
void ifDestroyAllStIcon(void);
void ifShowScorePt(s32 i);
void ifHideScorePt(s32 i);
void ifLoadScorePtSceneModels(void);
void ifDestroyAllScorePt(void);
void ifShowScorePs(s32 i);
void ifHideScorePs(s32 i);
void ifScorePsThink(struct HSD_GObj* gobj);
void ifLoadScorePsSceneModels(void);
void ifCreateTargetFlightPointsElement(s32 player, s32 idx);
void ifDestroyAllScorePs(void);
void ifShowScoreHj(s32 i);
void ifHideScoreHj(s32 i);
void ifScoreHjThink(struct HSD_GObj* gobj);
void ifLoadScoreHjSceneModels(void);
void ifCreateScoreHj(s32 player, s32 idx);
void ifDestroyAllScoreHj(void);
void ifShowScoreAg(s32 i);
void ifHideScoreAg(s32 i);
void ifScoreAgThink(struct HSD_GObj* gobj);
void ifLoadScoreAgSceneModels(void);
void ifCreateScoreAg(s32 player, s32 idx);
void ifDestroyAllScoreAg(void);
void ifShowLapPt(s32 i);
void ifHideLapPt(s32 i);
void ifLoadLapPtSceneModels(void);
void ifCreateLapPt(s32 player, s32 idx);
void ifDestroyAllLapPt(void);
void ifShowLapTen(s32 i);
void ifHideLapTen(s32 i);
void ifLoadLapTenSceneModels(void);
void ifCreateTargetFlightPointsTotalElement(s32 player, s32 idx);
void ifDestroyAllLapTen(void);
void ifShowDmIcon(s32 i);
void ifHideDmIcon(s32 i);
void ifFreeDmIconData(void* obj);
void ifLoadDmIconSceneModels(void);
void ifCreateDmIcon(s32 player, s32 idx);
void ifDestroyAllDmIcon(void);
void ifShowSafe(s32 i);
void ifHideSafe(s32 i);
void ifLoadSafeSceneModels(void);
void ifDestroyAllSafe(void);
void ifShowOut(s32 i);
void ifHideOut(s32 i);
void ifLoadOutSceneModels(void);
void ifDestroyAllOut(void);
void ifShowRetire(s32 i);
void ifHideRetire(s32 i);
void ifLoadRetireSceneModels(void);
void ifCreateRetire(s32 idx, s32 sub);
void ifDestroyAllRetire(void);
void ifShowSignalGo(s32 i);
void ifHideSignalGo(s32 i);
void ifSignalGoThink(struct HSD_GObj* gobj);
void ifLoadSignalGoSceneModels(void);
void ifCreateSignalGoElement(s32 idx, s32 sub);
void ifDestroyAllSignalGo(void);

struct EvState;
void grEventLighthouse_EnterFinishState(struct EvState* gep);

void ifCreateIgetCt(s32 player, s32 idx, s8 stat, s8 type);
void ifPauseGaugeCtThink(struct HSD_GObj* gobj);

extern struct HSD_ObjAllocData ifData_alloc_data;

extern s32 ifEventTextIds[40];                              /* by event prediction kind */

extern char ifAllFileNames[16][12];                         /* the IfAll*.dat names: IfAll1c., IfAll11s., .. IfAllTmp. */
extern struct HSD_CameraDescFrustum var_ifIndicatorCameraDesc;                                 /* the indicator and map dots cameras' HSD_CObjDesc */
extern struct HSD_ObjAllocData ifCourseLineMap_alloc_data;

#ifdef __cplusplus
}
#endif

#endif
