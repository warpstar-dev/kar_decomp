#ifndef GAME_MNGLOBAL_H
#define GAME_MNGLOBAL_H

/*
 * The menu work area mnGlobal, returned by mnGetGlobal (0x801311E0; refs/kar_wj calls
 * the block MenuContext). Every menu keeps its state at its own offsets of
 * this one block (title at 0xEAC per refs/kar_wj, the player-select menu "Selply" at 0x4DC..).
 *
 * Most of a menu's state is scene-model sets: lbArchive_LoadSections(archive, &set, "ScMenXxx_scene_models", 0)
 * loads `scene_models` (the archive symbol: a NULL-terminated DynamicModelDesc* list, sctypes.h), and the menu builds one
 * GObj per slot from it into `gobj[]`: the first model's joint `(*scene_models)->joint` goes to mnCreateGObj and the model
 * `*scene_models` to the anim restarts (JObj_AddAnimSetFrameAndRate -> JObj_AddAnimSet). The set names
 * below are the archive symbol names each set is loaded from. Unknown space stays padN.
 *
 * Typed so far: camera/light GObjs 0x4.., loading screens 0xF0 and City Trial radar 0x1EC, main menu and
 * options 0x2EC, map select "Selmap" 0x400, player select "Selply" 0x4C0, stadium select and
 * results 0x94C..0xD40, rule select "Selrule" 0xD40..0xEA8, dialogue/progressive/LAN/score board 0x1130..0x1294, title 0xEA8 and clear checker 0xEC8..0x1130.
 */

#include "types.h"
#include "dolphin/gxcolor.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/sctypes.h"

/*
 * A menu scene archive's ScMenXxx_scene_data (Melee's SceneDesc): each archive group of sets below starts with
 * the pointer to it (the menu init stores ScMenSelstadium_scene_data at 0x94C, ScMenResult_scene_data at
 * 0x9AC, ..., ScMenSelrule_scene_data at 0xD40, just before the group's first set). The menu's camera GObj (MnGlobal.camera) is built from *cameras and its light GObj
 * (MnGlobal.light) from **lights (the 0x80139xxx/0x8013Axxx/0x8013Bxxx per-menu camera/light builders).
 */
typedef struct SceneDesc {
    /* 0x0 */ DynamicModelDesc** models;  /* the scene_models sets point into this */
    /* 0x4 */ SceneCameraDesc* cameras;  /* cameras->desc = the camera desc (lbcamera_LoadDescUpdateAspect) */
    /* 0x8 */ struct LightList** lights;  /* lblight.h: lights[0]->desc = the light desc */
    /* 0xC */ SceneFogDesc* fogs;
} SceneDesc;

/* A scene-model set and the menu GObj built from it; MnPlySceneSet has one GObj per player. */
typedef struct MnSceneSet {
    /* 0x0 */ DynamicModelDesc** scene_models;
    /* 0x4 */ HSD_GObj* gobj[1];
} MnSceneSet;

typedef struct MnPlySceneSet {
    /* 0x0 */ DynamicModelDesc** scene_models;
    /* 0x4 */ HSD_GObj* gobj[4];
} MnPlySceneSet;

/*
 * Sets with another GObj count: MnSceneSet<N> holds N GObjs that are not one per player
 * (MnPlySceneSet). The count is the slot spacing (see the menus below).
 */
typedef struct MnSceneSet2 {
    /* 0x0 */ DynamicModelDesc** scene_models;
    /* 0x4 */ HSD_GObj* gobj[2];
} MnSceneSet2;

typedef struct MnSceneSet4 {
    /* 0x0 */ DynamicModelDesc** scene_models;
    /* 0x4 */ HSD_GObj* gobj[4];
} MnSceneSet4;

typedef struct MnSceneSet5 {
    /* 0x0 */ DynamicModelDesc** scene_models;
    /* 0x4 */ HSD_GObj* gobj[5];
} MnSceneSet5;

typedef struct MnSceneSet6 {
    /* 0x0 */ DynamicModelDesc** scene_models;
    /* 0x4 */ HSD_GObj* gobj[6];
} MnSceneSet6;

typedef struct MnSceneSet8 {
    /* 0x0 */ DynamicModelDesc** scene_models;
    /* 0x4 */ HSD_GObj* gobj[8];
} MnSceneSet8;

typedef struct MnSceneSet2x5 {
    /* 0x0 */ DynamicModelDesc** scene_models;
    /* 0x4 */ HSD_GObj* gobj[2][5];
} MnSceneSet2x5;

typedef struct MnSceneSet2x5x5 {
    /* 0x0 */ DynamicModelDesc** scene_models;
    /* 0x4 */ HSD_GObj* gobj[2][5][5];
} MnSceneSet2x5x5;

typedef struct MnSceneSet10 {
    /* 0x0 */ DynamicModelDesc** scene_models;
    /* 0x4 */ HSD_GObj* gobj[10];
} MnSceneSet10;

