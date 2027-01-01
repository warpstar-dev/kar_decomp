#ifndef GAME_GRGLOBAL_H
#define GAME_GRGLOBAL_H

/*
 * The ground (stage) global work area: GrGlobal, reached through the .sbss pointer grGlobalP (0x805DD6CC; allocated
 * from the 0x870-byte entries of ground_global_objalloc_data). Scalar and bitfield types are the ones the matching
 * code's loads and stores need: do not change a type without rebuilding every unit that includes this header and
 * comparing objects.
 *
 * Pointer members whose pointee the units still view in incompatible ways (link lists hold void* or GrLink*) point to
 * incomplete struct tags.
 * Names: no reference decomp names this struct; names come from use (the grlib position
 * getters grGet*posNum / grGet*pos), else xNNN offset names. "guess" = usage only.
 *
 * Units whose view disagrees with this layout in a way that changes codegen keep a local view.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/grparts.h"
#include "game/grcolltypes.h"
#include "game/mpcolltypes.h"
#include "game/graudio.h"
#include "game/grdispbbox.h"

/* One ground position record (start, enemy, item, ... positions), 0x24 bytes. */
typedef struct GrPos {
    /* 0x00 */ Vec3 pos;
    /* 0x0C */ Vec3 a;
    /* 0x18 */ Vec3 b;
} GrPos;

/* Header of one position list in the stage data, one per stage variant (grGetCurrent*pos index the
 * GrPosTable list by stGetCurrent*posId); count = number of GrPos records. */
typedef struct GrPosHdr {
    /* 0x00 */ s32* idx;   /* [count] indices of the null joints the positions are read from while items is NULL (grnullpos_BuildPositionRecordGroup) */
    /* 0x04 */ GrPos* items; /* [count] (the null ground's start positions in grdata.c) */
    /* 0x08 */ s32 count;
} GrPosHdr;

/* An area position list (GrPosTable.itemarea / vehiclearea, one per stage variant): the areas come in point pairs
 * (dbposition), so count is twice the area count; grnullpos.c builds one GrPos per pair from pos[2i] / pos[2i + 1], or
 * from the null joints pairs[] names when pos is NULL. */
typedef struct GrPos2 {
    /* 0x00 */ Vec3 p;
    /* 0x0C */ Vec3 r;
} GrPos2;
typedef struct GrAreaDesc {
    /* 0x00 */ s32* pairs;
    /* 0x04 */ GrPos2* pos;
    /* 0x08 */ s32 count;
} GrAreaDesc;

/* Stage data +0x20: one GrPosHdr* per position kind, in the same order as the GrPos*
 * arrays at GrGlobal+0x134 (one slot later). Members marked guess are inferred from
 * that order; the others are read by their grGet*posNum getter. */
typedef struct GrPosTable {
    /* 0x00 */ struct HSD_Joint* root; /* the null joints' tree: grnullpos collects its nodes, GrPosHdr.idx indexes them */
    /* 0x04 */ GrPosHdr* start; /* grGetCurrentStartpos */
    /* 0x08 */ GrPosHdr* enemy; /* grGetCurrentEnemypos */
    /* 0x0C */ GrPosHdr* gravity;
    /* 0x10 */ GrPosHdr* airflow;
    /* 0x14 */ GrPosHdr* conveyer;
    /* 0x18 */ GrPosHdr* item; /* grGetCurrentItempos */
    /* 0x1C */ GrPosHdr* event;
    /* 0x20 */ GrPosHdr* vehicle; /* grGetCurrentVehiclepos */
    /* 0x24 */ GrPosHdr* globaldead;
    /* 0x28 */ GrPosHdr* localdead;
    /* 0x2C */ GrPosHdr* yakumono;
    /* 0x30 */ GrAreaDesc* itemarea; /* grGetCurrentItemAreapos */
    /* 0x34 */ GrAreaDesc* vehiclearea; /* grGetCurrentVehicleAreapos */
} GrPosTable;

/* One stage sound entry (refs/kar_wj YakuFgmParam / FgmParam: mode, scale, position; NULL position =
 * play at the contact point). */
/* A yaku's fgm description (GroundYakuData.fgm_param): grYakuInitFgm copies idData / idDataNum into the
 * yaku's GroundYakuFgm and allocates its track from `type` */
typedef struct GrFgmParam {
    /* 0x00 */ struct GroundYakuFgmId* idData;
    /* 0x04 */ s32 idDataNum;
    /* 0x08 */ s32 type;          /* graudio_AllocFgmTrackByKind(type) */
    /* 0x0C */ s32 mode;
    /* 0x10 */ f32 scale;
    /* 0x14 */ Vec3* position;
} GrFgmParam;
/* graudio.c's fgmDataAll (graudio_InitMapZoneFgm asserts "fgmDataAll->mapDataNum <= Gr_MapFgm_NumMax" (12) and
 * "fgmDataAll->zoneDataNum <= Gr_ZoneFgm_NumMax" (21)). */
typedef struct GrFgmTable {
    /* 0x00 */ GrFgmParam** mapData;
    /* 0x04 */ s32 mapDataNum;
    /* 0x08 */ GrFgmParam** zoneData;
    /* 0x0C */ s32 zoneDataNum;
} GrFgmTable;

/* The loaded stage data (GrGlobal.data). */
/* GrData.dead: the stage's dead zones; ids[i] selects the global dead position of zone i (grglobaldead_Init:
 * grFindCoursePositionOnSpline(&pos, ids[i], &GrGlobal.deadpos[i])). */
typedef struct GrDeadData {
    /* 0x0 */ s32* ids;
    /* 0x4 */ s32 count;
} GrDeadData;

/* GrData.spline_data, the stage's spline data: the grlib getter grGetSplineDataAll (its
 * "grGetSplineDataAll(grGetGlobalP())->rail" assert: grrail.c, grGetRailLength, dbmaprail.c). the debug spline viewer
 * (dbMapSplineGetNum / dbMapSplineDrawPartial / dbMapSplineDrawAll, kinds 6..10) reads gravity / airflow / conveyer
 * (GrSplData) and rail / x18 (GrSplineData ({data, num}: grcommon.h's "spl_data->num")). */
/* A list of splines ("spl_data"): grcommon.h's spline getter asserts "0 <= spl_id && spl_id < spl_data->num" (and
 * "spl_data->data[i]->type == SPLINE_LINEAR"). */
typedef struct GrSplineData {
    /* 0x0 */ struct HSD_Spline** data;
    /* 0x4 */ s32 num;
} GrSplineData;
typedef struct GrSplData {
    GrSplineData* list; /* grairflow.c walks list->data[0..num) */
    u8 wrap : 1;
} GrSplData;
typedef struct GrData1C {
    /* 0x00 */ struct GrConnectSpl* connect_spl; /* the stage's connect spline (grcoursespline_Init copies it to GrGlobal.connect_spl) */
    /* 0x04 */ struct GrRangeData* range_data; /* the stage's range splines (grrangespline_Init copies it to GrGlobal.range.data) */
    /* 0x08 */ GrSplData* gravity;    /* gravity splines (grgravity.c grgravity_CalcNearestSplineGravity) */
    /* 0x0C */ GrSplData* airflow;    /* airflow splines (grairflow.c grairflow_AddSplineAirflow) */
    /* 0x10 */ GrSplData* conveyer;   /* conveyer splines (grconveyer.c) */
    /* 0x14 */ GrSplineData* rail; /* the rail splines: rail->data[GrRailItem coll_spline / var_path_spline] (grrail.c) */
    /* 0x18 */ GrSplineData* x18;
} GrData1C;

/* GrData.yaku, the stage's yaku (stage object) data lists (gryaku.c asserts "0 <= data_kind && data_kind <
 * grGetYakuDataNum(gp)" = yaku_data_num over yaku_data, "grGetYakuStaticDataNum(gp)" = yaku_static_data_num over
 * yaku_static_data, "0 <= num && num < grGetYakuCommonDataNum(gp)" = yaku_common_data_num over yaku_common_data). */
#define GrYakuCommon_Group_Max 20
#define GrYakuCommon_Random_Set_Num 10
typedef struct GrYakuCommonData {
    /* 0x0 */ s32 kind; /* "common_data->kind < Gr_YakuKind_CommonTerminate" (grInitYakumono) */
    /* 0x4 */ s32 data_kind;            /* the yaku's data_kind (grYakuCreate) */
    /* 0x8 */ s32 group; /* -1: none; "common_data->group < GrYakuCommon_Group_Max" (fn_gryaku_ApplyRandomGroupLimits) */
} GrYakuCommonData; /* size 0xC */

typedef struct GrData40 {
    /* 0x00 */ void** yaku_data;              /* [yaku_data_num] the yaku data by data_kind (grGetYakuData) */
    /* 0x04 */ s32 yaku_data_num;                 /* grGetYakuDataNum */
    /* 0x08 */ void** yaku_static_data;              /* [yaku_static_data_num] the static yaku data (grGetYakuStaticData; +0xC a collision description) */
    /* 0x0C */ s32 yaku_static_data_num;                 /* grGetYakuStaticDataNum */
    /* 0x10 */ GrYakuCommonData* yaku_common_data;  /* [yaku_common_data_num] the common yaku data */
    /* 0x14 */ s32 yaku_common_data_num;                /* grGetYakuCommonDataNum */
} GrData40;

/* The root "grEventDataAllCity1" of GrCity1Event.dat (grLoadCityEventArchive): the City Trial event data and the yaku lists
 * that replace the stage's (grSetupCityEventData). */
struct EvDesc;
typedef struct GrEventDataAllCity1 {
    struct EvDesc* event;
    GrData40* yaku;
} GrEventDataAllCity1;

