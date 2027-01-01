#ifndef GAME_GRBOXGENERATOR_H
#define GAME_GRBOXGENERATOR_H

/*
 * grboxgenerator.c: the item-box generator of a stage. Its state lives in two allocated
 * blocks reached through .sbss pointers: grBoxGeneInfo
 * and the box-candidate lists (stc_grBoxGeneObj).
 *
 * GrBoxGeneInfo holds the box generator state.
 * Names from HAL's assert strings in grboxgenerator.c: grBoxGeneInfo->position_max,
 * ->area_max, ->total_num, ->position_exist[index]; the rest from
 * use (levels/specials/tableA/tableB/flags/fixedId/slots keep the names the views gave them),
 * else xNNN offset names. Scalar types are the ones the matching loads and stores need:
 * rebuild and compare every includer before changing one. .levels / .specials
 * are the stage's whole timing / item tables (their other members from its per-function views).
 */

#include "types.h"
struct HSD_GObj;

/* One row of the timing table: the first row whose `time` is above the progress is in effect: up to `count` boxes, the
 * next box after min..max frames (0x10 bytes). */
typedef struct GrBoxGeneLevel {
    /* 0x00 */ f32 time;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 min;
    /* 0x0C */ s32 max;
} GrBoxGeneLevel;

/* A 1 in `chance` draw adds min..max frames to the lifetime of an item of the initial fill (CityItemSpawn_CreateItem). */
typedef struct GrBoxGeneRange {
    /* 0x00 */ s32 chance;
    /* 0x04 */ s32 min;
    /* 0x08 */ s32 max;
} GrBoxGeneRange;

/* One item / area box position of the stage data (0x10 bytes; the flags pick the modes it is used in). */
typedef struct GrBoxGenePos {
    /* 0x00 */ s32 id;
    /* 0x04 */ u8 var_box : 1;  /* may hold a box */
    u8 var_item : 1;            /* a loose item */
    u8 var_legendary : 1;       /* a legendary piece's box */
    u8 rest : 5;
    u8 pad5[3];
    /* 0x08 */ s32 val;
    /* 0x0C */ s32 weight;
} GrBoxGenePos;

/* GrBoxGeneInfo.levels: the stage's timing table and box positions. */
typedef struct GrBoxGeneLevelTable {
    /* 0x00 */ GrBoxGeneRange* range;
    /* 0x04 */ GrBoxGeneLevel* levels;
    /* 0x08 */ s32 num;
    /* 0x0C */ GrBoxGenePos* position;
    /* 0x10 */ s32 position_num;
    /* 0x14 */ GrBoxGenePos* area;
    /* 0x18 */ s32 area_num;
} GrBoxGeneLevelTable;

/* The weights of the 3 x 3 box colours and sizes, and three 8-long sequences of spawn kinds (indices into var_grBoxGeneSeqKinds; -1 ends one early): [1] while flags & 4, [2] during event 4, else [0]. */
typedef struct GrBoxGeneRates {
    /* 0x00 */ s8 rate[9];
    /* 0x09 */ s8 seq[3][8];
} GrBoxGeneRates;

/* An item's weight per stadium mode (CityItemSpawn_InitItemFallChances), 0x18 bytes. */
typedef struct GrBoxGeneFall {
    /* 0x00 */ s32 id;
    /* 0x04 */ s16 w[8];
    /* 0x14 */ s16 subsequent_w; /* the weight in the follow-up list (GrBoxGeneObj.sp, CityBox_DecideSubsequentPatch; CityItemSpawn_InitItemFallChances) */
    /* 0x16 */ s16 var_same_item_w;     /* the weight in the group drawn from while a fixed item is on (flags & 4) */
} GrBoxGeneFall;

/* The legendary-piece chances (CityItemSpawn_InitLegendaryPieces): per group a percent chance and three lo..hi ranges. */
typedef struct GrBoxGeneLegend {
    /* 0x0 */ s8 c0;
    /* 0x1 */ s8 r0[3][2];
    /* 0x7 */ s8 c1;
    /* 0x8 */ s8 r1[3][2];
} GrBoxGeneLegend;

/* An item's weight per event kind (CityItemSpawn_GetEventItem), 0x10 bytes. */
typedef struct GrBoxGeneEvent {
    /* 0x00 */ s32 id;
    /* 0x04 */ s16 w[6];
} GrBoxGeneEvent;

/* grboxgenerator.c asserts */
#define Gr_BoxGene_NullPos_Max 0x100
#define Gr_Box_Col_Max 3
#define Gr_Box_Size_Max 3

/* Per-item override of the current level (CityItemSpawn_SetSpecialFall matches `kind`). */
typedef struct GrBoxGeneSpecial {
    /* 0x00 */ u8 kind;
    u8 pad1[7];
    /* 0x08 */ s32 count;
    /* 0x0C */ s32 min; /* replaces level.min when both are > 0 (CityItemSpawn_SetSpecialFall), as GrBoxGeneLevel.min / max */
    /* 0x10 */ s32 max; /* replaces level.max */
} GrBoxGeneSpecial;