/* ScMenCursor1 (mainmenu.cursor1): a 2 x 6 grid of cursor GObjs, gobj[a][b] (mnCreateCursor1 creates, mnSetOptionNameFrame.. use) */
typedef struct MnMainMenuCursor1Set {
    /* 0x0 */ DynamicModelDesc** scene_models;
    /* 0x4 */ HSD_GObj* gobj[2][6];
} MnMainMenuCursor1Set;

typedef struct MnSceneSet18 {
    /* 0x0 */ DynamicModelDesc** scene_models;
    /* 0x4 */ HSD_GObj* gobj[18];
} MnSceneSet18;

/* ScMenSelplyHnum (and Handi): two GObjs (digits) per player */
typedef struct MnPlyDigitSet {
    /* 0x0 */ DynamicModelDesc** scene_models;
    /* 0x4 */ HSD_GObj* gobj[4][2];
} MnPlyDigitSet;

/* ScMenSelplySicon: the select-icon set, 20 GObjs */
typedef struct MnSiconSet {
    /* 0x0 */ DynamicModelDesc** scene_models;
    /* 0x4 */ HSD_GObj* gobj[20];
} MnSiconSet;

/*
 * The player-select menu keeps three copies of its sets, one per scene archive (ScMenSelply_scene_data,
 * ScMenSelplym2d_scene_data, ScMenSelplyCt_scene_data). The 3D and Ct copies have the same layout; each
 * member is loaded from ScMenSelply<Name>[m2d|Ct]_scene_models. Where two archive symbols load the same
 * slot (BoardCt/Board2Ct, CposCt/Cpos2Ct, PstartCt/Pstart2Ct) the menu picks one of them.
 */
typedef struct MnSelplySets {
    /* 0x000 */ SceneDesc* scene_data; /* ScMenSelply_scene_data / ScMenSelplyCt_scene_data */
    /* 0x004 */ MnSceneSet bg;
    /* 0x00C */ MnSceneSet panel;
    /* 0x014 */ MnSceneSet score;
    /* 0x01C */ MnPlySceneSet cursor0;
    /* 0x030 */ MnSceneSet board;
    /* 0x038 */ MnPlyDigitSet handi;
    /* 0x05C */ MnSiconSet sicon;
    /* 0x0B0 */ MnPlySceneSet sicon2;
    /* 0x0C4 */ MnSceneSet cpos;
    /* 0x0CC */ MnSceneSet ipos;
    /* 0x0D4 */ MnPlySceneSet cursor1;
    /* 0x0E8 */ MnPlySceneSet cursor2;
    /* 0x0FC */ MnPlySceneSet cursor3;
    /* 0x110 */ MnPlySceneSet cursor5;
    /* 0x124 */ MnPlySceneSet win;
    /* 0x138 */ MnSceneSet pstart;
    /* 0x140 */ MnPlySceneSet entry;
    /* 0x154 */ MnPlySceneSet cursor6;
    /* 0x168 */ MnPlyDigitSet hnum;
    /* 0x18C */ MnPlySceneSet abtn;
} MnSelplySets; /* size 0x1A0 */

typedef struct MnSelplyM2dSets {
    /* 0x000 */ SceneDesc* scene_data; /* ScMenSelplym2d_scene_data */
    /* 0x004 */ MnSceneSet bg;
    /* 0x00C */ MnSceneSet panel;
    /* 0x014 */ MnSceneSet pstart;
    /* 0x01C */ MnSceneSet score;
    /* 0x024 */ MnSceneSet pos;
    /* 0x02C */ MnPlySceneSet cursor0;
    /* 0x040 */ MnSceneSet board;
    /* 0x048 */ MnPlySceneSet entry;
    /* 0x05C */ MnPlySceneSet weight;
    /* 0x070 */ MnPlySceneSet cplv;
    /* 0x084 */ MnPlySceneSet special;
    /* 0x098 */ MnPlySceneSet win;
    /* 0x0AC */ MnPlySceneSet pmark;
    /* 0x0C0 */ MnPlySceneSet handi;
    /* 0x0D4 */ MnPlySceneSet cursor1;
    /* 0x0E8 */ MnPlySceneSet star;
    /* 0x0FC */ MnPlySceneSet startype;
    /* 0x110 */ MnPlySceneSet win2;
    /* 0x124 */ MnPlySceneSet pmark2;
    /* 0x138 */ MnPlySceneSet abtn;
} MnSelplyM2dSets; /* size 0x14C */

/*
 * Stadium select (0x94C) and results (0x9AC..0xD40), named the same way. Sets whose slot is not 8 or 0x14
 * bytes are written inline with gobj[] sized from the slot spacing (guess where no user indexes past gobj[0]).
 */