/* GrData.cam_regions, the stage's camera regions: grGetCamRegions returns regions (the CmRegion array, game/cmwork.h),
 * grGetCamRegionNum region_num (their count); both return 0 without a ground or a table. */
typedef struct GrData44 {
    /* 0x0 */ struct CmRegion* regions;
    /* 0x4 */ s32 region_num;
} GrData44;

/* One animation entry (0x14 bytes): the three HSD_JObjAddAnimAll joints (anim / matanim / shapeanim joint; granim.c;
 * granim_StartPartTexAnim indexes anim_joints[] with a variable: `addi 4` folded into the entry offset), then words the
 * yaku code reads (Gr_StateChange hands script to grYakuSetFrameCommandStream). */
typedef struct GrAnimSet {
    /* 0x00 */ void* anim_joints[3]; /* the anim / matanim / shapeanim joint HSD_JObjAddAnimAll takes (granim.c, gryakuanim.c) */
    /* 0x0C */ s32 script;           /* the entry's opcode stream: Gr_StateChange points GroundYaku.script at it (grYakuSetFrameCommandStream) */
    /* 0x10 */ u8 flags;                /* bit 7: loop the animation (gryakuanim_StartLocalAnim / gryakuanim_StartGlobalAnim) */
    u8 pad11[3];
} GrAnimSet; /* size 0x14 */
/* GrData.root_model->anim_joint: the joint and animation entries of GrGlobal.anim_jobj (granim.c granim_StartAnimModel). */
typedef struct GrDataC4 {
    /* 0x0 */ struct HSD_Joint* joint;
    /* 0x4 */ struct GrAnimSet* anims;
} GrDataC4;

typedef struct GrDataC {
    /* 0x0 */ GrDataCEnt* disp; /* the stage model's display description (granim_StartRoot, anims from GrData.anims) */
    /* 0x4 */ GrDataC4* anim_joint; /* granim_StartAnimModel: the joint and anims of GrGlobal.anim_jobj */
    /* 0x8 */ GrCourseVisAnimSet* course_vis; /* grdispbbox_InitGroundState: the course visibility table's source */
    /* 0xC */ T_800E6758* pos_group_vis; /* grdispbbox_InitGroundState: the position-group visibility table */
} GrDataC;

/* A distance band: within `dist` the strength runs from min (at 0) to max (at dist) (grgravity.c / grairflow.c). */
typedef struct GrDistRange {
    /* 0x0 */ f32 dist;
    /* 0x4 */ f32 min;
    /* 0x8 */ f32 max;
} GrDistRange;
/* GrData4.random_set: per common-yaku group, how many of the group's GrYakuCommonData entries
 * fn_gryaku_ApplyRandomGroupLimits keeps active ("0 < random_set_num && random_set_num < GrYakuCommon_Random_Set_Num").
 * */
typedef struct GrYakuRandomSet {
    /* 0x0 */ s32* num; /* [GrYakuCommon_Group_Max] random_set_num per group */
} GrYakuRandomSet;
/* GrData.stage_node, the stage's ground parameters. */
typedef struct GrData4 {
    u8 pad0[4];
    /* 0x04 */ f32 air_density; /* grGetAirDensity (1.21f without a GrData4); VcCommonParam.drag_scale multiplies it */
    /* 0x08 */ f32 scale;            /* grGetStageScale (grGetRailPoint / grGetRailMoveDelta) */
    /* 0x0C */ f32 gravity;               /* the gravity strength outside every gravity position / spline (grGetGravity) */
    /* 0x10 */ Vec3 gravity_dir;             /* its direction */
    /* 0x1C */ u8 fog_flags;         /* bit 0 / bit 1 are the two stage fog flag getters' results; hoshi stage.h fog_flags */
    u8 pad1D[0x20 - 0x1D];
    /* 0x20 */ f32 reflect[8];       /* [GrCFF_ReflectNumMax]: grGetCollisionFaceReflectFactor (face flags bits 27..29) */
    /* 0x40 */ f32 forcedReflect[8]; /* [GrCFF_ForcedReflectNumMax]: grGetCollisionFaceForcedReflectFactor (bits 19..21) */
    /* 0x60 */ f32 minimap_scale;       /* the stage-to-minimap scale the map lines, icons and pins multiply world positions by */
    /* 0x64 */ Vec3 minimap_offset;     /* added to the scaled position */
    /* 0x70 */ GrDistRange* gravity_pos_range;    /* per gravity position (grgravity_CalcNearestNullposGravity) */
    /* 0x74 */ GrDistRange* gravity_spline_range; /* per gravity spline (grgravity_CalcNearestSplineGravity) */
    /* 0x78 */ GrDistRange* airflow_pos_range;    /* per airflow position (grairflow.c) */
    /* 0x7C */ GrDistRange* airflow_spline_range; /* per airflow spline (grairflow.c) */
    /* 0x80 */ u8 course;            /* grIsCourse (0 without a GrData4): the stage has course positions (every caller
                                     * gates the course length / course_pos updates on it) */
    /* 0x81 */ u8 var_one_way;               /* != 0: range connections are tested (grIsCtStepForward) */
    /* 0x82 */ u8 mix_outside_zone;     /* the mix sounds outside the mix zones instead of inside */
    u8 pad83;
    /* 0x84 */ Vec3 dash_zone_scale[2];     /* per-kind scales of GrDataCommon.dashZone (x, y and frame; grlib.c) */
    /* 0x9C */ Vec3 dash_gate_scale[2];     /* the same for dashGate (grGetDashGateZoneParam) */
    /* 0xB4 */ Vec3 dash_ring_scale[2];     /* the same for dashRing */
    /* 0xCC */ Vec3 bounds_min;          /* the stage's box: grGetDistToBounds returns pos's distance to its nearest face */
    /* 0xD8 */ Vec3 bounds_max;
    /* 0xE4 */ struct GrYakuRandomSet* random_set; /* fn_gryaku_ApplyRandomGroupLimits (gryaku.c; none without a GrData4) */
} GrData4;
/* three light desc lists, each NULL-terminated and loaded by LObj_CreateAll (var_stage_lights: grCreateLight, var_secondary_lights: grCreateSecondaryLight) */
struct LightList;
typedef struct GrData14 {
    /* 0x00 */ struct LightList** var_stage_lights;
    /* 0x04 */ struct LightList** kirby_light; /* grGetKirbyLight (NULL without a GrData14); the rider and stage light setups LObj_CreateAll it */
    /* 0x08 */ struct LightList** var_secondary_lights;
} GrData14;

/* GrData.stadium_data: the stadium event description.  HAL asserts: "stadium_data && stadium_data->kind ==
 * GrSDK_PointStrike" (grpointstrike.c) / "... == GrSDK_AirGlider" (grairglider.c). */
enum { GrSDK_AirGlider = 0, GrSDK_PointStrike = 1 };
#define Gr_PointStrikePanel_Max 0x34 /* "gp->ls.pointStrike.panel_num < Gr_PointStrikePanel_Max" */
typedef struct GrPointStrikePanelEntry {
    /* 0x00 */ s32 kind;         /* the yaku kind: 0x3E collision trigger (grYakuPointPanel_Create) / 0x3F proximity trigger (grYakuPointTarget_Create) */
    /* 0x04 */ s32 effect_index;
    /* 0x08 */ s32 param;
    /* 0x0C */ s32 count;        /* panels of this entry */
} GrPointStrikePanelEntry;
typedef struct GrPointStrikePanelData {
    /* 0x00 */ s32* joint;       /* the candidate stage joints */
    /* 0x04 */ s32 joint_num;    /* "panel_num == panel_data->joint_num": the entries place exactly one panel per joint */
    /* 0x08 */ GrPointStrikePanelEntry* entry;
    /* 0x0C */ s32 entry_num;
} GrPointStrikePanelData;
typedef struct GrPointStrikeData {
    /* 0x00 */ GrPointStrikePanelData panel_sets[2]; /* both placed the same way at the start */
} GrPointStrikeData;
typedef struct GrAirGliderData {
    /* 0x00 */ s32 var_start_part;                  /* partsAll.parts[] index of the joint whose z the flown distance is measured from (the start side: the distance grows from 0) */
    /* 0x04 */ s32 data_kind;           /* the HP collision yaku's data_kind (grYakuCreate) */
} GrAirGliderData;
typedef struct GrStadiumData {
    /* 0x00 */ s32 kind; /* GrSDK_* */
    /* 0x04 */ union {
        GrPointStrikeData* pointStrike;
        GrAirGliderData* airGlider;
    };
} GrStadiumData;
typedef struct GrData {
    /* 0x00 */ u8 scaled; /* set once grLoadGroundArchive has scaled the loaded data by stage_node->scale */
    u8 pad1[3];
    /* 0x04 */ GrData4* stage_node;     /* the stage's own parameters (hoshi stage.h GrData.stage_node) */
    /* 0x08 */ struct GrData8* indiviParam; /* HAL's name ("indiviParam && indiviParam->loopAnimAll", the stage TUs' asserts) */
    /* 0x0C */ struct GrDataC* root_model;   /* the stage root model's joint + animations (granim.c granim_StartRoot / granim_StartAnimModel) */
    /* 0x10 */ struct GrAnimSet* anims; /* the global animation entries by index (granim.c granim_StartPart / granim_StartPartTexAnim;
                                         * Gr_StateChange: gyp->anim_entry when it plays one on a stage joint) */
    /* 0x14 */ struct GrData14* lights; /* the stage's light descriptions (GrData14: the LObj_CreateAll lists
                                        * grCreateLight / grCreateSecondaryLight build their light GObjs from;
                                        * kirby_light for grGetKirbyLight) */
    /* 0x18 */ struct GrCollDesc* coll; /* the stage's collision description (refs/kar_wj GroundData.collision;
                                         * grcoll_CountTotals counts it, grcoll_UpdateMoving updates from it) */
    /* 0x1C */ GrData1C* spline_data; /* the stage's spline lists (grlib's grGetSplineDataAll getter returns it) */
    /* 0x20 */ GrPosTable* postbl;
    /* 0x24 */ struct GrData24* sub_anim_data; /* the per-kind anim joint tables: HAL's grGetSubAnimDataAll (grrail.c asserts
                                               * "grGetSubAnimDataAll(grGetGlobalP())->rail"; cf. grGetSplineDataAll / spline_data) */
    /* 0x28 */ struct GrZGeneData* enemy; /* the enemy generator data, 0x18-byte rows by enemypos id (grGetZGeneData) */
    /* 0x2C */ struct GrBoxGeneData* item; /* the item-box generator data, 0x14-byte rows by itempos id (grGetItemData) */
    /* 0x30 */ struct EvDesc* event;  /* the City Trial event data (CityTrial_GetEventParam; game/greventgenerator.h) */
    /* 0x34 */ struct GrFogData* fog; /* the stage fog (grfog.c grfog_Create; game/grfog.h) */
    /* 0x38 */ struct GrRailData* rail_data; /* the stage's rail descriptions ("railData->num < Gr_CollRail_NumMax"; grrail.c
                                              * grInitRails copies it to GrGlobal.rail_all.data) */
    /* 0x3C */ struct GrFgmTable* fgm; /* the stage's sound entries (mpPlayZoneFgm: fgm->params[zone fgm id]) */
    /* 0x40 */ struct GrData40* yaku; /* grcoll_Init: two lists whose entries carry more collision descriptions; the
                                    * yaku data lists (grGetYakuData / grGetYakuStaticData / the common data) */
    /* 0x44 */ struct GrData44* cam_regions; /* the stage's camera regions (grGetCamRegions / grGetCamRegionNum) */
    /* 0x48 */ struct LbKdtree** kdtree; /* the stage's static collision tree (grkdtree_InitStaticCollisionTree: GrGlobal.tree) */
    /* 0x4C */ struct GrDeadData* dead; /* the stage's dead-zone list (grglobaldead_Init copies it to GrGlobal.dead) */
    /* 0x50 */ GrStadiumData* stadium_data; /* "stadium_data && stadium_data->kind == GrSDK_PointStrike" */
} GrData;

