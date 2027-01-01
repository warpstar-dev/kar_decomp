#ifndef _GAME_A2D_RACEINFO_H_
#define _GAME_A2D_RACEINFO_H_

/*
 * RaceInfo: the info block KirbyMgr's ctor takes (__ct__8KirbyMgrFP6ArcHdrP6ArcHdrP6ArcHdrPC8RaceInfo, a2d_kirbymgr.cpp) and keeps
 * at KirbyMgr::info; it hands the same pointer on to ItemMgr::ItemMgr. one layout for the
 * three views in a2d_kirbymgr.cpp (the ctor, KirbyMgr_CreateKirby and KirbyMgr_Update read it through KirbyMgr::info); only the bytes
 * they read are named.
 */

#include "types.h"

typedef struct RacePlayerInfo {
    s8 kind;                /* +0: 0 a human player (GameModeRace reads the pad of every kind-0 player, a2d_gamemodenormal.cpp), 1 a CPU
                             * (GameModeTuning's TuningControl.useCpu, the CPU sound mode: __ct__14GameModeTuningFP25GameModeOperate_Component), >= 2 the slot is empty
                             * (< 2: the KirbyMgr ctor, the HUD a2d_racepanel.cpp take the player) */
    s8 color;               /* +1: the player colour 0..7: Kirby ctor argument 5 (KirbyMgr_CreateKirby; Kirby::color), the HUD's
                             * per-colour frame (a2d_racepanel.cpp); the Top Ride setup writes it (gmSetTopRideColor) */
    u8 handicap;            /* +2: the handicap level; / 4 it is the Kirby ctor's last argument (KirbyMgr_CreateKirby)
                             * and Kirby::handicap, which KirbyMgr_Update refreshes each frame (gmSetTopRideHandicap,
                             * the debug rule menu's ハンデ row). GameModeTuning passes it as TuningControl's CPU level
                             * (__ct__14GameModeTuningFP25GameModeOperate_Component) */
    s8 cpu_level;           /* +3: the CPU level 0..4 (gmSetTopRideCpuLevel, the debug rule menu's ＣＰＵ row):
                             * GameModeCountDown builds CpuControl(kirby, cpu_level) for a CPU entry (a2d_gamemodenormal.cpp
                             * setPolicies); GameSession_Kirby_Update grants box ByteArray_1[course].id + 2 when a CPU
                             * entry (kind != 0) has 4 */
    u8 x4;
    s8 rumble;              /* +5: the player's rumble option: a human player (kind 0) with it set gets RumbleMgr::padEnabled[i] = 1
                             * (KirbyMgr_CreateKirby) */
    s8 var_port;            /* +6: gmSetTopRidePort; gmInitData stores the port here and in +7 */
    s8 x7;
    u8 radioControl;        /* +8: 1 = the Steer Star control (GmTopRideSel.machine: 0 Free Star, 1 Steer Star; the
                             * debug rule menu's per-player スター row): Kirby ctor argument 3 (KirbyMgr_CreateKirby,
                             * unless mode == 3), Kirby::radioControl (the GameModeOperate_Component ctor) */
} RacePlayerInfo;           /* 9 */

/* the results of the race, copied as one block */
typedef struct RaceInfoResult {
    u8 resultRank[4];       /* 0x00 per player: GameModeRace's update (Update__12GameModeRaceFv) stores Kirby::resultRank (GetResultRank) when the
                             * player finishes */
    u8 finished[4];               /* 0x04 per player: TopRide_CheckSessionFinalizeObjectives stores KirbyHandle::IsFinished() != 0 (with resultRank /
                             * raceFrames) */
    u32 raceFrames[4];      /* 0x08 per player: the same update stores Kirby::raceFrames (GetRaceFrames) */
    s64 recordDate;         /* 0x18: OSGetTime() when GameSession_Kirby_Update stores a new course record (with courseRecord / var_sessionRecord) */
    s32 courseRecord;       /* 0x20 the debug WidgetPlayCount's last row (コースレコード, OnOpen__15WidgetPlayCountFv); TopRide_CheckSessionFinalizeObjectives stores
                             * min(var_sessionRecord, this race's time) at the end of a Top Ride race (0x7FFFFFFF -> 0), GameSession_GetCourseRecord reads 0 as 0x7FFFFFFF */
    u8 pad24[0x28 - 0x24];
    s32 var_sessionRecord;                /* 0x28: the record made since Race2D_MinorLoad (0x7FFFFFFF = none), which
                             * TopRide_CheckSessionFinalizeObjectives / the GameSession ctor fold into courseRecord;
                             * GameSession_Kirby_Update sets both on a new record */
    s32 var_storedRecord;                   /* 0x2C: Race2D_MinorLoad stores the course's stored record here and in courseRecord for
                             * modes 1 / 2 */
    u8 var_useRumbleMgr;                 /* 0x30: set to 1 by the GameModeOperate_Component ctor (a2d_gamemodeoperate.cpp) and again by its dtor */
    u8 pad31[0x38 - 0x31];
} RaceInfoResult;           /* 0x38 */