typedef struct MnSelstadiumSets {
    /* 0x000 */ SceneDesc* scene_data; /* ScMenSelstadium_scene_data */
    /* 0x004 */ MnSceneSet bg;
    /* 0x00C */ MnSceneSet window;
    /* 0x014 */ MnSceneSet cursor;
    /* 0x01C */ MnSceneSet pos;
    /* 0x024 */ MnSceneSet8 newmark;
    /* 0x048 */ MnSceneSet scroll;
    /* 0x050 */ MnSceneSet sicon;
    /* 0x058 */ MnSceneSet kicon;
} MnSelstadiumSets; /* size 0x60, ScMenSelstadium_scene_data */

typedef struct MnResultSets {
    /* 0x000 */ SceneDesc* scene_data;   /* ScMenResult_scene_data */
    /* 0x004 */ MnSceneSet bg;
    /* 0x00C */ MnSceneSet map;
    /* 0x014 */ MnSceneSet board;
    /* 0x01C */ MnSceneSet plynum;
    /* 0x024 */ MnSceneSet retire;
    /* 0x02C */ MnSceneSet ready;
    /* 0x034 */ MnSceneSet rank;
    /* 0x03C */ MnPlySceneSet sicon;
    /* 0x050 */ MnSceneSet5 kicon;
    /* 0x068 */ MnSceneSet rpos;
    /* 0x070 */ MnPlySceneSet allrank;
    /* 0x084 */ MnSceneSet4 siconbig;
    /* 0x098 */ SceneDesc* scene_data2;  /* ScMenResult2_scene_data */
    /* 0x09C */ MnSceneSet bg2;
    /* 0x0A4 */ MnSceneSet map2;
    /* 0x0AC */ MnSceneSet board2;
    /* 0x0B4 */ MnSceneSet2 plynum2;
    /* 0x0C0 */ MnSceneSet pos2;
    /* 0x0C8 */ MnSceneSet2 ready2;
    /* 0x0D4 */ MnSceneSet2 rank2;
    /* 0x0E0 */ MnPlySceneSet sicon2;
    /* 0x0F4 */ MnSceneSet6 kicon2;
    /* 0x110 */ MnSceneSet rpos2;
    /* 0x118 */ MnPlySceneSet allrank2;
    /* 0x12C */ MnSceneSet2 retire2;
    /* 0x138 */ MnSceneSet4 siconbig2;
    /* 0x14C */ SceneDesc* scene_data4;  /* ScMenResult4_scene_data */
    /* 0x150 */ MnSceneSet bgA4;
    /* 0x158 */ MnSceneSet bgB4;
    /* 0x160 */ MnSceneSet map4;
    /* 0x168 */ MnSceneSet boardA4;
    /* 0x170 */ MnSceneSet boardB4;
    /* 0x178 */ MnSceneSet pos4;
    /* 0x180 */ MnPlySceneSet ready4;
    /* 0x194 */ MnPlySceneSet rank4;
    /* 0x1A8 */ MnPlySceneSet sicon4;
    /* 0x1BC */ MnPlySceneSet kicon4;
    /* 0x1D0 */ MnPlySceneSet na4;
    /* 0x1E4 */ MnPlySceneSet retire4;
    /* 0x1F8 */ MnSceneSet4 siconbig4;
} MnResultSets; /* size 0x20C, ScMenResult/Result2/Result4_scene_data (2/4/A4/B4 = the 2- and 4-player layouts) */

typedef struct MnResultM2dSets {
    /* 0x000 */ SceneDesc* scene_data;        /* ScMenResultm2d_scene_data */
    /* 0x004 */ SceneDesc* plym2d_scene_data; /* ScMenResultPlym2d_scene_data */
    /* 0x008 */ HSD_GObj* camera;             /* from scene_data (mnCreateResultm2dBgCObj) */
    /* 0x00C */ HSD_GObj* plym2d_camera;      /* from plym2d_scene_data (mnCreateResultPlym2dCObj) */
    /* 0x010 */ HSD_GObj* plym2d_light;       /* from plym2d_scene_data (mnCreateResultPlym2dLObj) */
    /* 0x014 */ MnSceneSet bg;
    /* 0x01C */ MnSceneSet map;
    /* 0x024 */ MnSceneSet board;
    /* 0x02C */ MnSceneSet pos;
    /* 0x034 */ MnPlySceneSet rankbase;
    /* 0x048 */ MnPlySceneSet rank;
    /* 0x05C */ MnSceneSet4 star;
} MnResultM2dSets; /* size 0x70, ScMenResultm2d/ResultPlym2d_scene_data */