/* GrData.indiviParam (from the 13 grlib getters 0x8010E280..0x8010F720 that read it): four list tables. */
typedef struct GrIdList {       /* grBuildBitCounter / grBuildRailBitCounter mark ids[0..num) in a bit counter */
    s32* ids;
    s32 num;
} GrIdList;
typedef struct GrIdListTbl {    /* HAL's bitCounterIdAll (grcommon.c grBuildBitCounter / grBuildRailBitCounter "bitCounterIdAll->idParamNum > idParamId") */
    GrIdList* lists;
    s32 idParamNum; /* was num (the assert word) */
} GrIdListTbl;
typedef struct GrKindIdList {   /* grCity1_BreakNearbyTargets: the yakumono of `kind` at each id's position */
    s32* ids;
    s32 num;
    s32 kind;
} GrKindIdList;
typedef struct GrKindIdTbl {
    GrKindIdList* lists;
    s32 num;
} GrKindIdTbl;
typedef struct GrKeyEntry {     /* gryakucommon_LookupKeyTbl: the value of the entry whose key matches */
    s32 x0;
    s32 val;
    s32 key;
} GrKeyEntry;
typedef struct GrKeyTbl {
    GrKeyEntry* entries;
    s32 num;
} GrKeyTbl;
/* One individual stage sound (indiviParam->indiviFgmAll; graudio.c graudio_ConfigureIndividualFgmEmitters /
 * graudio_UpdateIndividualFgmTimers, whose assert reads "indiviFgmAll->indiviFgmNum <= frameArrayNum"). */
typedef struct GrIndiviFgm {
    /* 0x0 */ s32 idx; /* the map fgm (data->fgm->mapData[idx]) */
    /* 0x4 */ s32 joint;  /* the joint it plays at (grGetPartsTranslate), -1 = the fgm's own position */
    /* 0x8 */ s32 first_wait;  /* the first wait in frames (the stage init copies it to GrGlobal.indivi_fgm_frame[i]) */
    /* 0xC */ s32 wait;  /* the wait after each play */
} GrIndiviFgm;
typedef struct GrIndiviFgmAll {
    /* 0x0 */ GrIndiviFgm* params; /* the GrIndiviFgm rows, indiviFgmNum of them (kar_wj IndividualFgmAll.params) */
    /* 0x4 */ s32 indiviFgmNum; /* <= the stage's Gr<Stage>_FgmCounterNum (10) */
} GrIndiviFgmAll;
/* indiviParam->loopAnimAll: the stage joints granim.c's granim_StartLoopAnims starts looping (GrData.anims[animIdx] at rate). */
typedef struct GrLoopAnim {
    /* 0x0 */ s32 part; /* the joint (GrGlobal.partsAll.parts[part]) */
    /* 0x4 */ s32 anim;                 /* the animation entry granim_StartPart plays on `part` */
    /* 0x8 */ f32 rate; /* the rate */
} GrLoopAnim;
typedef struct GrLoopAnimAll {
    /* 0x0 */ GrLoopAnim* data;         /* [num] */
    /* 0x4 */ s32 num; /* count */
} GrLoopAnimAll;
/* grice1.c's indiviParam (GrData.indiviParam): its own layout, indiviFgmAll at 0 (grIce1_Init /
 * grIce1_Update). */
typedef struct GrIce1IndiviParam {
    /* 0x0 */ struct GrIndiviFgmAll* indiviFgmAll;
    /* 0x4 */ u32 x4;
} GrIce1IndiviParam;
/* The sky stages' indiviParam (GrData.indiviParam; grCity1_Init reads it for stage kinds 9, 0x16, 0x17 and 0x34). */
typedef struct GrSkyIndiviParam {
    /* 0x0 */ GrLoopAnimAll* loopAnimAll;
    /* 0x4 */ s32 death4_part;          /* the stage joint hidden in every city stage but St_Kind_Death4 */
    /* 0x8 */ s32 death5_part;          /* the same for St_Kind_Death5 */
    /* 0xC */ s32* fog_weights; /* stage 9: grRollWeightedIndex(fog_weights, 4) picks the default fog (var_grCity1FogIndices[i]) */
} GrSkyIndiviParam;
/* grcolosseum1.c's indiviParam (GrData.indiviParam): the stage joints each of its two stage kinds hides. */
typedef struct GrColosseum1IndiviParam {
    /* 0x0 */ GrIdList dedede1_parts; /* hidden on St_Kind_Dedede1 */
    /* 0x8 */ GrIdList death1_parts; /* hidden on St_Kind_Death1 */
} GrColosseum1IndiviParam;
/* grcolosseum3.c's indiviParam (GrData.indiviParam): the stage part that burns. */
typedef struct GrColosseum3IndiviParam {
    /* 0x0 */ s32 parts_idx;
} GrColosseum3IndiviParam;
typedef struct GrData8 { /* HAL's indiviParam (the stage's individual parameters: "indiviParam &&
                         * indiviParam->loopAnimAll"); per-stage layouts: grice1.c's is GrIce1IndiviParam, the sky
                         * stages' (grCity1_Init) is GrSkyIndiviParam) */
    /* 0x00 */ struct GrLoopAnimAll* loopAnimAll; /* the stage's looping animations (granim_StartLoopAnims; grdesert1.c / grsky2.c asserts) */
    /* 0x04 */ union {
        GrKeyTbl* var_yakuNumTbl;     /* grdesert1_GetYakuNum looks a key up in it */
        GrIndiviFgmAll* indiviFgmAll; /* "indiviParam->indiviFgmAll->indiviFgmNum <= GrHeat2_FgmCounterNum" (grheat2.c, grmachine2.c, ..) */
    };
    /* 0x08 */ GrIdListTbl* var_bitCounterIdAll;/* the bit-counter lists of the Heat and Valley stages */
    u8 padC[0x10 - 0xC];
    /* 0x10 */ GrKindIdTbl* var_break_parts; /* grCity1_BreakNearbyTargets; grcity1_GetYakuNum passes it to the key lookup */
    /* 0x14 */ GrIdListTbl* bitCounterIdAll; /* grcity1.c: "indiviParam->bitCounterIdAll->idParamNum > GrBitCounterIdParamCity1_RapidRiverRail";
                                              * grCity1_GetLiftBits..grCity1_GetStationFireRailBits mark lists 0..5, grCity1_IsRapidRiverRail searches lists[6] */
} GrData8;

/* GrGlobal+0x110, HAL's connect_spl: the course splines and how their ends connect (grcoursespline.c builds the derived
 * tables at 0x20..0x34 in grcoursespline_BuildCourseGraph; names from the grcommon.h / grcoursespline.c / grlib.c /
 * grlib2.c asserts, otherwise offsets). */
/* grDataCommon, the stage-independent ground parameters: grLoadCommon loads the "grDataCommon" symbol of GrCommon.dat
 * (grlib.c's pooled strings) into grDataCommon. */
