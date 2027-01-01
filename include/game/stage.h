#ifndef GAME_STAGE_H
#define GAME_STAGE_H

/*
 * stage.c (0x80261CE8..: the assert file string "stage.c", "St_Kind_None < kind && kind <
 * St_Kind_Terminate"): the stage kind table (stData, one record per St_Kind) and the current stage's ids.
 */

#include "types.h"

/* the stage kinds (StKindData records, stLoadStageKind's kind). St_Kind_None / St_Kind_Terminate are stage.c's own
 * names (its assert "St_Kind_None < kind && kind < St_Kind_Terminate", -1 / 0x3B); the other words are the debug stage
 * names in DbCommon.dat (root "dbLoadCommonData" R18, 0x3B entries), kept as written. fn_gmInitTitleObjects /
 * gmInitMenuObjects load St_Kind_Dummy (0x35). */
typedef enum StKind {
    St_Kind_None = -1,
    St_Kind_Plants, /* 0x00 */
    St_Kind_Heat,
    St_Kind_Desert,
    St_Kind_Ice,
    St_Kind_Sky, /* 0x04 */
    St_Kind_Valley,
    St_Kind_Machine,
    St_Kind_Check,
    St_Kind_Space, /* 0x08 */
    St_Kind_City,
    St_Kind_Zeroyon1,
    St_Kind_Zeroyon2,
    St_Kind_Zeroyon3, /* 0x0C */
    St_Kind_Zeroyon4,
    St_Kind_Air1,
    St_Kind_Point1,
    St_Kind_High1, /* 0x10 */
    St_Kind_Battle1,
    St_Kind_Battle2,
    St_Kind_Death1,
    St_Kind_Death2, /* 0x14 */
    St_Kind_Death3,
    St_Kind_Death4,
    St_Kind_Death5,
    St_Kind_Plantssingle, /* 0x18 */
    St_Kind_Heatsingle,
    St_Kind_Desertsingle,
    St_Kind_Icesingle,
    St_Kind_Skysingle, /* 0x1C */
    St_Kind_Valleysingle,
    St_Kind_Machinesingle,
    St_Kind_Checksingle,
    St_Kind_Spacesingle, /* 0x20 */
    St_Kind_Dedede1,
    St_Kind_Plantstime,
    St_Kind_Heattime,
    St_Kind_Deserttime, /* 0x24 */
    St_Kind_Icetime,
    St_Kind_Skytime,
    St_Kind_Valleytime,
    St_Kind_Machinetime, /* 0x28 */
    St_Kind_Checktime,
    St_Kind_Spacetime,
    St_Kind_Plantsfree,
    St_Kind_Heatfree, /* 0x2C */
    St_Kind_Desertfree,
    St_Kind_Icefree,
    St_Kind_Skyfree,
    St_Kind_Valleyfree, /* 0x30 */
    St_Kind_Machinefree,
    St_Kind_Checkfree,
    St_Kind_Spacefree,
    St_Kind_Citydrive, /* 0x34 */
    St_Kind_Dummy,
    St_Kind_Test,
    St_Kind_Test6,
    St_Kind_Test7, /* 0x38 */
    St_Kind_Simple,
    St_Kind_Simple2,
    St_Kind_Terminate /* 0x3B */
} StKind;

/* One stage kind's record in the Stage.dat table (stData: stData -> the St_Kind-indexed array; 0x58 bytes):
 * the members are named after stage.c's getters (stGetGroundId, stGetCurrentBgmId, .., stGetWalk).  the scalar getters
 * still read it as s32[0x16] rows: the member form compiles to add + lwz where they have kind * 0x58 + off and lwzx. */