typedef struct MnResultCtSets {
    /* 0x000 */ SceneDesc* scene_data; /* ScMenResultCt_scene_data */
    /* 0x004 */ MnSceneSet bg;
    /* 0x00C */ MnSceneSet frame;
    /* 0x014 */ MnSceneSet frame2;
    /* 0x01C */ MnSceneSet frame4;
    /* 0x024 */ MnSceneSet rpos;
    /* 0x02C */ MnPlySceneSet allrank;
    /* 0x040 */ MnPlySceneSet sicon;
    /* 0x054 */ MnSceneSet8 kicon;
    /* 0x078 */ MnSceneSet title;
    /* 0x080 */ MnSceneSet pos;
    /* 0x088 */ MnPlySceneSet winner;
    /* 0x09C */ MnSceneSet board;
    /* 0x0A4 */ MnSceneSet board2;
    /* 0x0AC */ MnSceneSet board4;
    /* 0x0B4 */ MnPlySceneSet rank;
    /* 0x0C8 */ MnPlySceneSet ready;
    /* 0x0DC */ MnPlySceneSet na;
    /* 0x0F0 */ MnPlySceneSet retire;
    /* 0x104 */ MnSceneSet4 siconbig;
} MnResultCtSets; /* size 0x118, ScMenResultCt_scene_data */

/*
 * The main menu and its option screens at 0x2EC, loaded by the menu init (MainMenu_Init: mnLoadBgSceneModels Bg ..
 * mnLoadOpsndcursor3SceneModels Opsndcursor3); members named after their ScMen<Name>_scene_models symbols. gobj[] count of
 * cursorpos is from the slot spacing, cursor1's [2][6] from its users' a * 0x18 + b * 4 index. mnLoadModeMarkSceneModels loads ScMenMarkAr/Ur/Ct into mark_models[0..2].
 */
typedef struct MnMainMenuSets {
    /* 0x000 */ MnSceneSet bg;
    /* 0x008 */ MnSceneSet panel;
    /* 0x010 */ MnSceneSet movie;
    /* 0x018 */ MnSceneSet dvd;
    /* 0x020 */ MnSceneSet cursor;
    /* 0x028 */ MnSceneSet2 cursorpos;
    /* 0x034 */ MnMainMenuCursor1Set cursor1;
    /* 0x068 */ MnSceneSet mark;
    /* 0x070 */ DynamicModelDesc** mark_models[3]; /* ScMenMarkAr / Ur / Ct_scene_models (mnLoadModeMarkSceneModels) */
    /* 0x07C */ HSD_GObj* mark_gobj;     /* the one mark GObj, built from mark_models[0] / [1] / [2] (mnCreateMarkAr / mnCreateMarkUr / mnCreateMarkCt) */
    /* 0x080 */ MnSceneSet opmovcursor;
    /* 0x088 */ MnSceneSet opdelpanel;
    /* 0x090 */ MnSceneSet opdelcursor;
    /* 0x098 */ MnSceneSet opdelwin;
    /* 0x0A0 */ MnSceneSet oprumpanel;
    /* 0x0A8 */ MnPlySceneSet oprumcont;
    /* 0x0BC */ MnPlySceneSet oprumnocon;
    /* 0x0D0 */ MnPlySceneSet oprumonoff;
    /* 0x0E4 */ MnSceneSet opsndpanel;
    /* 0x0EC */ MnSceneSet opsndcursor0;
    /* 0x0F4 */ MnSceneSet opsndframe;
    /* 0x0FC */ MnSceneSet opsndcursor1;
    /* 0x104 */ MnSceneSet opsndcursor2;
    /* 0x10C */ MnSceneSet opsndcursor3;
} MnMainMenuSets; /* size 0x114 */

/*
 * Map select "Selmap" 0x400 (ScMenSelmap_scene_data) and its 2D copy 0x460 (ScMenSelmapm2d_scene_data). cursor has 10 GObjs (mnDestroySelmapCursor / mnDestroySelmapCursorm2d free 10).
 */
typedef struct MnSelmapSets {
    /* 0x00 */ SceneDesc* scene_data; /* ScMenSelmap_scene_data */
    /* 0x04 */ MnSceneSet bg;
    /* 0x0C */ MnSceneSet frame;
    /* 0x14 */ MnSceneSet10 cursor;
    /* 0x40 */ MnSceneSet panorama;
    /* 0x48 */ MnSceneSet selcursor;
    /* 0x50 */ MnSceneSet pos;
    /* 0x58 */ MnSceneSet score;
} MnSelmapSets; /* size 0x60 */

typedef struct MnSelmapM2dSets {
    /* 0x00 */ SceneDesc* scene_data; /* ScMenSelmapm2d_scene_data */
    /* 0x04 */ MnSceneSet bg;
    /* 0x0C */ MnSceneSet frame;
    /* 0x14 */ MnSceneSet panorama;
    /* 0x1C */ MnSceneSet pos;
    /* 0x24 */ MnSceneSet10 cursor;
    /* 0x50 */ MnSceneSet selcursor;
    /* 0x58 */ MnSceneSet score;
} MnSelmapM2dSets; /* size 0x60 */