typedef struct GrCommonMaterial {
    /* 0x00 */ f32 traction; /* VcWork.ground_traction; grGetCollisionFaceTraction (by face material id), grGetRailTraction (by rail idKeys2 id) */
    /* 0x04 */ f32 friction; /* VcWork.ground_friction; grGetCollisionFaceFriction, grGetRailFriction */
    /* 0x08 */ f32 rough_scale_air;    /* a rough face of this material: its VcWork.rough_scale factor while airborne */
    /* 0x0C */ f32 rough_scale_ground; /* the same while the machine touches the ground */
    /* 0x10 */ s32 var_effect_column;                 /* index of the material's effect: the column of vcSurfaceEffectTable[machine kind][it]; read through grGetMaterialEffectColumn */
    /* 0x14 */ s32 sound_row; /* the material's row in the machine sound table (VcSoundCommon.rows) */
    /* 0x18 */ s32 bump_row;            /* the material's row in the machine bump table (VcAnims.picks, vcRequestBumpAnim) */
} GrCommonMaterial; /* size 0x1C */
#define GrDashZone_Num 4
#define GrDashGate_Num 2
#define GrDashRing_Num 2
#define GrSpinZone_Num 2
/* One dash zone / gate / ring default (grlib.c: scaled by GrData4.dash_zone_scale / dash_gate_scale / dash_ring_scale
 * for index < 2). */
typedef struct GrCommonDash {
    /* 0x0 */ f32 amount;  /* the push added along the dash direction every frame for `frame` frames (VcWork.dash_amount) */
    /* 0x4 */ f32 impulse; /* the velocity added once along that direction on entry (the machine's dash zone hit) */
    /* 0x8 */ s32 frame; /* grlib.c asserts "*frame > 0" on the scaled value */
} GrCommonDash;
typedef struct GrDataCommon {
    /* 0x000 */ GrCommonMaterial material[47]; /* by grGetCollisionFaceMaterialId */
    /* 0x524 */ GrCommonDash dashZone[GrDashZone_Num];
    /* 0x554 */ GrCommonDash dashGate[GrDashGate_Num];
    /* 0x56C */ GrCommonDash dashRing[GrDashRing_Num];
    /* 0x584 */ f32 var_railDash[1];      /* by GrRailDesc.dash_data's id (grGetRailDashParam) */
    /* 0x588 */ f32 railReflect;          /* grGetRailReflect */
    /* 0x58C */ f32 impactAngle;          /* degrees: grGetImpactSpeed's angle for the yaku damage (gryakubreakcommon, the break door) */
    /* 0x590 */ f32 var_railEndRadius;    /* the collision radius at a rail's first control point (grRailGetCollSegment) */
} GrDataCommon;
extern GrDataCommon* grDataCommon;

/* GrSplineData (a list of splines) is above, with GrData1C. */
/* connect_spl->spl_ends[spl_id]: the connect point ids of a spline's two ends
 * (grcoursespline_BuildEndpointConnectionIds: "spl_id %d start is not connect!!" / "end"). */
typedef struct GrConnectEdge {
    /* 0x0 */ s32 start;
    /* 0x4 */ s32 end;
} GrConnectEdge;
/* connect_spl->rate_range[start position id]: the course-rate range grcoursespline_NormalizeSplineParamToCourse maps to [0, 1]. */
typedef struct GrConnectRange {
    /* 0x0 */ f32 lo; /* grcoursespline_NormalizeSplineParamToCourse returns (rate - lo) / (hi - lo), clamped */
    /* 0x4 */ f32 hi;
} GrConnectRange;
typedef struct GrConnectSpl {
    /* 0x00 */ GrSplineData* spline;  /* "connect_spl->spline->num" */
    /* 0x04 */ GrIdList* base_ct;     /* "i < connect_spl->base_ct->num": spline ids of the base course */
    /* 0x08 */ GrIdList* var_chain_spls;    /* [spl_id]: the splines chained with it between two branch points; the position in the chain is taken over their summed length (courseRate0) */
    /* 0x0C */ GrIdList* base_spls;     /* [spl_id]: the stretch of base_ct that chain runs beside (courseRate0 maps the share onto it) */
    /* 0x10 */ u8 loop;               /* "!connect_spl->loop || start_connect" */
    u8 pad11[3];
    /* 0x14 */ GrSplineData* camera_spl;     /* the camera splines (grlib2.c) */
    /* 0x18 */ GrIdList* cameraSplCt; /* "connect_spl->cameraSplCt": [spl_id] camera_spl ids */
    /* 0x1C */ GrConnectRange* rate_range; /* [start position id]; NULL = [0, 1] */
    /* 0x20 */ GrIdList* course_paths;         /* [course_num]: the spline ids of each connected course path */
    /* 0x24 */ s32 course_num;        /* "i != connect_spl->course_num" */
    /* 0x28 */ GrIdList* spl_paths;         /* [spl_id]: the course_paths paths that contain the spline */
    /* 0x2C */ GrConnectEdge* spl_ends; /* [spl_id] */
    /* 0x30 */ GrIdList* ct_spls;         /* [ct point]: the splines that start or end at the point */
    /* 0x34 */ s32 ctPointNum;        /* "connect_spl->ctPointNum < Gr_CourseCtPoint_Max" */
} GrConnectSpl;
/* GrGlobal+0x114: one per connect_spl spline (grcoursespline_SetSplineEnabled / IsSplineEnabled). */
typedef struct GrConnectSplFlag {
    u8 enabled : 1; /* grcoursespline_SetSplineEnabled / IsSplineEnabled; 1 after the alloc */
    u8 rest : 7;
} GrConnectSplFlag;

/* GrGlobal+0x11C, HAL's `range` (the range splines: pairs of course-edge splines; grcommon.h / grlib.c /
 * grrangespline.c asserts "range->data", "range->ctNum", "range->ctNumAdd < Gr_RangeAddCtPoint_Max", "rangeData", "0 <=
 * range_spl_id && range_spl_id < rangeData->pairNum", "0 <= ct_point_id && ct_point_id < range->ctNum", "local_param ==
 * 0.0F || local_param == 1.0F", "i != p0->connect_num"); otherwise offset names. grcommon.h's inlines take &gp->range,
 * so the field offsets fold into the loads. */
/* One range spline, rangeData->pair[range_spl_id] (0x18 bytes). */
typedef struct GrRangePair {
    /* 0x00 */ struct HSD_Spline* spl0; /* the pair's two splines (grGetLeftRangeSpline / grGetRightRangeSpline; the enemy camera rides them) */
    /* 0x04 */ struct HSD_Spline* spl1;
    /* 0x08 */ s32 ct0;                /* ct point id of the spl0 end (range.ct index; grrangespline_BuildCtpointConnectionGraph) */
    /* 0x0C */ s32 ct1;                /* ct point id of the other end */
    /* 0x10 */ s32 group;               /* the spline group (-1 = none) */
    /* 0x14 */ u8 b0 : 1;             /* fn_800CF600 */
    u8 b1 : 1;                        /* fn_800CF66C */
    u8 x14_rest : 6;
    u8 pad15[3];
} GrRangePair; /* size 0x18 */
/* GrData1C.range_data / GrGlobal.range.data: "rangeData". */
typedef struct GrRangeData {
    /* 0x0 */ GrRangePair* pair;    /* [pairNum] ("0 <= range_spl_id && range_spl_id < rangeData->pairNum") */
    /* 0x4 */ s32 pairNum;
    /* 0x8 */ u16* pair_tbl; /* the ct point pair table (grrangespline_GetCtpointPairTableEntry; grGetRangeRoute) */
} GrRangeData;
struct GrRangeCtPoint;
/* One end of a range spline at a ct point (HSD_ObjAlloc'd from grrangespline_connection_objalloc_data). */
#define Gr_RangeConnect_Max 10
#define Gr_RangeSpline_NumMax 500
#define Gr_RangeAddCtPoint_Max 2
typedef struct GrRangeConnect {
    /* 0x0 */ s32 spl_id;                     /* range_spl_id */
    /* 0x4 */ f32 local_param;            /* 0.0F (the spline starts here) or 1.0F (it ends here) */
    /* 0x8 */ struct GrRangeConnect* other_end;  /* the same spline's connect at its other end */
    /* 0xC */ struct GrRangeCtPoint* other_ct;  /* the ct point of that other end */
} GrRangeConnect;
/* A ct point, range.ct[ct_point_id]: the range splines that start or end there. */
typedef struct GrRangeCtPoint {
    /* 0x00 */ GrRangeConnect* connect[Gr_RangeConnect_Max]; /* [connect_num] */
    /* 0x28 */ s32 connect_num;
} GrRangeCtPoint; /* size 0x2C */
typedef struct GrRange {
    /* 0x00 */ GrRangeData* data;
    /* 0x04 */ struct GrRangeSpline* midlines; /* [pairNum]: the sampled midline of each pair (game/grrangespline.h) */
    /* 0x08 */ GrRangeCtPoint* ct;       /* [ctNum] ("0 <= ct_point_id && ct_point_id < range->ctNum") */
    /* 0x0C */ s32 ctNum;
    /* 0x10 */ s32 ctNumAdd;             /* ct points added at run time (grSplitRangeAt; at most Gr_RangeAddCtPoint_Max) */
} GrRange;

/* GrGlobal+0x454: the stage's rail set, `rail_all` of grcommon.h's inlines (the grlib getters
 * 0x800D307C..0x800D49F8 assert `rail_all->data` and `Gr_RailId_None < rail_id && rail_id <
 * grGetRailDataNum(rail_all)`; grrail.c frees entries[].data). */
/* a rail description (GrRailItem.desc), as the grlib getters 0x800D307C..0x800D416C read it. */
/* the rail key lists are rail_param's `data`, `dash_data` and `leap_data` (grlib.c's pooled asserts
 * "rail_param->data[0].param == 0.0", "rail_param->dash_data[0].param == 0.0F", "rail_param->leap_data[0].param ==
 * 0.0F", "0.0F <= param && param <= 1.0F"): each key starts at `param` (0..1 along the rail), the first one at 0. */