/* GrBoxGeneSpecialTable.event_falls: one 0x28-byte record per item kind (event_fall_num of them): the weight per event
 * kind and the weight in the follow-up list (read by grboxgenerator.c only) */
typedef struct GrBoxGeneEventFall {
    s32 id;
    s16 vals[16];
    s16 subsequent_w;                   /* 0x24: the weight in the follow-up list (GrBoxGeneObj.sp), as GrBoxGeneFall.subsequent_w */
    u8 pad[2];
} GrBoxGeneEventFall;

/* GrBoxGeneInfo.specials: the stage's item tables. */
typedef struct GrBoxGeneSpecialTable {
    /* 0x00 */ GrBoxGeneRates* rates;
    /* 0x04 */ GrBoxGeneFall* falls;
    /* 0x08 */ s32 fall_num;
    /* 0x0C */ GrBoxGeneLegend* legends;
    /* 0x10 */ GrBoxGeneEventFall* event_falls; /* 0x28-byte entries per item kind (CityItemSpawn_SetEventsItemFallChances: the weight per event, the follow-up weight) */
    /* 0x14 */ s32 event_fall_num; /* their count */
    /* 0x18 */ GrBoxGeneEvent* events;
    /* 0x1C */ s32 event_num;
    /* 0x20 */ GrBoxGeneSpecial* specials;
    /* 0x24 */ s32 num;
} GrBoxGeneSpecialTable;

typedef struct GrBoxGeneItem {
    /* 0x00 */ s32 id;
    /* 0x04 */ s32 vals[3];
} GrBoxGeneItem;

typedef struct GrBoxGeneItemTable {
    u8 pad0[4];
    /* 0x04 */ GrBoxGeneItem* entries;
    /* 0x08 */ s32 num;
} GrBoxGeneItemTable;

/* The stage's item-box generator data: GrData.item[itempos id] (grGetItemData, 0x14 bytes);
 * CityItemSpawn_Init copies it into GrBoxGeneInfo.x4..tableB. */
typedef struct GrBoxGeneData {
    /* 0x00 */ void* x0;
    /* 0x04 */ GrBoxGeneLevelTable* levels;
    /* 0x08 */ GrBoxGeneSpecialTable* specials;
    /* 0x0C */ GrBoxGeneItemTable* tableA;
    /* 0x10 */ GrBoxGeneItemTable* tableB;
} GrBoxGeneData;

/* A recently spawned box (ring buffer GrBoxGeneInfo.slots). */
typedef struct GrBoxGeneSlot {
    /* 0x00 */ s32 type;
    /* 0x04 */ s32 idx;
} GrBoxGeneSlot;

typedef struct GrBoxGeneInfo {
    /* 0x000 */ struct HSD_GObj* gobj;
    /* 0x004 */ void* x4;
    /* 0x008 */ GrBoxGeneLevelTable* levels;
    /* 0x00C */ GrBoxGeneSpecialTable* specials;
    /* 0x010 */ GrBoxGeneItemTable* tableA;
    /* 0x014 */ GrBoxGeneItemTable* tableB;
    /* 0x018 */ s32 position_max;
    /* 0x01C */ s32 area_max;
    /* 0x020 */ s32 total_num;
    /* 0x024 */ s32 spawn_count;  /* boxes spawned so far (CityItemSpawn_IncrementNum adds every n > 0): the ItemSpawn
                                   * exist_index; the initial fill runs until it reaches its level's count */
    /* 0x028 */ s32 first_count;            /* write-only: the first level row's count, capped at area_max + position_max (CityItemSpawn_Init) */
    /* 0x02C */ s32 timer;        /* frames until the next box: min..max of the level in effect, at least 4 */
    /* 0x030 */ s32 seq_pos;      /* the position in the current GrBoxGeneRates sequence (0 after its -1 or 8th entry) */
    /* 0x034 */ s32 fixedId;
    /* 0x038 */ s32 flags;
    /* 0x03C */ GrBoxGeneLevel level; /* the level used while flags & 1: CityItemSpawn_SetSpecialFall fills it, CityItemSpawn_ResetSpecialFall clears it */
    /* 0x04C */ u8 position_exist[0x100];
    /* 0x14C */ u8 area_spot[0x100]; /* per item area: which of the 13 spread offsets its next box takes
                                   * (CityItemSpawn_LoadAreaSpot; CityItemSpawn_Init staggers the start) */
    /* 0x24C */ GrBoxGeneSlot slots[8];
    /* 0x28C */ s32 slotIdx;
    /* 0x290 */ s32 minutes;      /* minutes / seconds / centiseconds: City_GetMinSecMs's outputs
                                   * (CityItemSpawn_UpdateAndCheckToSpawn, CityItemSpawn_Init; as
                                   * GrZGeneWork) */
    /* 0x294 */ s32 seconds;
    /* 0x298 */ s32 centiseconds;
    /* 0x29C */ s32 time_left;    /* the City Trial clock in frames, (seconds + minutes * 60) * 60 + centiseconds * 0.6 */
    /* 0x2A0 */ s32 time_total;   /* time_left when CityItemSpawn_Init runs */
    /* 0x2A4 */ f32 progress;       /* 1 - time_left / time_total (1.0 once the time is up; CityItemSpawn_UpdateAndCheckToSpawn), compared with
                                   * GrBoxGeneLevel.time (CityItemSpawn_SetSpecialFall) */
    /* 0x2A8 */ u8 active : 1;   /* set at the end of CityItemSpawn_Create; the spawn proc does nothing while clear */
    u8 filling : 1;            /* the initial fill (CityItemSpawn_Init sets it): the first level row is used until
                                * spawn_count reaches its count; its boxes get the timing table's lifetime bonus
                                * (CityItemSpawn_CreateItem) */
    u8 rest : 6;
} GrBoxGeneInfo;