/*
 * Rule select "Selrule" 0xD40 (ScMenSelrule_scene_data). Bg is loaded from ScMenSelruleBg, -Bgm2d or -BgCt.
 * The gobj[] shapes come from the users' index strides: frame/cpos [a0 * 0x14 + a1 * 4] (mnDeselectSelruleFrame,
 * mnGetSelruleCposScale), contents [a0 * 0x64 + a1 * 0x14 + a2 * 4] (mnHideSelruleContents), fpos [i * 4] (mnSlideSelruleFposOutRight).
 */
typedef struct MnSelruleSets {
    /* 0x000 */ SceneDesc* scene_data; /* ScMenSelrule_scene_data */
    /* 0x004 */ MnSceneSet bg;
    /* 0x00C */ MnSceneSet panel;
    /* 0x014 */ MnSceneSet2 fpos;
    /* 0x020 */ MnSceneSet2x5 frame;
    /* 0x04C */ MnSceneSet2 frame2;
    /* 0x058 */ MnSceneSet2x5 cpos;
    /* 0x084 */ MnSceneSet2x5x5 contents;
    /* 0x150 */ MnSceneSet num;
    /* 0x158 */ MnSceneSet stadium;
    /* 0x160 */ MnSceneSet cursor;
} MnSelruleSets; /* size 0x168 */

/*
 * The loading screens 0xF0 (ScMenLoading_scene_data, stored by mnLoadLoadingScene). title: the "now loading" title of
 * the menu being entered, ScMenLoading<Selrule, Selmap, Selmapm2d, Selply, Selplym2d, Selplyct, Selstadium, Airride,
 * Ueride, City, Stadium>_scene_models in that order (mnCreateLoadingTitle indexes it, gobj is the shown one). course: the
 * course cards, ScMenLoadingAirride<Plt Mag Snd Cld Air Val Stl Chk Gax> [0..8] (mnLoadLoadingAirrideCourseSceneModels),
 * ScMenLoadingUeride<Grs Snd Sky Fir Rck Wtr Irn> [9..15] (mnLoadLoadingUerideCourseSceneModels) and ScMenLoadingStadium<Zero .. SubPlt>
 * [16..45] (fn_mnLoadLoadingStadiumCourseSceneModels); mnCreateLoadingStadiumName indexes it.
 */
typedef struct MnLoadingTitleSet {
    /* 0x00 */ DynamicModelDesc** scene_models[11];
    /* 0x2C */ HSD_GObj* gobj;
} MnLoadingTitleSet; /* size 0x30 */

typedef struct MnLoadingCourseSet {
    /* 0x00 */ DynamicModelDesc** scene_models[46];
    /* 0xB8 */ HSD_GObj* gobj[2];
} MnLoadingCourseSet; /* size 0xC0 */

typedef struct MnLoadingSets {
    /* 0x00 */ SceneDesc* scene_data; /* ScMenLoading_scene_data */
    /* 0x04 */ MnLoadingTitleSet title;
    /* 0x34 */ MnLoadingCourseSet course;
    /* 0xF4 */ MnSceneSet stadiumload;
} MnLoadingSets; /* size 0xFC */

/*
 * City Trial radar 0x1EC, loaded by mnInitRadarct (MnRadarctAll): scene_data = ScMenRadarct_scene_data (the menu
 * camera/light at 0x8/0xC and camera here), scene_data2 = ScMenRadarct2_scene_data (one camera per player,
 * mnCreateRadarctPlayerCObjs, and light, mnCreateRadarctPlayerLObj). frame2/frame4 are picked by player count (mnCreateRadarctFrame).
 */
typedef struct MnRadarctSets {
    /* 0x00 */ HSD_GObj* cameras[4];  /* from scene_data2 */
    /* 0x10 */ HSD_GObj* camera;      /* from scene_data (fn_mnCreateRadarCtCamera) */
    /* 0x14 */ HSD_GObj* light;       /* from scene_data2 */
    /* 0x18 */ SceneDesc* scene_data;  /* ScMenRadarct_scene_data */
    /* 0x1C */ SceneDesc* scene_data2; /* ScMenRadarct2_scene_data */
    /* 0x20 */ MnSceneSet bg;
    /* 0x28 */ MnSceneSet pos;
    /* 0x30 */ DynamicModelDesc** frame2;           /* ScMenRadarctFrame2_scene_models */
    /* 0x34 */ DynamicModelDesc** frame4;           /* ScMenRadarctFrame4_scene_models */
    /* 0x38 */ HSD_GObj* frame_gobj;
    /* 0x3C */ MnPlySceneSet plynm;
    /* 0x50 */ MnSceneSet loading;
    /* 0x58 */ MnPlySceneSet icon;
    /* 0x6C */ struct { DynamicModelDesc** scene_models; HSD_GObj* gobj[4][9]; } gauge;
} MnRadarctSets; /* size 0x100 */

