#ifndef _KAR_GAME_PLSTATS_H_
#define _KAR_GAME_PLSTATS_H_

#include "types.h"

/* the entries of the stat block (PlBlk24.a[k], Stat_AddClamped's idx). Words: DbCommon.dat R10 (the debug index menu's
 * stat list "Weight .. HpMax", then "All"), the order of the debug machine-info stat columns (R4 level 4 "WGT ACL SPD
 * TRN CHG FLY ATK DFS HMX", which dbMachineInfoPrint fills from stats.a[0..8]). */
typedef enum PlStatKind {
    PLSTAT_WEIGHT,
    PLSTAT_ACCEL,
    PLSTAT_SPEEDMAX,
    PLSTAT_TURN,
    PLSTAT_CHARGE, /* 0x04 */
    PLSTAT_FLY,
    PLSTAT_ATTACK,
    PLSTAT_DEFENSE,
    PLSTAT_HPMAX, /* 0x08 */
    PLSTAT_ALL    /* 0x09: the menu's "All" (not a block entry) */
} PlStatKind;

/* the 9-word stat block (f32 each): PlayerData.stats / stats2 (plwork.h), RdWork.stats, VcWork.stats / stats2.
 * plApplyStatBonus reads it as f32; plGetAllStats / Rider_GetStats / MachineGObj_GetStats copy it whole;
 * Stat_AddClamped(stats, idx, n) adds to one entry; Rider_DropPatches sums the positive entries. */
typedef struct PlBlk24 {
    f32 a[9];
} PlBlk24; /* 3 x Vec3 (plApplyStatBonus reads stats2.a[] as f32), copied as a block */

#endif
