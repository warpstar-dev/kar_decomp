#ifndef GAME_GRZGENE_H
#define GAME_GRZGENE_H

/*
 * the stage enemy (zako) generator of 0x800EF8CC..0x800F3F9C: grZGeneInit sets it up ("grZGeneAdd    this point is
 * unknown course    point:%d\n" is its OSReport for a spawn point off the course), grZGeneSpawnEnemy / grZGeneSpawnChainEnemy spawn an
 * enemy for a slot (Enemy_Create), grzgene.c creates and runs the update GObj and the per-player clear checkers,
 * grZGeneDeactivateSlot .. grZGeneGetSlotEnemyPos read and release the slots. refs/kar_wj names these kar_grairglider_*; the DOL file
 * string of the span is not known, so the header is named after the OSReport. Three globals:
 * grZGeneData the stage's generator data, grZGeneWork the runtime work (memset 0x3C),
 * grZGeneCheckers one checker per player. offset names where no string says more.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/grcoursespline.h"

struct HSD_GObj;

/* GrZGeneData.kinds[], 0x38 bytes. */
typedef struct GrZGeneKindData {
    /* 0x00 */ s16 point; /* modes 1 / 3: the enemypos point slot i spawns at (grGetEnemypos, grZGeneInit) */
    /* 0x02 */ s16 interval; /* grZGeneUpdateSlotBlock: spawn only on frames with GrZGeneWork.frame % interval == 0 (interval > 0) */
    /* 0x04 */ union {
        s16 var_block_rule;  /* mode 1: how the slot's rank and lap blocks combine: 0 neither blocks, 1 both inverted, 2 both must block, 3 either blocks, .. */
        s16 var_alive_group; /* mode 3: 1 the slot counts against alive_max (its enemy has no bound), 2 against st_alive_max */
    };
    /* 0x06 */ union {
        u16 var_rank_mask;   /* mode 1: a mask of var_grZGeneRankBits[GrZGeneChecker.rank] bits (grZGeneUpdateSlotRiders) */
        s16 kind;            /* mode 2: the enemy kind: grZGenePickEnemyKind returns it, grZGeneSpawnChainEnemy spawns it */
    };
    /* 0x08 */ s16 weights[4]; /* grZGenePickEnemyKind's pick weights, indexed by GrZGenePair.kind - 0x50 */
    /* 0x10 */ f32 rider_radius; /* grZGeneUpdateSlotBlock: the radii its rider checks use */
    /* 0x14 */ f32 near_radius;         /* mode 1: the slot's enemy may be removed only while a rider is closer to it than this (var_no_rider_near) */
    /* 0x18 */ s16 spawn_limit; /* grZGeneUpdateSlotBlock: a slot spawns while its spawn_count is below it (0 = no limit) */
    /* 0x1A */ s16 var_slot_lifetime;   /* the slot's enemy lifetime (absolute value) */
    /* 0x1C */ union { s16 var_lifetime_jitter; s16 var_chain_lifetime; f32 var_spawn_radius; }; /* s16 in grZGeneSpawnEnemy / grZGeneSpawnChainEnemy, a radius in grZGeneUpdateSlotBlock mode 3 */
    /* 0x20 */ f32 var_far_radius;      /* the distance test of modes 2 / 3 */
    /* 0x24 */ s16 lifetime; /* |it| is EmSpawnDesc.lifetime (grZGeneCreateEnemy) */
    /* 0x26 */ s16 lifetime_var; /* |it| (below lifetime) randomises lifetime by +-it */
    u8 pad28[0x2C - 0x28];
    /* 0x2C */ f32 bound_radius; /* grZGeneCreateEnemy: EmSpawnDesc.bound_radius (around the slot point) unless var_alive_group == 1 */
    /* 0x30 */ f32 scale;  /* EmSpawnDesc.scale = |scale|, 0 = 1.0 (the three spawn functions) */
    /* 0x34 */ s32 spawn_param; /* copied into EmSpawnDesc.spawn_param by the three spawn functions */
} GrZGeneKindData; /* size 0x38 */

/* the same 0x38-byte row as grZGeneUpdateSlot's weighted kind picks read it: generator mode 1 rolls over kinds1 / w1
 * (4 entries), mode 3 over kinds3 / w3 (5 entries); a weight of -1 ends the list. */