/*
 * Dialogue 0x1130 (ScMenDialogue_scene_data, mnInitDialogue), the progressive-scan prompt 0x1148
 * (ScMenProgressive_scene_data; its one GObj is built from scene_data->models, mnCreateProgressiveCompletePanel), LAN 0x1150
 * (ScMenLan_scene_data) and the score board "Sboard" 0x119C (ScMenSboard_scene_data, mnInitSboard). Sboard num/sicon/kicon free 18 GObjs (mnBestrapNumDestroy, mnBestrapKiconDestroy).
 */
typedef struct MnDialogueSets {
    /* 0x00 */ SceneDesc* scene_data; /* ScMenDialogue_scene_data */
    /* 0x04 */ MnSceneSet bg;
    /* 0x0C */ MnSceneSet2 cursor;
} MnDialogueSets; /* size 0x18 */

typedef struct MnProgressiveSets {
    /* 0x00 */ SceneDesc* scene_data; /* ScMenProgressive_scene_data */
    /* 0x04 */ HSD_GObj* gobj;
} MnProgressiveSets; /* size 0x8 */

typedef struct MnLanSets {
    /* 0x00 */ SceneDesc* scene_data; /* ScMenLan_scene_data */
    /* 0x04 */ MnSceneSet bg;
    /* 0x0C */ MnSceneSet number;
    /* 0x14 */ MnSceneSet dialogue;
    /* 0x1C */ MnSceneSet connect;
    /* 0x24 */ MnSceneSet wait;
    /* 0x2C */ MnSceneSet select;
    /* 0x34 */ MnSceneSet airride;
    /* 0x3C */ MnSceneSet city;
    /* 0x44 */ MnSceneSet time;
} MnLanSets; /* size 0x4C */

typedef struct MnSboardSets {
    /* 0x00 */ SceneDesc* scene_data; /* ScMenSboard_scene_data */
    /* 0x04 */ MnSceneSet bg;
    /* 0x0C */ MnSceneSet pos;
    /* 0x14 */ MnSceneSet18 num;
    /* 0x60 */ MnSceneSet18 sicon;
    /* 0xAC */ MnSceneSet18 kicon;
} MnSboardSets; /* size 0xF8 */

/*
 * The title screen 0xEA8 (MnTitleAll.dat: TitleScreen_Init loads ScMenTitle_scene_data/_KirbyCamera/_KirbyLights,
 * mnLoadTitleSceneModels the Bg/Fg scene_models; mnCreateTitle builds bg and fg, mnDestroyTitle frees them;
 * TitleScreen_CreateCObj builds kirby_camera, mnFreeGlobal frees it). */
typedef struct MnTitleSets {
    /* 0x00 */ SceneDesc* scene_data;  /* ScMenTitle_scene_data */
    /* 0x04 */ DynamicModelDesc** bg_scene_models;  /* ScMenTitleBg_scene_models */
    /* 0x08 */ DynamicModelDesc** fg_scene_models;  /* ScMenTitleFg_scene_models */
    /* 0x0C */ HSD_GObj* bg;
    /* 0x10 */ HSD_GObj* fg;
    /* 0x14 */ HSD_GObj* kirby_camera; /* built from kirby_camera_desc */
    /* 0x18 */ union HSD_CObjDesc* kirby_camera_desc; /* ScMenTitle_KirbyCamera (lbcamera_LoadDescUpdateAspect) */
    /* 0x1C */ struct LightList** kirby_lights;          /* ScMenTitle_KirbyLights (LObj_CreateAll) */
} MnTitleSets; /* size 0x20 */

/*
 * The clear checker 0xEC8 (MnClCheckAll.dat: mnInitClearchecker stores ScMenClearchecker_scene_data,
 * mnclearchecker_LoadSceneModelSet loads every ScMenClearchecker<Name>_scene_models in this order). The 120 cells are
 * built from the Gray/Red/Green/Purple1 models (cell_scene_models[kind]; kind 3 is purple_scene_models[0]), the 5
 * purple marks from Purple1/Purple2; one frame GObj from Frame1..3.
 */