/* the settings of the race, copied as one block */
typedef struct RaceInfoSetting {
    s8 mode;                /* 0x38: the mode (the ctor shuffles the start order for 0 / 3 / 4) */
    u8 x39;
    u8 var_playerNum;               /* 0x3A the debug SelectMode (SelectMode::Update) counts its four player rows into it; write-only */
    s8 course;              /* 0x3B: the course index: CourseFactory's ctor (CourseFactory::CourseFactory) takes the CourseBgDesc row's name and
                             * CoursePerform randomSeed[course], the GameEffect ctor its effect file (GameModeOperate::Component::Memento's ctor); ItemBall / Kirby /
                             * GameSession ctor argument */
    u8 x3C;
    s8 lapNum;              /* 0x3D the race's laps: a Kirby whose lap count reaches it finishes (KirbyMgr_Update), the HUD
                             * shows it (a2d_racepanel.cpp), GameModeOperate_Component_GetRaceProgress divides by lapNum * the route length */
    s16 x3E;                /* 0x3E gmInitData: 60 */
    s8 itemAmount;          /* 0x40: the item amount option: 3 = no items (ItemMgr spawns nothing), else it picks
                             * common.amountOption (2 few, 0 normal, 1 many) in the spawn TopRideItem_SpawnTimed */
    s8 itemKind;            /* 0x41: the debug rule menu's アイテム種別 row (通常 / 隠し / 攻撃: a2d_selectmode.cpp, SelectMode::Update) */
    s8 yakumono;            /* 0x42: the stage gimmicks: the debug rule menu's やくもの row (なし / 通常 / 激しい = 0 / 1 / 2;
                             * a2d_selectmode.cpp, SelectMode::Update); CourseFactory's ctor copies it to yakumono /
                             * Course::yakumono unless the mode is 1 or 2 (then 1) */
    s8 starSlip;            /* 0x43: != 0 -> Stardust::enabled (the GameModeOperate_Component ctor): the star slip switch
                             * (WidgetKirbyFolder's スタースリップ on / off shows Stardust::enabled) */
    s8 blast;               /* 0x44: != 0 -> KirbyMgr::blast (the KirbyMgr and GameModeOperate_Component ctors) */
    s8 boostMode;           /* 0x45: KirbyMgr::var_boost (!= 0); KirbyMgr_Update gives each Kirby its catch-up boost from the
                             * distance to the leader: 1 through KirbyPerform::topLerpNormal (通常ブースト), 2 topLerpStrong
                             * (強めブースト), else none */
    s8 cameraKind;          /* 0x46: the debug rule menu's カメラ種別 row (通常 / 固定); also the ItemBall ctor argument and
                             * KurakkoMgr +0x1C */
    s8 cameraAngle;         /* 0x47: the debug rule menu's カメラ角度 row (通常 / 斜め / 横); GameModeCameraMove's ctor
                             * (GameModeCameraMove::GameModeCameraMove) picks the camera pitch by it (0 / 1 / 2) */
    u8 x48;
    u8 altBgm;              /* 0x49: the debug rule menu's 裏BGM toggle: 0 -> GameModeCameraMove's ctor starts the
                             * course's first sound (CourseFactory_GetBgm), else the second (CourseFactory_GetBgmAlt);
                             * GameModeCountDown reads it too (GameModeCountDown::GameModeCountDown) */
    u8 piyorinOn;           /* 0x4A..0x4C: 0 drops item kind 20 (piyorin) / 18 (dareyanen) / 15 (lantern) from the
                             * ItemMgr ctor's default set (WidgetAllItemFolder row order); the Top Ride checklist
                             * rewards 8 / 9 / 10 set them (GmSettings374.piyorin_on .., gmInitTopRideRaceInfo) */
    u8 dareyanenOn;
    u8 lanternOn;
    u8 gameTempo : 2;       /* 0x4D: 1 normal, 2 slow: Race2D_MinorLoad sets the pad-alarm period from it (x1.5 for 2);
                             * GmSettings374.game_tempo (gmInitTopRideRaceInfo) */
    u8 x4D_3F : 6;
    u8 pad4E[0x50 - 0x4E];
    u32 demoFrames;                     /* 0x50: Update__12GameModeDemoFv: the demo ends after this many frames and fades 0x28 before */
    u8 humanPlayer;                     /* 0x54: the first human player of the race (Race2D_MinorLoad: players[i].kind == 0); Update__14GameModeNormalFv takes the lap count of mode 2 from that player's Kirby */
    u8 pad55[0x58 - 0x55];
    RacePlayerInfo players[4]; /* 0x58 */
} RaceInfoSetting;          /* 0x44 */

typedef struct RaceInfo {
    RaceInfoResult result;      /* 0x00 */
    RaceInfoSetting setting;    /* 0x38 */
} RaceInfo;


#ifdef __cplusplus
extern "C" {
#endif
/* the Top Ride mode's entry points for the scene code (defined in the C++ mode file) */
void Race2D_Init(RaceInfo* info);
s32 Race2D_UpdateInstance(void);
void Race2D_Draw(void);
void Race2D_Term(void);
void TopRide_PauseRumble(void);
void TopRide_ResumeRumble(void);
#ifdef __cplusplus
}
#endif

#endif