/* LegendaryPeiceData: the two legendary-piece groups (0x74 bytes). */
typedef struct GrBoxGeneLegendSlot {
    /* 0x00 */ u8 count;
    u8 pad1[3];
    /* 0x04 */ f32 threshold[3];
    /* 0x10 */ s32 obj[3];
    /* 0x1C */ s32 area[3];   /* the item area each placed piece's box went to (CityItemSpawn_SetLegendaryPieceBox; -1: none) */
    /* 0x28 */ s32 spot[3];   /* and its spread offset there (CityItemSpawn_LoadAreaSpot skips a spot that holds one) */
    /* 0x34 */ u8 pending : 1;
    u8 enabled : 1;
    u8 rest : 6;
    u8 pad35[3];
} GrBoxGeneLegendSlot;

typedef struct GrBoxGeneLegendData {
    /* 0x00 */ GrBoxGeneLegend* ent;
    /* 0x04 */ GrBoxGeneLegendSlot a;
    /* 0x3C */ GrBoxGeneLegendSlot b;
} GrBoxGeneLegendData;

/* Candidate item lists, [0..2] per box colour, [3] the group drawn from while a fixed item is on (flags & 4), then the follow-up list (0x275 bytes). */
typedef struct GrBoxGeneGroup {
    /* 0x00 */ u8 kind[0x44];
    /* 0x44 */ u8 val[0x44];
    /* 0x88 */ u8 count;
} GrBoxGeneGroup;

/* The follow-up list CityBox_DecideSubsequentPatch draws from (0x51 bytes). */
typedef struct GrBoxGeneSpecialGroup {
    /* 0x00 */ u8 kind[0x28];
    /* 0x28 */ u8 val[0x28];
    /* 0x50 */ u8 count;
} GrBoxGeneSpecialGroup;

typedef struct GrBoxGeneObj {
    /* 0x000 */ GrBoxGeneGroup grp[4];
    /* 0x224 */ GrBoxGeneSpecialGroup sp;
} GrBoxGeneObj;

extern GrBoxGeneInfo* grBoxGeneInfo;
extern GrBoxGeneObj* stc_grBoxGeneObj;
extern GrBoxGeneLegendData* legendaryPieceData;

s32 CityItemSpawn_GetRandomItemID(s32 kind, s32 match, s32 flags);

void CityItemSpawn_Create(void);

void CityItemSpawn_AllocItemFall(void);
s32 CityBox_DecideSubsequentPatch(s32 id, s32 flags);
struct GrGlobal;
void CityItemSpawn_InitGrBoxGeneInfo(struct GrGlobal* gp);

s32 CityItemSpawn_UpdateAndCheckToSpawn(void);
void CityItemSpawn_Think(struct HSD_GObj* gobj);
s32 CityItemSpawn_DetermineBoxColSize(s32* col, s32* size);
s32 CityItemSpawn_GetEventItem(s32 kind);
void CityItemSpawn_Init(void);
void CityItemSpawn_SetSpecialFall(s32 kind);

void CityItemSpawn_ClearLegendaryPiece(s32 id);

struct HSD_GObj;
/* the item gobj (itReleaseCitySpawn passes it; its spawn point comes from Item_GetSpawnPoint) */
void CityItemSpawn_DecrementNum(struct HSD_GObj* gobj);
void fn_grBoxGenerator_OnItemRelease(struct HSD_GObj* gobj); /* an empty stub; fn_Item_ReleaseBoxGeneratorSlot passes the item GObj */
void CityItemSpawn_SetEventsItemFallChances(s32 idx);
void CityItemSpawn_InitItemFallChances(s32 mode); /* the two resets pass CityTrial_GetCurrentStadiumsGroup() (they declared it (void), the group still in r3) */

void CityItemSpawn_IncrementNum(s32 n);
void CityItemSpawn_Start(void);
void CityItemSpawn_IncrementPositionExist(s32 index, s32 flag);
void CityItemSpawn_InitLegendaryPieces(void);
struct HSD_GObj;
struct Vec3;
void CityItemSpawn_LoadAreaSpot(s32 id, struct Vec3* a, struct Vec3* b, struct Vec3* c, s32* out);
struct HSD_GObj* CityItemSpawn_CreateItem(s32 kind, s32 gene_group, s32 drop_tier, struct Vec3* pos, struct Vec3* forward, s32 spawn_point, s32 spawn_point_kind, s32 type);

#endif