typedef struct MnClearcheckerSets {
    /* 0x000 */ SceneDesc* scene_data;          /* ScMenClearchecker_scene_data */
    /* 0x004 */ MnSceneSet bg;                  /* ScMenClearcheckerBg */
    /* 0x00C */ HSD_GObj* ctrl;                 /* model-less proc GObj (GObj_Create(0x26, 0x1E, 0)) */
    /* 0x010 */ DynamicModelDesc** frame_scene_models[3];    /* ScMenClearcheckerFrame1..3 */
    /* 0x01C */ HSD_GObj* frame;
    /* 0x020 */ MnSceneSet pos;                 /* ScMenClearcheckerPos */
    /* 0x028 */ DynamicModelDesc** cell_scene_models[3];     /* ScMenClearcheckerGray/Red/Green */
    /* 0x034 */ DynamicModelDesc** purple_scene_models[2];   /* ScMenClearcheckerPurple1/Purple2 */
    /* 0x03C */ MnSceneSet gold;                /* ScMenClearcheckerGold */
    /* 0x044 */ HSD_GObj* cell[120];
    /* 0x224 */ HSD_GObj* purple[5];
    /* 0x238 */ MnSceneSet cross;               /* ScMenClearcheckerCross */
    /* 0x240 */ MnSceneSet prize1;              /* ScMenClearcheckerPrize1 */
    /* 0x248 */ MnSceneSet prize2;              /* ScMenClearcheckerPrize2 */
    /* 0x250 */ MnSceneSet complete;            /* ScMenClearcheckerComplete */
    /* 0x258 */ MnSceneSet cursor;              /* ScMenClearcheckerCursol (sic) */
    /* 0x260 */ MnSceneSet win;                 /* ScMenClearcheckerWin */
} MnClearcheckerSets; /* size 0x268 */

/*
 * the current menu's SIS text objects (sislib), MnGlobal 0x28..0x90.  canvas is the text canvas
 * HSD_SisLib_CreateTextCanvas returns (mnCreateSisCanvas / mnCreateSisDialogueCanvas store it); every text the
 * menus make with HSD_SisLib_Create / HSD_SisLib_CreateGObj(0, canvas, ..) goes into one of the slots, and
 * mnDestroySisTexts / mnDestroyAllSisTextWindows destroys them all: text[0..4] one by one, then var_slot_text[8], win_count_text[4] and
 * var_result_texts[8] in flat loops (the 2-D [4][2] the per-player users index compiles those loops 32 bytes longer, so the
 * player users index var_slot_text[idx * 2 + k]).  u8 canvas: every load is lbz (the stores are stb of the s32 return).
 * text[0] is the menu description (mnSetDescription).
 */
typedef struct MnSisTexts {
    /* 0x00 */ u8 canvas;
    /* 0x04 */ struct HSD_Text* text[5];
    /* 0x18 */ struct HSD_Text* var_slot_text[8]; /* the texts per player slot / list row: [slot], or [slot * 2 + k] where a slot has two, or [4 + slot] for the second row of the result boards (machine names of the select windows, stadium names, the result boards' times, distances and counts: the mnCreate..Text functions) */
    /* 0x38 */ struct HSD_Text* win_count_text[4]; /* [slot]: the City Trial result boards' win counts (mnCreateResultBoardCtWinCountText / Board2Ct / Board4Ct, destroyed by mnDestroySisWinCountText) */
    /* 0x48 */ struct HSD_Text* var_result_texts[8];
} MnSisTexts; /* size 0x68 */

/*
 * MnGlobal 0x1294..0x1307, the best-record (bestrap) board's SIS texts (mnbestrapsicon): canvas is
 * HSD_SisLib_CreateTextCanvas's result (mnCreateSisBestrapCanvas, s8 store), stage_name[] the
 * stage name per line (mnBestrapSnameDisp; mnBestrapSnameDestroy frees 9; the
 * creator accepts line 9, which would be record[0]), record[] the value per line side (line + 9 for side 1,
 * mnCreateRecordValueTextForLineSide; DestroyRecordValueTextHandles frees 18).
 */
typedef struct MnBestrapTexts {
    /* 0x00 */ u8 canvas;
    /* 0x04 */ struct HSD_Text* stage_name[9];
    /* 0x28 */ struct HSD_Text* record[18];
    u8 pad70[0x74 - 0x70];
} MnBestrapTexts; /* size 0x74 */