typedef struct GrRailKey {
    /* 0x0 */ f32 param; /* data[0].param must be 0; grGetRailThrustParam takes the last key with param <= its param */
    /* 0x4 */ f32 a;
    /* 0x8 */ f32 b;
} GrRailKey;
typedef struct GrRailIdKey {
    /* 0x0 */ f32 param;
    /* 0x4 */ s32 id; /* grGetRailDashParam / fn_grFindNextRailDash / grGetRailGroundType return the id of the last key with param <= theirs */
} GrRailIdKey;
typedef struct GrRailLeapKey {
    /* 0x0 */ f32 param;
    /* 0x4 */ s32 a; /* grGetRailDownLeapTarget */
    /* 0x8 */ s32 b; /* grGetRailUpLeapTarget */
} GrRailLeapKey;
typedef struct GrRailDesc {
    /* 0x00 */ s32 x0;
    /* 0x04 */ s32 cam_on_course;       /* 1 = the rail camera follows the course spline (camRailUpdateGoal, camRailUpdateView) */
    /* 0x08 */ f32 radius;              /* the grab radius around the rail's segments */
    /* 0x0C */ s32 next_index;          /* which of GrRailItem.next_rail follows, -1 = the rail ends (emRailRun_Phys) */
    /* 0x10 */ s32 prev_index;          /* which of GrRailItem.prev_rail comes before, -1 = the rail starts here */
    /* 0x14 */ GrRailKey* data; /* grGetRailThrustParam */
    /* 0x18 */ s32 keyNum;
    /* 0x1C */ GrRailIdKey* dash_data; /* grGetRailDashParam / fn_grFindNextRailDash: ids into GrDataCommon.var_railDash */
    /* 0x20 */ s32 idKeyNum;
    /* 0x24 */ GrRailIdKey* idKeys2; /* grGetRailGroundType / grGetRailTraction / grGetRailFriction (they assert on dash_data[0].param):
                                      * ids into GrDataCommon.material */
    /* 0x28 */ s32 idKeyNum2;
    /* 0x2C */ GrRailLeapKey* leap_data; /* grGetRailDownLeapTarget / grGetRailUpLeapTarget (NULL = none) */
    /* 0x30 */ s32 leapKeyNum;
} GrRailDesc;

typedef struct GrRailData {
    struct GrRailItem** rails;      /* rails[rail_id] */
    s32 num;                    /* grGetRailDataNum */
} GrRailData;
/* one rail of the rail set, rails[rail_id] (not GrGlobal.rail, the course rail of grGetForwardCourseDistance). Every
 * rail getter goes through it: the grlib getters 0x800D307C..0x800D416C either read its desc (grIsRailCamOnCourse
 * cam_on_course, grGetRailThrustParam / grGetRailDashParam / fn_grFindNextRailDash / grGetRailGroundType the key lists,
 * grGetNextRail next_index, grGetPrevRail prev_index) or its own words (grGetRailLength var_path_spline, grGetNextRails
 * next_rail, grGetPrevRails prev_rail); grrail.c reads desc->radius (grGetRailRadius), coll_spline, reverse_rail
 * (grIsReverseRail) and joint_index (grRailHasPart). */
typedef struct GrRailItem {
    /* 0x00 */ GrRailDesc* desc; /* the rail description */
    /* 0x04 */ s32 coll_spline;         /* GrData1C.rail->data[] index of the spline whose control-point segments riders collide with */
    /* 0x08 */ s32 var_path_spline;         /* GrData1C.rail->data[] index of the spline the length is taken from (grGetRailLength) */
    /* 0x0C */ s32 anim_index;          /* GrData24.rail table index: the AnimJoint of the rail's jobj (grrail.c loadRailJoint) */
    /* 0x10 */ s32 next_rail[3];        /* the rails that follow this one, indexed by GrRailDesc.next_index; the machine's stick picks 0 (down) or 2 (up) */
    /* 0x1C */ s32 prev_rail[3];        /* the rails before this one, indexed by GrRailDesc.prev_index */
    /* 0x28 */ s32 reverse_rail;        /* the rail along the same path the other way, -1 = none: moving against this one switches to it; the higher id of the two is skipped by the search */
    /* 0x2C */ s32 joint_index; /* grRailHasPart: != -1 (the rail moves with partsAll.parts[joint_index]) */
    /* 0x30 */ s32 var_group;     /* grGetRailGroup */
} GrRailItem;
/* the per-rail joint matrices (rail_all.entries[i].data, grrail.c): the rail joint's world matrix this frame and last,
 * and the inverse the ObjSet getters (grGetRailPoint / grGetRailMoveDelta) move rider positions with; `moved` is set
 * while mtx changes. */
typedef struct GrRailMtx {
    /* 0x00 */ struct HSD_JObj* jobj;
    /* 0x04 */ Mtx mtx;
    /* 0x34 */ Mtx prev;
    /* 0x64 */ Mtx inv;
    /* 0x94 */ u8 moved : 1;
} GrRailMtx;
typedef struct GrRailEntry {
    /* 0x0 */ struct HSD_JObj* jobj; /* the rail's joint: its translate is the rail position, rotate its axes */
    /* 0x4 */ GrRailMtx* data;
} GrRailEntry;
/* one rail segment of the k-d tree objects (grRailInsertIntoKdtree: rail i, segment j). */
typedef struct GrRailPair { /* u16 (mpUpdateSavedRailContact reads both with lhz; grrail.c only stores them) */
    /* 0x0 */ u16 i;
    /* 0x2 */ u16 j;
} GrRailPair;
typedef struct GrRailAll {
    /* 0x0 */ GrRailData* data;
    /* 0x4 */ struct GrRailEntry* entries;
    /* 0x8 */ struct GrRailPair* pairs;
} GrRailAll;

/* GrData.sub_anim_data (HAL's SubAnimDataAll): per-kind anim joint tables, each the address of the stage's table. */
typedef struct GrData24 {
    /* 0x00 */ struct HSD_AnimJoint*** superJump; /* super jump zone targets: (*superJump)[superJump->anim_index] (grGetSuperJumpZoneParam) */
    /* 0x04 */ struct HSD_AnimJoint*** jump;      /* jump zone targets: (*jump)[jump->anim_index] (grGetJumpZoneParam) */
    /* 0x08 */ struct HSD_AnimJoint*** rail; /* rail joint anim tables (the rails' HSD_JObjAddAnim anim joint; "...->rail" assert) */
    /* 0x0C */ struct HSD_AnimJoint*** cannon;   /* cannon launch targets: (*cannon)[param.cannon->launch_target] (gryakucannon_GetLaunchAnimJoint) */
    /* 0x10 */ struct HSD_AnimJoint*** gondola;  /* gondola launch targets: (*gondola)[param.gondola->launch_target] (grYakuGondolaRide_Anim) */
    /* 0x14 */ struct HSD_AnimJoint*** breakHpCollKind67;/* yaku kind 67's joint anims: (*breakHpCollKind67)[entry.x[0]] */
} GrData24;

/* A kind 7 (GrCZK_SuperJump: grGetSuperJumpZoneParam asserts "grGetKindCZK(zoneKind) == GrCZK_SuperJump") zone's description
 * (GrCollZone.superJump). */
typedef struct GrSuperJumpZoneParam {
    /* 0x0 */ s32 anim_index;           /* GrData24.superJump's table index: the launch animation */
    /* 0x4 */ s32 sfx;                  /* the launch sound (vcPlaySFX) */
    /* 0x8 */ f32 var_start_frame_max;  /* the path animation's start frame, scaled by the depth in the zone */
    /* 0xC */ u8 flag : 1;
} GrSuperJumpZoneParam;

/* A kind 9 (GrCZK_Jump: grGetJumpZoneParam asserts "grGetKindCZK(zoneKind) == GrCZK_Jump") zone's description (GrCollZone.jump). */
typedef struct GrJumpZoneParam {
    /* 0x0 */ s32 anim_index;           /* GrData24.jump's table index: the launch animation */
    /* 0x4 */ s32 sfx;                  /* the launch sound (vcPlaySFX) */
    /* 0x8 */ u8 flag : 1;
} GrJumpZoneParam;

/* grairflow.c: the airflow zones (GrCollZone kind 0xB), GrGlobal.airflowAll ("gp->airflowAll.zoneNum < GrAirZone_Num"):
 * each zone steps through param->steps (grairflow_StepZoneAnimation). */
enum { GrAirZone_Num = 10 };
typedef struct GrAirZoneStep {
    f32 a;    /* the two strengths: mpairflow_ApplyZoneFaceAirflow lerps each from this step to the next */
    f32 b;    /* over `time` and scales the face normal by the larger one */
    s32 time; /* frames in this step */
} GrAirZoneStep;
typedef struct GrAirZoneParam { /* a kind 0xB zone's description (GrCollZone.airflow) */
    GrAirZoneStep* steps;
    s32 num;
    s32 idx; /* its GrAirflowAll.zone slot */
} GrAirZoneParam;
typedef struct GrAirZone {
    s32 zoneId; /* the GrCollZone index */
    s32 cur;
    s32 next;
    s32 timer;
} GrAirZone;
typedef struct GrAirflowAll {
    /* 0x00 */ GrAirZone zone[GrAirZone_Num];
    /* 0xA0 */ s32 zoneNum;
} GrAirflowAll; /* size 0xA4 */