typedef struct StKindEntry {
    s16 start_anim;                             /* -> plSetStartAnim (gmracenormal.c); stGetCurrentStartAnim */
    s16 star_cam_anim;                             /* the intro camera animation for a star (-1 = none; camStartIntroAnim's anim_table index); stGetCurrentStarCamAnim */
    s16 x4;
    s16 wheel_cam_anim;                             /* the same for a wheel machine; stGetCurrentWheelCamAnim */
} StKindEntry;
typedef struct StKindData {
    /* 0x00 */ s32 ground_id;           /* stGetGroundId; stLoadStageKind passes it to grLoadStage */
    /* 0x04 */ s32 bgm;                 /* stGetCurrentBgmId */
    /* 0x08 */ s32 ura_bgm;             /* stGetCurrentUraBgmId */
    /* 0x0C */ s32 ura_bgm_chance_rate; /* stGetCurrentUraBgmChanceRate */
    /* 0x10 */ s32 ura_bgm_unlock;      /* stGetUraBgmUnlock: the ClearChecker unlock (mode << 16 | id; Stage.dat, -1 = none)
                                         * gmStartRaceBgm must find unlocked before it may play ura_bgm */
    /* 0x14 */ StKindEntry* start_entries;        /* one per start position, [startpos_num] (stGetCurrentStartAnim, stGetCurrentStarCamAnim, stGetCurrentWheelCamAnim) */
    /* 0x18 */ s32 startpos_num;        /* stGetCurrentStartposNum (Stage.dat: 4 per race, 16 City, 1 Time / Free: start_entries's
                                         * count; gmracenormal.c spawns a player only at a start position below it) */
    /* 0x1C */ s32 startpos_id;         /* stGetCurrentStartposId */
    /* 0x20 */ s32 enemypos_id;         /* stGetCurrentEnemyposId */
    /* 0x24 */ s32 itempos_id;          /* stGetCurrentItemposId */
    /* 0x28 */ s32 itemareapos_id;      /* stGetCurrentItemAreaposId */
    /* 0x2C */ s32 vehiclepos_id;       /* stGetCurrentVehicleposId */
    /* 0x30 */ s32 city;                /* stGetCity (Stage.dat: 1 for St_Kind_City only, not Citydrive):
                                         * grPreloadStageFiles preloads GrCity1Event.dat, grLoadGroundArchive asserts
                                         * Gr_Kind_City1 and sets the city events up, CityTrial_GetEventParam returns
                                         * the events */
    /* 0x34 */ s32 lap_num;             /* stGetLapNum / stGetCurrentLapNum (Stage.dat: 3 Plants, 2 the other courses, 3
                                         * the Time rows, 1 Free / Zeroyon / City, 10 Test;
                                         * AirRide_CheckRaceTimeObjectives records a time only at gmGetLaps() == it)
                                         * */
    /* 0x38 */ s32 item;                /* stGetItem (Stage.dat: 1 for City, Death1..5, Dedede1): Item.dat (itData) is
                                         * preloaded (itPreloadCommon) and loaded (LoadItCommonInCTMode) */
    /* 0x3C */ s32 yakumono;            /* stGetYakumono (Stage.dat: 0 for City, Death4/5, Citydrive, Dummy):
                                         * Yakumono.dat is preloaded (grPreloadYakumono) and loaded (grLoadStage:
                                         * grLoadYakumono) */
    /* 0x40 */ s32 enemy_kinds;                 /* -> the enemy kinds (s16, -1 ends) whose files the stage preloads and loads (grZGenePreloadEnemies, grLoadStageEnemies); stGetEnemyKinds */
    /* 0x44 */ s32 var_all_machines;                 /* 1 (City, Citydrive): the files of the machines with var_vcPreloadFlags set are preloaded (vcPreloadStageArchives); fn_stGetAllMachines */
    /* 0x48 */ s32 var_vs_dedede_machine; /* 1 (Dedede1): only the wheel family's common file and VCKIND_WHEELVSDEDEDE's are (vcPreloadStageArchives); stGetVsDededeMachine */
    /* 0x4C */ s32 var_kirby; /* 1: Kirby's rider files are preloaded (rdLoadStageKinds); stGetKirby */
    /* 0x50 */ s32 var_dedede; /* the same for Dedede; stGetDedede */
    /* 0x54 */ s32 var_walk; /* 1: Kirby's walk motions (RdKirbyMotionWalk.dat) are loaded too (RdKindDesc.load_motion's second argument), as they are when riders can get off (Rider_IsInCity); stGetWalk */
} StKindData; /* size 0x58 */

#ifdef __cplusplus
extern "C" {
#endif

s32 stGetGroundId(s32 kind);
void stLoadData(void);
void stInit(void);
void stLoadStageKind(s32 kind);
void stFree(void);
s32 stGetCurrentStageKind(void);
s32 stGetCurrentBgmId(void);
s32 stGetCurrentUraBgmId(void);
s32 stGetCurrentUraBgmChanceRate(void);
s32 stGetCurrentStartAnim(s32 i);
s32 stGetCurrentStarCamAnim(s32 i);
s32 stGetCurrentWheelCamAnim(s32 i);
s32 stGetCurrentStartposNum(void);
s32 stGetCurrentStartposId(void);
s32 stGetCurrentEnemyposId(void);
s32 stGetCurrentItemposId(void);
s32 stGetCurrentItemAreaposId(void);
s32 stGetCurrentVehicleposId(void);
s32 stGetCity(s32 kind);
s32 stGetCurrentLapNum(void);
s32 stGetLapNum(s32 kind);
s32 stGetItem(s32 kind);
s32 stGetYakumono(s32 kind);
s32 stGetEnemyKinds(s32 kind);
s32 stGetUraBgmUnlock(s32 kind);
s32 fn_stGetAllMachines(s32 kind);
s32 stGetVsDededeMachine(s32 kind);
s32 stGetKirby(s32 kind);
s32 stGetDedede(s32 kind);
s32 stGetWalk(s32 kind);

void cpInitJumpZones(void);

struct RdWork;
void Preload_StageFiles(s32 a);
void Rider_InitCPU(struct RdWork* p, s32 mode, s32 level);
struct RdWork;
void Rider_UpdateCPU(struct RdWork* p);

#ifdef __cplusplus
}
#endif

#endif