typedef struct MnGlobal {
    /* 0x000 */ u8 draw_enabled; /* the menu cameras draw only while set: mnCObjThink / mnLoadingCameraGX test it (mnIsDrawEnabled); set by the menu scene loaders and mnEnableDraw, cleared by mnDisableDraw (progressive-scan prompt) */
    u8 pad1[3];
    /* 0x004 */ SceneDesc* common_scene_data; /* ScMenCommon_scene_data (MainMenu_Init) */
    /* 0x008 */ HSD_GObj* camera; /* the current menu's camera, built from its scene_data->cameras */
    /* 0x00C */ HSD_GObj* light;  /* and its light, from scene_data->lights (the title's: kirby_lights) */
    /* 0x010 */ HSD_GObj* camera2;    /* a second camera (mnCreateResultFrontCObj / mnCreateResult2FrontCObj / mnCreateResultCtFrontCObj) */
    /* 0x014 */ HSD_GObj* camera3;    /* a third camera (the result screens: mnCreateResultEffectCObj and its 2 / 4 / m2d / Ct twins) */
    /* 0x018 */ struct HSD_GObj* fog; /* lbBgFlashCreate on camera3's CObj (mnCreateResultFog); fn_lbBgFlashDestroy frees it (mnExitResult) */
    u8 pad1C[0x20 - 0x1C];
    /* 0x020 */ u64 effect;     /* efRequest(0, 0x11179, ..) handle (mnRequestResultEffect); -1 = none (mnInitGlobal); efKillByKey ends it */
    /* 0x028 */ MnSisTexts sis;
    /* 0x090 */ s32 preload[23]; /* per menu file: mnPreloadMenuFiles calls mnPreloadMenuFile(i) for every set flag; the loaders set theirs */
    /* 0x0EC */ HSD_GObj* loading_camera; /* mnCreateLoadingCObj: built from loading.scene_data->cameras (GX mnLoadingCameraGX) */
    /* 0x0F0 */ MnLoadingSets loading;     /* ScMenLoading_scene_data */
    /* 0x1EC */ MnRadarctSets radarct;     /* ScMenRadarct/Radarct2_scene_data */
    /* 0x2EC */ MnMainMenuSets mainmenu;
    /* 0x400 */ MnSelmapSets selmap;       /* ScMenSelmap_scene_data */
    /* 0x460 */ MnSelmapM2dSets selmapm2d; /* ScMenSelmapm2d_scene_data */
    /* 0x4C0 */ MnSelplySets selply;       /* ScMenSelply_scene_data */
    /* 0x660 */ MnSelplyM2dSets selplym2d; /* ScMenSelplym2d_scene_data */
    /* 0x7AC */ MnSelplySets selplyct;     /* ScMenSelplyCt_scene_data */
    /* 0x94C */ MnSelstadiumSets selstadium;
    /* 0x9AC */ MnResultSets result;
    /* 0xBB8 */ MnResultM2dSets resultm2d;
    /* 0xC28 */ MnResultCtSets resultct;
    /* 0xD40 */ MnSelruleSets selrule;
    /* 0xEA8 */ MnTitleSets title;               /* ScMenTitle_scene_data */
    /* 0xEC8 */ MnClearcheckerSets clearchecker; /* ScMenClearchecker_scene_data */
    /* 0x1130 */ MnDialogueSets dialogue;
    /* 0x1148 */ MnProgressiveSets progressive;
    /* 0x1150 */ MnLanSets lan;
    /* 0x119C */ MnSboardSets sboard;
    /* 0x1294 */ MnBestrapTexts bestrap;
} MnGlobal; /* size 0x1308 (symbols.txt mnGlobal; mnInitGlobal clears it whole) */

#ifdef __cplusplus
extern "C" {
#endif

MnGlobal* mnGetGlobal(void);

struct HSD_Archive;

/* 0x801311EC..0x8013128C: each returns the address of one menu's archive slot (an .sbss word holding the HSD_Archive*
 * the menu's scene sets are loaded from: lbArchive_LoadSections(*fn_X(), &d-><menu>.<set>, ..)). The comment is the
 * MnGlobal member whose sets the callers load. */
struct HSD_Archive** mnGetMainMenuArchive(void); /* mainmenu */
struct HSD_Archive** mnGetSelruleArchive(void); /* selrule */
struct HSD_Archive** mnGetSelmapArchive(void); /* selmap */
struct HSD_Archive** mnGetSelmapm2dArchive(void); /* selmapm2d */
struct HSD_Archive** mnGetSelplyArchive(void); /* selply */
struct HSD_Archive** mnGetSelplym2dArchive(void); /* selplym2d */
struct HSD_Archive** mnGetSelplyCtArchive(void); /* selplyct */
struct HSD_Archive** mnGetLoadingArchive(void);
struct HSD_Archive** mnGetLoadingAirrideArchive(void);
struct HSD_Archive** mnGetLoadingUerideArchive(void);
struct HSD_Archive** mnGetLoadingCityArchive(void);
struct HSD_Archive** mnGetLoadingStadiumArchive(void); /* loading */
struct HSD_Archive** mnGetRadarctArchive(void); /* radarct */
struct HSD_Archive** mnGetSelstadiumArchive(void); /* selstadium */
struct HSD_Archive** mnGetResultArchive(void); /* result */
struct HSD_Archive** mnGetResult2Archive(void); /* result */
struct HSD_Archive** mnGetResult4Archive(void); /* result */
struct HSD_Archive** mnGetResultm2dArchive(void); /* resultm2d */
struct HSD_Archive** mnGetResultCtArchive(void); /* resultct */
struct HSD_Archive** mnGetTitleArchive(void);

extern GXColor mnBackgroundColors[5];
extern GXColor var_mnMarkSpinColors[6];
extern GXColor var_mnMarkColors[6];
/* the menu archives behind the mnGet*Archive getters */

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif
s32 FL_GetSceneModelNum(SceneDesc* p);
DynamicModelDesc* FL_FindModelByName(const SceneDesc* scene, const char* name);
s32 FL_GetSceneLightNum(SceneDesc* p);
#ifdef __cplusplus
}
#endif

#endif