/* grswitch.c: the switch zones (GrCollZone kinds 0xC / 0xD), GrGlobal.switchAll. Names from its asserts
 * ("0 <= param->refId && param->refId < GrSwitchZone_Num", "param->funcId < funcNum", "refId < switchAll->zoneNum").
 * grSetSwitchZoneFuncs binds zone refId to funcs[funcId]; grSwitchTrigger queues the GObj that hit the zone and calls
 * func(gobj, refId) once per frame; grSetSwitchZoneGObj stores the yaku GObj the stage callbacks act on. */
enum { GrSwitchZone_Num = 8 };
typedef void (*GrSwitchFunc)(struct HSD_GObj* gobj, s32 refId);
typedef struct GrSwitchParam { /* a switch zone's description (GrCollZone.switchParam) */
    /* 0x0 */ s32 refId;  /* the GrSwitchZone index */
    /* 0x4 */ s32 funcId; /* index into grSetSwitchZoneFuncs's funcs */
    /* 0x8 */ s32 val;    /* the queue entry's countdown */
    /* 0xC */ s32 anim;   /* the fgm played on a hit (< 0 = none; graudio_PlayZoneFgm) */
} GrSwitchParam;
typedef struct GrSwitchQueue {
    struct HSD_GObj* gobj; /* the GObj that hit the zone (fn_grTriggerFloorSwitch's caller passes the machine GObj) */
    s32 val;
} GrSwitchQueue;
typedef struct GrSwitchZone {
    /* 0x00 */ GrSwitchFunc cb;
    /* 0x04 */ s32 idx;              /* the GrCollZone index */
    /* 0x08 */ struct HSD_GObj* gobj; /* grSetSwitchZoneGObj: the yaku GObj the stage callbacks (grDesert1_TriggerInvisibleBall, grDesert1_TriggerPillarCtrl, ..) act on */
    /* 0x0C */ s32 active;
    /* 0x10 */ s32 head;
    /* 0x14 */ s32 tail;
    /* 0x18 */ GrSwitchQueue q[6];
} GrSwitchZone; /* size 0x48 */
typedef struct GrSwitchAll {
    /* 0x000 */ GrSwitchZone zone[GrSwitchZone_Num];
    /* 0x240 */ s32 zoneNum;
} GrSwitchAll; /* size 0x244 */

/* One ground collision face, GrGlobal.face[face_num]. Evidence: grcoll.h's inline asserts `!grCollChkFaceIllegal(gcp,
 * id)` on the `illegal` bit before reading the face, grGetFaceNormal returns `normal`, and grconveyer reads the
 * GrCFF_ConveyerDir* face flags from bits 6..9 of `flags`. The word at 0x34 is read both whole (shift-and-mask getters)
 * and as bitfields (setters), so it is a union of the two spellings: codegen differs between them, each unit keeps the
 * one it matches with. Bitfields are MSB-first: bN == (flags >> (31 - N)) & 1. */
typedef struct GrCollFace {
    /* 0x00 */ GrCollVtx* vtx[3]; /* corners, pointers into GrColl.vtx (grcoll_GetFaceVertices copies them out) */
    /* 0x0C */ Vec3 normal;
    /* 0x18 */ MpCollAabb aabb; /* bounding box of the corners' pos and prevPos (grcoll_UpdateJoint, mpresponse_BuildAabbCenterExtents) */
    /* 0x30 */ u32 kind;    /* GrCFK_* in bits 0..2, the material id in bits 4..11 (grGetCollisionFaceMaterialId) */
    /* 0x34 */ union {
        u32 flags;
        struct {
            u32 b0 : 1;
            u32 b1 : 1;
            u32 b2 : 1;
            u32 b3 : 1;
            u32 b4 : 1;
            u32 b5 : 1;
            u32 b6 : 1;
            u32 b7 : 1;
            u32 b8 : 1;
            u32 b9 : 1;
            u32 b10 : 1;
            u32 b11 : 1;
            u32 b12 : 1;
            u32 b13 : 1;
            u32 b14 : 1;
            u32 b15 : 1;
            u32 b16 : 1;
            u32 b17 : 1;
            u32 b18 : 1;
            u32 b19 : 1;
            u32 b20 : 1;
            u32 b21 : 1;
            u32 b22 : 1;
            u32 b23 : 1;
            u32 b24 : 1;
            u32 b25 : 1;
            u32 b26 : 1;
            u32 b27 : 1;
            u32 b28 : 1;
            u32 b29 : 1;
            u32 b30 : 1;
            u32 b31 : 1;
        };
    };
    /* 0x38 */ struct GrCollJoint* joint; /* the joint whose faces include this one */
    /* 0x3C */ u8 illegal : 1; /* grCollChkFaceIllegal */
    u8 collidable : 1; /* the face takes part in collision: the mp queries skip it (mpctrlseg.c) and the response drops its
                        * contacts (mpresponse.c) when clear; grcoll_SetJointColl sets it per joint (breakables), grIsFaceCollidable */
    u8 forced_reflect : 1; /* grGetCollisionFaceForcedReflectFactor gives 0 while clear (grcoll_SetJointForcedReflect) */
    u8 x3C_rest : 5;
    u8 pad3D[3];
} GrCollFace; /* size 0x40 */

/* GrCollJoint.conveyer of a conveyer joint (grconveyer.c). */
typedef struct GrConveyerParam {
    /* 0x0 */ f32 speed1;
    /* 0x4 */ f32 speed0;
    /* 0x8 */ s32 spline; /* type 2: the conveyer spline (GrData1C.conveyer); grIsConveyorFaceChanged compares it between faces */
} GrConveyerParam;

/* One collision joint, GrColl.joint[joint_num] ("GrCollFaceInfo", what GrCollFace+0x38 points to): one model joint's
 * slice of the vertex and face pools, so moving the joint moves its faces. grcoll_FindJoint looks one up by its jobj
 * (assert line 0x332 in grcoll.c); the 0x98 size comes from that loop. Members 0x04..0x8B follow the matching decomp of
 * this binary at refs/kar_wj (src/kar/gr/grcoll.c GrCollJoint); 0x8C/0x90 are what grconveyer reads. */
typedef struct GrCollJoint {
    /* 0x00 */ struct HSD_JObj* jobj;
    /* 0x04 */ GrCollVtx* vtx;
    /* 0x08 */ s32 vtxNum;
    /* 0x0C */ GrCollFace* face;
    /* 0x10 */ s32 faceNum;
    /* 0x14 */ MpCollAabb aabb; /* bounding box of its faces' boxes (grcoll_UpdateJoint) */
    /* 0x2C */ Mtx mtx;
    /* 0x5C */ Mtx invMtx;
    /* 0x8C */ s32 type;  /* grconveyer: 1 = straight conveyer, 2 = spline conveyer; 4 = an animfloor trigger (grTriggerAnimFloor),
                           * 5 = grIsSwingFloorFace */
    /* 0x90 */ union {    /* per-type parameters; gryaku_CallAdhereUpdateFunc */
        void* param;      /* the untyped view: grcoll.c copies the joint desc's param into it; the breakable /
                           * anim-floor yaku store their GObj (grYakuCallCollFunc and gryaku_DispatchGetPointFunc get it
                           * back; type 4: grTriggerAnimFloor passes it to gryakuanimfloor_SetExternalTriggerFlag) */
        struct GrConveyerParam* conveyer; /* types 1 / 2 (grconveyer.c, grIsConveyorFaceChanged) */
    };
    /* 0x94 */ u8 moved : 1; /* grcoll_UpdateJoint: the jobj matrix changed this frame (vtx/face boxes were rebuilt) */
    u8 x94_rest : 7;
    u8 pad95[3];
} GrCollJoint; /* size 0x98 */

/* One face of a collision zone (GrCollZone.face[6]), 0x24 bytes; grzone_BuildZoneFromZjoint fills it from the
 * zone description and grzone_UpdateZoneWorldTransform rebuilds `normal` when the zone moves. */
typedef struct GrCollZoneFace {
    /* 0x00 */ Vec3* vtx[4]; /* corners, pointers into GrColl.zvtx */
    /* 0x10 */ Vec3 normal;  /* mpCalcTriangleNormal(vtx[0], vtx[1], vtx[2], &normal) */
    /* 0x1C */ union {
        s32 kind;            /* low 25 bits: the zone kind (grcoll_FindZoneByKind matches face[0].kind & 0x1FFFFFF;
                              * grzone_BuildZoneFromZjoint/grzone_UpdateZoneWorldTransform index the zone callbacks grZoneKindFuncTable by it) */
        struct {
            u32 kind_hi : 4;
            u32 kind_lo : 28; /* fn_mpzone_ScanOneZoneCandidate reads bits 25..27 through it (kind_lo >> 25 & 7) */
        };
    };
    /* 0x20 */ u32 flags;    /* 0x20: the zone moves (grzone_BuildZoneFromZjoint adds it to GrColl.moveZone) */
} GrCollZoneFace; /* size 0x24 */

/* A zone's sound (GrCollZone.fgm): entry `id` of the stage fgm table (id < 0 = none), played when the
 * rider's speed exceeds `radius` (mpPlayZoneFgm; kar_wj kar_mpcollreport_play_face_kind31_fgm). */
typedef struct GrCollZoneFgm {
    s32 id;
    f32 radius;
} GrCollZoneFgm;

/* A cover zone's zone-index list (u16 each; grzonecover_GetCoverListItem / grzonecover_GetCoverListCount).
 * fn_grzonecover_Alloc*CoverLists allocate it for the zone count, fn_grzonecover_Append*CoverHits add the zones that
 * hit the cover box, fn_grzonecover_Finalize*CoverLists shrink it. */
typedef struct GrZoneCoverList {
    u16* items;
    u16 count;
} GrZoneCoverList;