typedef struct GrZGeneKindPick {
    /* 0x00 */ s16 x0;
    /* 0x02 */ s16 x2;
    /* 0x04 */ s16 x4;
    /* 0x06 */ s16 kinds3[5];
    /* 0x10 */ s16 w3[5];
    u8 pad1A[0x1E - 0x1A];
    /* 0x1E */ s16 kinds1[4];
    /* 0x26 */ s16 w1[4];
    u8 pad2E[0x38 - 0x2E];
} GrZGeneKindPick; /* size 0x38 */

/* GrZGeneData.param. */
typedef struct GrZGeneParam {
    /* 0x00 */ s16 alive_max[4]; /* the most spawned enemies alive at once, by GrZGeneWork.player_num - 1: grzgene.c / grZGeneUpdateSlotBlock
                                * compare alive_num with it */
    /* 0x08 */ s16 st_alive_max[4];     /* alive_max's twin for GrZGeneWork.st_alive_num (mode 3, kind var_alive_group 2) */
    /* 0x10 */ f32 var_recent_weight_scale[5];/* scales the weight of a kind spawned recently */
    /* 0x24 */ s16 respawn_delay;  /* added to a slot's respawn_delay when its spawn fails (grZGeneSpawnEnemy / grZGeneSpawnChainEnemy) */
    /* 0x26 */ s16 respawn_random; /* a random 0..n-1 is added to it as well (grZGeneSpawnChainEnemy, grZGeneReleaseSlot) */
    /* 0x28 */ s16 mode; /* the generator mode (grZGeneInit / grzgene.c / grZGeneUpdateSlotBlock switch on it) */
    u8 pad2A[0x2C - 0x2A];
    /* 0x2C */ f32 rider_radius; /* grZGeneUpdateSlotBlock: a rider-distance radius */
} GrZGeneParam;

/* A list of GrZGeneData.groups (grZGenePickEnemyKind, grZGeneUpdateSlot): ends at kind == -1 / weight == -1; the weights sum to the
 * roll range, and the rolled entry's kind is the result (another group when it is 0x50..0x5E). */
typedef struct GrZGenePair {
    /* 0x0 */ s16 kind;
    /* 0x2 */ s16 weight;
} GrZGenePair;

/* The stage's generator data (grZGeneData): GrData.enemy[enemypos id] (grGetZGeneData). */
typedef struct GrZGeneData {
    /* 0x00 */ s16 item_num;            /* the items rows; modes 1 / 3 walk that many slots (i = (i + 1) % item_num) */
    /* 0x04 */ union { GrZGeneKindData* items; GrZGeneKindPick* picks; };
    /* 0x08 */ s16 group_num;           /* the groups lists; GrZGeneWork.hist has one ring per group */
    u8 padA[0xC - 0xA];
    /* 0x0C */ GrZGenePair** groups; /* kinds 0x50..0x5E name group kind - 0x50 (grZGeneUpdateSlot) */

    /* 0x10 */ GrZGeneParam* info;
    u8 pad14[0x18 - 0x14]; /* GrData.enemy rows are 0x18 bytes (grGetZGeneData) */
} GrZGeneData;