/* The zone indices nested in a cover zone (s32 each; grzonecover_PruneNestedCoverLists drops what they cover). */
typedef struct GrZoneCoverIdxList {
    s32* items;
    s32 count;
} GrZoneCoverIdxList;

/* The cover record of a cover zone (face[0].kind 0x1A primary / 0x0200001A secondary): 0x14 bytes from
 * grzonecover_AllocCoverRecords, which moves the zone's voidPtr word (its description +0x18, for cover
 * zones the nested index list) into `nested`; grzonecover_DestroyCoverRecords frees the lists and the record. */
typedef struct GrZoneCover {
    /* 0x00 */ GrZoneCoverList list[2]; /* [0] primary (grzonecover_GetCourseSplineCoverList), [1] secondary */
    /* 0x10 */ GrZoneCoverIdxList* nested;
} GrZoneCover; /* size 0x14 */

/* One collision zone, GrColl.zone[zone_num]: a box of 8 vertices and 6 faces that follows a model joint. Layout from
 * grzone_BuildZoneFromZjoint (setup) and grzone_UpdateZoneWorldTransform (per-frame update); jobj at 0, the kind
 * at 0x24 and the matrix at 0xE0 agree with refs/kar_wj grcoll.c GrCollZone. */
#define GrCollZone_VtxNum 8
#define GrCollZone_FaceNum 6
#define GrCollZone_TriNum 12 /* two per face, in the description */
#define Gr_CollZone_NumMax 500
typedef struct GrCollZone {
    /* 0x000 */ struct HSD_JObj* jobj; /* grcoll_FindZone / grcoll_FindZoneByKind look a zone up by it */
    /* 0x004 */ Vec3* vtx;             /* its 8 corners, a slice of GrColl.zvtx */
    /* 0x008 */ GrCollZoneFace face[6];
    /* 0x0E0 */ Mtx mtx;               /* jobj matrix * description matrix, columns normalized */
    /* 0x110 */ Vec3 scale;            /* the column lengths taken out of mtx (grcoll_GetZoneScale returns it) */
    /* 0x11C */ MpCollAabb aabb;       /* bounding box of vtx (mpresponse_BuildAabbCenterExtents); graudio plays zone
                                        * sounds at its center */
    /* 0x134 */ struct GrCollZone* zone_idx; /* description +0x14 as a zone index, -1 = NULL */
    /* 0x138 */ union {
        void* voidPtr;             /* HAL "zone->voidPtr" (gryakubreakfloor.c / gryakuinvisibleball.c asserts): a yaku
                                    * zone's owner GObj, stored by the yaku init functions; a local dead zone's points
                                    * at its dead position id (grGetLocalDeadZoneParam) */
        struct GrCollZoneFgm* fgm; /* description +0x18: the zone's sound (mpPlayZoneFgm, mpPlayDashZoneFgm) */
        struct GrZoneCover* cover; /* cover zones, after grzonecover_AllocCoverRecords */
        GrSwitchParam* switchParam; /* kind 0xC / 0xD zones (grswitch.c) */
        GrAirZoneParam* airflow;    /* kind 0xB zones (grairflow.c) */
        GrJumpZoneParam* jump;      /* kind 9 zones (grGetJumpZoneParam) */
        GrSuperJumpZoneParam* superJump; /* kind 7 zones (grGetSuperJumpZoneParam) */
        s32 priority;                  /* kind 0x1E zones: a priority (grGetZonePriorityAtPos returns the highest one at a point) */
        struct LbAreaLightDesc* lightDesc; /* light zones: the description grAreaLight_CreateZone reads */
        struct LbAreaLight* light; /* light zones: grAreaLight_CreateZone replaces the zone's
                                    * light description with the light lbarealight_CreateZone creates from it */
    };
    /* 0x13C */ u8 enabled : 1;        /* set by grzone_BuildZoneFromZjoint; yakumono code toggles it (Lighthouse_Init/LighthouseStart_Anim/LighthouseActive_Anim) */
    u8 x13C_b1 : 1;
    u8 x13C_rest : 6;
    u8 pad13D[3];
} GrCollZone; /* size 0x140 */

/* One rough (refs/kar_wj GrCollRough, 0x1C; grrough.c): grrough_Add adds one per face whose flags & 3 (a rough face) and lists the
 * moving ones (flags 0x20) in moveRough; grrough_UpdateAabb boxes the face's prism (grrough_GetVertices: the 3 corners and the
 * corners moved along var_grRoughDown by -var_grRoughHeights[face kind]). */
typedef struct GrCollRough {
    /* 0x00 */ GrCollFace* face;
    /* 0x04 */ MpCollAabb aabb;
} GrCollRough; /* size 0x1C */

extern Vec3 var_grRoughDown;          /* grrough.c: the direction the prism extends in, (0, -1, 0) */
extern f32 var_grRoughHeights[48];    /* [the face's rough kind (kind >> 4)]: the prism's height */

/* GrColl (the nine (array, count) collision tables) is in game/grcolltypes.h: GroundYaku embeds one too. */

/* GrGlobal+0x460: the stage's sound entries, one per fgmDataAll (GrData.fgm) map / zone description
 * (graudio_InitMapZoneFgm: "fgmDataAll->mapDataNum <= Gr_MapFgm_NumMax", "->zoneDataNum <= Gr_ZoneFgm_NumMax") */
typedef struct GrFgmAll {
    /* 0x000 */ GroundYakuFgm mapFgm[Gr_MapFgm_NumMax];
    /* 0x0F0 */ s32 mapFgmNum;
    /* 0x0F4 */ GroundYakuFgm zoneFgm[Gr_ZoneFgm_NumMax];
    /* 0x298 */ s32 zoneFgmNum;
} GrFgmAll;

/* A stage kind's callbacks (grStageFuncsTable[GrGlobal.kind], 0xC): gr<Stage>_Init, gr<Stage>_CreateYaku and
 * gr<Stage>_Update; each may be NULL. */
typedef struct GrStageFuncs {
    /* 0x0 */ void (*init)(struct HSD_GObj* gobj);        /* the end of the stage GObj setup */
    /* 0x4 */ void (*create_yaku)(struct HSD_GObj* gobj); /* before the common yaku are created */
    /* 0x8 */ void (*update)(struct HSD_GObj* gobj);      /* every frame, from the stage GObj proc */
} GrStageFuncs;
extern GrStageFuncs* grStageFuncsTable[];

typedef struct GrGlobal {
    /* 0x000 */ struct HSD_GObj* main; /* the stage GObj (its user_data is this GrGlobal; granim.c granim_StartPart / granim_StepPart take it) */
    /* 0x004 */ s32 kind; /* the ground kind (grLoadStage; grLoadGroundArchive asserts "kind == Gr_Kind_City1" for 9); 1 / 4 / 9 select the stage getters behind grGetLiftBits..grGetValley2RailBits */
    /* 0x008 */ GrData* data;
    /* 0x00C */ GrColl total; /* counts only */
    /* 0x054 */ union {
        GrColl coll; /* the whole block (pass &gp->coll); the members units read directly: */
        struct {
            u8 pad54[0x5C - 0x54];
            /* 0x05C */ GrCollFace* face;
            /* 0x060 */ s32 face_num;
            u8 pad64[0x74 - 0x64];
            /* 0x074 */ GrCollZone* zone;
        };
    };
    /* 0x09C */ GrColl stage_coll;      /* the stage model's own collision tables, built from GrData.coll out of the coll pools (as GroundYaku.coll) */
    /* 0x0E4 */ GrDispBBox dispBBox; /* the stage model's display boxes (grdispbbox_InitGroundState; game/grdispbbox.h) */
    /* 0x0F4 */ struct HSD_JObj* anim_jobj; /* the joint granim.c's granim_StartAnimModel animates with GrData.root_model->anim_joint */
    /* 0x0F8 */ GrCourseVis course_vis; /* the course visibility table (grdispbbox_InitCourseVisibilityTable) */
    /* 0x100 */ T_800E6758* pos_group_vis; /* the position-group visibility table (grdispbbox_SetPositionGroupVisibilityTable) */
    /* 0x104 */ GrPartsAll partsAll; /* the stage model's joints by id / DObjs (dbMapDispBBoxDrawEntry / grdispbbox_UpdateVisiblePartsForCamera)
                                   * / PObjs (game/grparts.h; grInitGroundParts fills it) */
    /* 0x110 */ GrConnectSpl* connect_spl;
    /* 0x114 */ GrConnectSplFlag* spl_flags; /* [spl_id] */
    /* 0x118 */ u16 (*spl_segs)[2];     /* per spline segment: (spl_id, segment) (grcoursespline_InsertSegmentsIntoKdtree) */
    /* 0x11C */ GrRange range;
    /* 0x130 */ u16 (*range_segs)[2]; /* per range spline segment: (range_spl_id, segment) (grrangespline_InsertSegmentsIntoKdtree) */
    /* 0x134 */ GrPos* startpos;
    /* 0x138 */ GrPos* enemypos;
    /* 0x13C */ GrPos* gravitypos;
    /* 0x140 */ GrPos* airflowpos;
    /* 0x144 */ GrPos* conveyerpos;
    /* 0x148 */ GrPos* itempos;
    /* 0x14C */ GrPos* eventpos;
    /* 0x150 */ GrPos* vehiclepos;
    /* 0x154 */ GrPos* globaldeadpos;
    /* 0x158 */ GrPos* localdeadpos;
    /* 0x15C */ GrPos* yakumonopos;
    /* 0x160 */ GrPos* itemareapos;
    /* 0x164 */ GrPos* vehicleareapos;
    /* 0x168 */ struct HSD_GObj* fog; /* the stage fog (hsd_obj an HSD_Fog): grEnableFog / grDisableFog set it when present,
                                       * grSetFogEndScale sets its end_scale */
    /* 0x16C */ GrAirflowAll airflowAll;
    /* 0x210 */ GrSwitchAll switchAll;
    /* 0x454 */ GrRailAll rail_all;
    /* 0x460 */ GrFgmAll fgmAll;   /* graudio.c's map / zone fgm entries */
    /* 0x6FC */ s32 yaku_num;
    /* 0x700 */ struct LbKdtree* tree; /* the stage k-d tree (game/lbkdtree.h; the kd-tree debug display reads it) */
    /* 0x704 */ struct LbKdColl* kdcoll; /* the query on tree (game/lbkdcoll.h): grcoursespline, grrangespline and the ray, swept sphere and zone searches of grlib.c walk its leaves */
    /* 0x708 */ GrDeadData* dead; /* set from data->dead when the stage has dead zones (grglobaldead_Init) */
    /* 0x70C */ struct CoursePos* deadpos; /* [dead->count]: each dead zone's course position (grglobaldead_Init: grFindCoursePositionOnSpline;
                                           * grglobaldead_FindNearestIndex compares them with grGetForwardCourseDistance) */
    /* 0x710 */ void** yaku_common;      /* [data->yaku->yaku_common_data_num]: the common yaku objects (grInitYakumono) */
    /* 0x714 */ s32 fade; /* the lbfade handle (lbfade_Create(3)) the stage fog fades use: grInitFade
                                         * / grStartFade (grfog_StartFade, grfog_StartDefaultFade) / grDestroyFade */
    /* 0x718 */ struct LbAreaLight* area_light; /* the stage's area light (grAreaLight_Init: lbarealight_CreateGlobal) */
    /* 0x71C */ u8 dispbbox_dirty : 1;  /* the display bounding boxes are updated at the next draw, which clears it */
    /* 0x71C */ u8 var_anim_hidden : 1; /* grGX skips the anim model while set (grLoadStage clears it, no setter) */
    /* 0x71C */ u8 x71C_b2 : 1;
    /* 0x71C */ u8 x71C_b3 : 1;
    /* 0x71C */ u8 x71C_b4 : 1;
    /* 0x71C */ u8 x71C_b5 : 1;
    /* 0x71C */ u8 x71C_b6 : 1;
    /* 0x71C */ u8 x71C_b7 : 1;
    u8 pad71D[0x720 - 0x71D];
    /* 0x720 */ u8 disp_preset; /* the debug display preset: dbMapInput steps it (0..28) and sets dbg_disp_flags from
                         * dbMapDispPresetFlags[it]; dbMapInfoPrint shows it + 1 */
    /* 0x721 */ u8 disp_cycle;          /* the map window's X + pad step 0..5: dbg_disp_flags bits = dbMapDispCycleFlags[it] (dbMapInput), as LbDbgState.draw_cycle_a */
    u8 pad722[2];
    /* 0x724 */ union {
        u32 dbg_disp_flags; /* the debug display flags as one word (dbMapInput: &= mask, |= dbMapDispPresetFlags[disp_preset] / dbMapDispCycleFlags[disp_cycle]) */
        struct {
            /* 0x724 */ u8 x724_0 : 5;
            /* 0x724 */ u8 disp_range_route : 1; /* dbGroundRangeRouteDraw; dbGroundRangeRouteInput sets it on A and steps the ends while set */
            /* 0x724 */ u8 disp_area_light : 1; /* the area-light markers; grGX: dbMapAreaLightDraw */
            /* 0x724 */ u8 disp_info : 1; /* dbMap.infoWin shown (dbMapInfoUpdateVisible), dbMapInfoPrint prints only while set */
            /* 0x725 */ u8 disp_dead : 1; /* dbMapDeadDraw; dbMapDeadInput steps dead_sel while set */
            /* 0x725 */ u8 x725_b1 : 1;
            /* 0x725 */ u8 disp_yaku_hit : 1; /* grYakuGX: Hit_DrawCollision of each yaku hit_coll */
            /* 0x725 */ u8 disp_rail : 1; /* dbMapRailDrawSelected; dbMapRailInput steps rail_draw_mode / rail_sel while set */
            /* 0x725 */ u8 disp_rail_all : 1; /* dbMapRailDrawAll; dbMapRailInput steps rail_draw_mode while set */
            /* 0x725 */ u8 var_disp_model_input : 1; /* dbMapModelInput takes the pad only while set */
            /* 0x725 */ u8 disp_gravity : 1; /* dbMapGravityDraw */
            /* 0x725 */ u8 disp_bbox_sel : 1; /* dbMapDispBBoxDrawSelected; dbMapDispBBoxUpdate steps yakuId / bbox_mode while set */
            /* 0x726 */ u8 disp_bbox_cull : 1; /* dbMapDispBBoxDrawCull; dbMapDispBBoxUpdate prints the cull stats while set */
            /* 0x726 */ u8 disp_kdcoll : 1; /* grGX draws dbKdtreeDrawQueries, dbKdtreeUpdate prints dbKdtreePrintQuery */
            /* 0x726 */ u8 disp_kdtree : 1; /* grGX draws dbKdtreeDraw, dbKdtreeUpdate prints dbKdtreePrintNode */
            /* 0x726 */ u8 disp_zone : 1; /* dbMapZoneDrawAll (every zone + the stage bounds) and dbMapRoughDrawAll (every rough) */
            /* 0x726 */ u8 disp_pos : 1; /* dbMapPositionDrawAll: every stage position list (start, enemy, gravity, .. localdead) */
            /* 0x726 */ u8 disp_range_group : 1; /* dbMapSplineDrawRangeGroup: the ranges of dbMap.range_group; dbMapSplineInput steps the group while set */
            /* 0x726 */ u8 disp_range_ct : 1; /* dbMapSplineDrawCtPoint; dbMapSplineInput steps ctPointId / front while set */
            /* 0x726 */ u8 disp_range : 1; /* dbMapSplineDrawRanges */
            /* 0x727 */ u8 disp_spline : 1; /* dbMapSplineDrawSelected; dbMapSplineInput steps splKind / splId while set */
            /* 0x727 */ u8 disp_spline_all : 1; /* dbMapSplineDrawAll */
            /* 0x727 */ u8 disp_coll_bbox : 1; /* dbMapCollBBoxDraw: the face / zone / rough / joint bounding boxes */
            /* 0x727 */ u8 var_disp_mpcoll : 2; /* grGX tests both bits (extrwi 2): dbMapMpCollDrawAll draws when set */
            /* 0x727 */ u8 disp_coll : 1; /* the collision face view: grGX draws it (dbMapCollDraw), dbMapCollInput
                                           * takes its pad input, dbMapCollReset resets it on a preset change */
            /* 0x727 */ u8 disp_anim : 1; /* GrGlobal.anim_jobj drawn (grGX); grLoadStage sets it, dbMapModelInput toggles it */
            /* 0x727 */ u8 disp_model : 1; /* the stage root model and the yaku models drawn (grGX, grYakuGX); grLoadStage sets it, dbMapModelInput toggles it */
        };
    };
    union {                   /* 0x728: stage work */
        s32 indivi_fgm_frame[10]; /* the individual fgm wait counters: graudio_UpdateIndividualFgmTimers' frame array (its assert
                                   * "indiviFgmAll->indiviFgmNum <= frameArrayNum"); the stage inits copy params[i].first_wait in
                                   * (grheat2 / grmachine2 / grvalley2 / grice1) */
        s32 airflow_slot[9];      /* cleared by grSimple2_Init; not read */
        struct {
            struct HSD_GObj* objs[8]; /* the external airflow GObjs grSimple2_CreateAirflow creates
                                   * (grairflow_CreateExternalGobj), one per shape */
            s32 n;                /* how many objs are in use (it stops at 8) */
        } airflow;                /* the same 9 words as grSimple2_CreateAirflow fills them */
    };
    /* 0x750 */ union {
        struct {
            /* 0x750 */ struct HSD_GObj* panel[Gr_PointStrikePanel_Max]; /* grpointstrike_InitPanelHandles' panel yaku */
            /* 0x820 */ s32 panel_num;
        } pointStrike; /* "gp->ls.pointStrike.panel_num" (the union's start is inferred: pointStrike fills 0x750..0x824) */
    } ls;
    /* 0x824 */ u8 bit_counters[500 / 8 + 1]; /* bit counters: grcommon.c grBuildBitCounter marks a bitCounterIdAll list in them */
    /* 0x863 */ u8 var_rail_bit_counters[100 / 8 + 1];/* one bit per rail id of the queried list (bitCounterIdAll), as bit_counters for the parts */
} GrGlobal;

extern GrGlobal* grGlobalP;
extern GrData* stc_grDataLookup[]; /* the loaded GrData by ground kind (cleared by the ground reset) */
void grInitDataLookup(void); /* the ground reset: clears stc_grDataLookup */

/* named by asserts of grrail.c and grlib.c: "grGetSplineDataAll(grGetGlobalP())->rail", "grGetKindCZK(zoneKind) == GrCZK_Jump"
 * (a zone face's kind word without its flags) */
enum {
    GrCZK_SuperJump = 7,
    GrCZK_Jump = 9,
    GrCZK_Spin = 10,
    GrCZK_LocalDead = 0x19
};
static inline s32 grGetKindCZK(s32 zoneKind) { return zoneKind & 0x1FFFFFF; }
static inline GrGlobal* grGetGlobalP(void) { return grGlobalP; }

void grScaleSplines(GrData1C* s, f32 scale);

#endif