/* One spawn slot, GrZGeneWork.ents[], 0x5C bytes. */
typedef struct GrZGeneSlot {
    /* 0x00 */ Vec3 pos;     /* the spawn position (grGetEnemypos with dir / up; grFindCoursePosition(&pos, &course_pos)) */
    /* 0x0C */ Vec3 dir;     /* the spawn direction: EmSpawnDesc.dir */
    /* 0x18 */ Vec3 up;      /* the spawn up: EmSpawnDesc.up */
    /* 0x24 */ CoursePos course_pos; /* its course position; copied into the Enemy_Create arg */
    /* 0x30 */ s32 spawn_count;   /* ++ on every spawn (grZGeneSpawnEnemy); grZGeneUpdateSlotBlock compares it with the kind's spawn_limit */
    /* 0x34 */ s16 respawn_delay; /* counts down every frame (grzgene.c); a failed spawn or a release adds to it, and each spawn of grZGeneSpawnChainEnemy adds 2 to all slots */
    /* 0x36 */ u16 rank_riders;         /* the riders (a bit each) whose race rank the kind spawns for (GrZGeneKindData.var_rank_mask); none -> block.b.rank */
    /* 0x38 */ u16 lap_riders;          /* ... whose lap the kind spawns on (its weights[] as first / last / step / period); none -> block.b.lap */
    /* 0x3A */ u16 range_riders;        /* ... between GrZGeneParam.rider_radius and the kind's rider_radius of the slot; none -> block.b.range */
    /* 0x3C */ u16 var_far_riders; /* grZGeneUpdateSlotBlock: the bits of all active riders while none is near the spawned enemy, else 0 */
    /* 0x3E */ s16 x3E;
    /* 0x40 */ s16 x40;
    /* 0x42 */ s16 x42;
    /* 0x44 */ s16 x44;
    /* 0x46 */ s16 x46;
    /* 0x48 */ s16 x48;
    /* 0x4A */ union {
        u16 h;
        struct {
            /* grZGeneUpdateSlotBlock's spawn checks, one bit each; the slot spawns only while they are clear (grZGeneUpdateSlot) */
            u8 occupied : 1; /* the slot's enemy is alive (id != NULL) */
            u8 full : 1;     /* GrZGeneWork.alive_num has reached GrZGeneParam.alive_max[player_num - 1] */
            u8 limit : 1;    /* spawn_count has reached the kind's spawn_limit */
            u8 interval : 1; /* not a frame of the kind's interval */
            u8 delay : 1;    /* respawn_delay is still running */
            u8 rank : 1;                /* no rider of a wanted rank (rank_riders); combined with lap */
            u8 lap : 1;                 /* no rider on a wanted lap (lap_riders) */
            u8 range : 1;               /* no rider at the wanted distance (range_riders) */
            u8 var_no_rider_near : 1; /* grZGeneUpdateSlotBlock: var_far_riders != 0 (no rider is near the enemy); grZGeneUpdateSlot removes the enemy only while it is 0 */
            u8 low : 7;
        } b;
    } block;
    /* 0x4C */ s16 kind; /* the spawned enemy's kind, -1 = none (grZGeneGetSlotEnemyKind returns it) */
    /* 0x4E */ s16 spawn_index; /* GrZGeneWork.spawn_count at the spawn (= the EmSpawnDesc.spawn_index); 0 on release */
    /* 0x50 */ s16 slot_idx;    /* the slot's own index, set at the spawn; 0 on release (grZGeneReleaseSlot) */
    /* 0x52 */ u8 active : 1; /* 1 on a spawn; grZGeneDeactivateSlot / grZGeneReleaseSlot clear it */
    u8 b6 : 1;
    u8 brest : 6;
    u8 pad53;
    /* 0x54 */ s16 item; /* the GrZGeneData.items row it was spawned from, -1 = none */
    u8 pad56[2];
    /* 0x58 */ struct HSD_GObj* id; /* the spawned enemy (NULL = free) */
} GrZGeneSlot; /* size 0x5C */

/* GrZGeneWork.hist[GrZGeneData.group_num], 0xC bytes. */
typedef struct GrZGeneHist {
    /* 0x0 */ s16 idx;
    /* 0x2 */ s16 vals[5];
} GrZGeneHist;

/* The runtime work (grZGeneWork, 0x3C bytes). */
typedef struct GrZGeneWork {
    /* 0x00 */ struct HSD_GObj* gobj; /* the update GObj (grzgene.c) */
    /* 0x04 */ GrZGeneSlot* ents;
    /* 0x08 */ GrZGeneHist* hist;
    /* 0x0C */ u32 frame;       /* a frame count (grZGeneCheckerProc / grzgene.c: ++) */
    /* 0x10 */ s32 spawn_count; /* ++ on every spawn; the spawn's GrZGeneSlot.spawn_index and EmSpawnDesc.spawn_index */
    /* 0x14 */ u16 alive_num; /* the spawned enemies alive: ++ per spawn, -- in grZGeneReleaseSlot (mode 3: kinds < 0x18 only, st_alive_num the rest) */
    /* 0x16 */ u16 st_alive_num; /* alive_num's twin for the kinds >= 0x18 (the EMKIND_*_ST rows): ++ per such spawn
                              * (grzgene.c), -- in grZGeneReleaseSlot; grZGeneUpdateSlotBlock mode 3 compares it
                              * with GrZGeneParam.st_alive_max */
    /* 0x18 */ s16 x18;
    /* 0x1A */ s16 player_num; /* ++ for each player whose checker gets a rider (grzgene.c) */
    /* 0x1C */ s16 last_slot;  /* the slot of the last spawn; mode 1 starts its slot walk there */
    u8 pad1E[0x20 - 0x1E];
    /* 0x20 */ s32 minutes;      /* minutes / seconds / centiseconds: City_GetMinSecMs's outputs (mode 2) */
    /* 0x24 */ s32 seconds;
    /* 0x28 */ s32 centiseconds;
    /* 0x2C */ s32 time_total; /* time_left when the update GObj is created (grzgene.c) */
    /* 0x30 */ s32 time_left;  /* mode 2: the City Trial clock in frames, (seconds + minutes * 60) * 60 + centiseconds * 0.6 */
    /* 0x34 */ f32 time_rate;  /* time_left / time_total (0 when the time is up and in modes 1 / 3); grZGenePickEnemyKind rolls over 1 - time_rate */
    /* 0x38 */ s32 next_slot; /* mode 2 spawns from slot next_slot, then (next_slot + 1) % grGetEnemyposNum() */
} GrZGeneWork; /* size 0x3C */

/* One per player (grZGeneCheckers[i]), 0x48 bytes: the clear checker state. */
typedef struct GrZGeneChecker {
    /* 0x00 */ struct HSD_GObj* rider_gobj; /* the rider GObj (the checker setup stores plGetRiderGObj(i)), NULL = none */
    /* 0x04 */ Vec3 pos;
    /* 0x10 */ Vec3 tgt;
    /* 0x1C */ Vec3 dir;
    /* 0x28 */ Vec3 up;   /* plGetForwardAndUpVector's up, with dir */
    /* 0x34 */ CoursePos course_pos; /* the player's course position (plGetCoursePos) */
    /* 0x40 */ s16 rank;     /* gmGetRaceRank */
    /* 0x42 */ s16 laps_done; /* gmGetRaceLapsDone */
    /* 0x44 */ u8 has_mic : 1; /* the player holds the Mike copy (plGetCopyKind == 7, hoshi CopyKind COPYKIND_MIC): grZGeneIsMicUsed
                               * then stops every spawn */
    u8 bomb_blasting : 1; /* a bomb of the player blasts (checkNodes: wnBomb_IsBlast); grZGeneIsBombBlasting */
    u8 brest : 6;
    u8 pad45;
    /* 0x46 */ u16 active; /* 1 once the player has a rider GObj (grzgene.c); the checks skip the other players */
} GrZGeneChecker; /* size 0x48 */

/* the generator's own HSD_Randi seed: grZGeneResetGlobals points it at grZGeneRandSeed (= 1) in air ride mode 1
 * on menu 4, else at the current seed; grZGenePickEnemyKind / grZGeneSpawnEnemy / grZGeneSpawnChainEnemy swap it in around HSD_Randi */
extern u32* grZGeneRandSeedPtr;
extern u32 grZGeneRandSeed;
extern GrZGeneChecker* grZGeneCheckers;
extern GrZGeneData* grZGeneData;
extern GrZGeneWork* grZGeneWork;

/* picks a kind by the weights of the pair list (*out = its index, -1 = none); returns its kind, -1 = none */
s32 grZGenePickEnemyKind(s32* out);

s32 grZGeneGetSlotEnemyKind(s32 i);
void grZGeneGetSlotEnemyPos(s32 i, Vec3* out);
BOOL grZGeneIsSlotSpawned(s32 i);
void grZGeneUpdateSlotRiders(s32 s, s32 a);
void grZGeneCombineRankLapBlock(s32 s, s32 a);
void grZGeneUpdateSlotBlock(s32 s, s32 a);
struct HSD_GObj;
void grZGeneProc(struct HSD_GObj* gobj);
void grZGeneCheckerProc(struct HSD_GObj* gobj);

struct Vec3;
s32 grZGeneIsMicUsed(void);
s32 grZGeneIsBombBlasting(void);
void grZGeneUpdateSlot(s32 idx, s32 item);
s32 grZGeneReleaseSlot(struct HSD_GObj* id);
s32 grZGeneIsPosClearOfCheckers(struct Vec3* pos, f32 threshold);
s32 grZGeneIsChainMode(void);

void grZGeneDeactivateSlot(struct HSD_GObj* id);
s32 grZGeneIsPosOutOfView(struct Vec3* pos);
void grZGeneCreateGObj(void);
void grZGenePreloadEnemies(s32 kind);
void grZGeneResetGlobals(void);
struct GrGlobal;
void grLoadStageEnemies(struct GrGlobal* gp);
struct GrGlobal;
void grZGeneInit(struct GrGlobal* gp);

#endif
