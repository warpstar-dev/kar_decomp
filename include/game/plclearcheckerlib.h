#ifndef GAME_PLCLEARCHECKERLIB_H
#define GAME_PLCLEARCHECKERLIB_H

/*
 * plclearcheckerlib.c: the per-player clear checker counters.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"

#define Vc_Type_All_Max 26 /* the stars, then the wheelies */

/* plKoMachinePairTable (10 entries): the machine pairings plRecordKO checks on a KO; a match of (the victim's machine, the
 * attacker's machine), each a machine index (star id, bike id + 0x13), sets bit 15 - n of the attacker's PlState.ko_machine_pair_bits. */
typedef struct PlKoMachinePair {
    s32 victim_machine;
    s32 attacker_machine;
} PlKoMachinePair;

#ifdef __cplusplus
extern "C" {
#endif

s32 plGetEnemyDefeatNum(s32 player, s32 k);
void plRecordCopyAbility(s32 i, s32 v);
u32 plGetYakuBreakNumKind(s32 player, s32 k); /* u32, as every caller reads it (no re-extension of the byte it returns) */
s32 plGetSwallowNum(s32 player);

s32 plGetBoxCollectTotal(s32 i);
s32 plGetItemCollectTotal(s32 i);
s32 plGetSensorBombKONum(s32 player);
s32 plGetGoldSpikeKONum(s32 player);
s32 plGetFireworkKONum(s32 player);
u32 plGetSwordSwingNum(s32 player); /* unsigned as plGetTornadoDefeatNum; AirRide_CheckSwordSwingObjective compares unsigned */
f32 plGetTotalDistance(s32 player);

#ifdef __cplusplus
}
#endif

void plUpdateWalkAndCannonStats(void);
void plclearcheckerlib_SetGoalFlags(s32 player);
void plclearcheckerlib_SetTimeUpFlags(s32 player);
void plRecordLapEnd(s32 i);
void plRecordLapStart(s32 i);
s32 plGetKONum(s32 player);

s32 plGetRivalHitNum(s32 player, s32 k);
s32 plGetEnemyDefeatTotal(s32 player);
s32 plGetTotalTimeSpentMoving(s32 player);
s32 plGetTotalTimeSpentAirborne(s32 player);

void plIncrementItemCollectNum(s32 i, s32 k, s32 m);
void plSetCastleChamber(s32 i);
void plRecordRail(s32 i, s32 k);
void plIncrementCopyWheelZoneNum(s32 i);
void plIncrementDownforceZoneNum(s32 i);

s32 plGetTimeUpRail(s32 player);
s32 plGetTimeUpWalking(s32 player);
s32 plGetGoalSleep(s32 player);
s32 plGetGoalNeedle(s32 player);
s32 plGetGoalWing(s32 player);
s32 plGetFinalLapGain(s32 player);
s32 plGetFastLap(s32 player);
s32 plGetLapDigitsMatch(s32 player);
s32 plGetMaxNoWheelLaps(s32 player);
s32 plGetWheelCopyBomb(s32 player);
s32 plGetWheelCopySleep(s32 player);
u16 plGetKOMachinePairBit(s32 player, s32 b);
s32 plGetCPUKONum(s32 player);
s32 plGetBossKOTime(s32 player);
void plUpdateState(s32 i);
s32 plGetMaxTimeSpentAirborne(s32 player);

void plIncrementYakuBreakNumKind(s32 i, s32 k);
void plSetUsedRecoveryZone(s32 i);
void plIncrementInvisibleBallNum(s32 i);

struct HSD_GObj;
s32 plGetAllWalkingFrames(s32 player);
u32 plGetTornadoDefeatNum(s32 player);
u32 plGetInvisibleBallNumRace(s32 player);
u32 plGetEarlyRivalHit(s32 player);
void plRecordWheelCopy(s32 i, s32 b);
u32 plGetGetOnMachineNum(s32 player);
void plIncrementGetOnMachineNum(s32 i, struct HSD_GObj* x);
struct HitAtkRec;
void plRecordKO(s32 i, struct HitAtkRec* obj, s32 c, s32 d);
u32 plGetTacItemNum(s32 player);
u32 plGetEarlyItemNum(s32 player);
void plDecrementItemCollectNum(s32 i, s32 k);
void plRecordRiderDamage(s32 i, f32 rider_damage_max, f32 b);
u32 plCheckAllCoralBroken(s32 player);
s32 plGetFastestPillarBreakTime(s32 player);
u32 plGetUsedRecoveryZone(s32 player);
u32 plGetCastleChamber(s32 player);
s32 plGetCraterRail(s32 player);
s32 plGetPlainsHoleNum(s32 player);
s32 plGetLiftNum(s32 player);
u32 plGetSwallowNumRace(s32 player);
u32 plGetSkyRingNum(s32 player);
u32 plGetCopyWheelZoneNum(s32 player);
u32 plGetSpinPanelNum(s32 player);
u32 plGetSkyGarden(s32 player);
u32 plGetYakuBreakNumTotal(s32 player);
u32 plGetDownforceZoneNum(s32 player);
u32 plGetGotWallStuck(s32 player);
u32 plGetDragonBumped(s32 player);
u32 plGetDynaBladeTrampled(s32 player);
u32 plGetDynaBladeDamaged(s32 player);
s32 plGetWaterwheelNum(s32 player);
s32 plGetHydraAssembled(s32 player);
s32 plGetDragoonAssembled(s32 player);
void plRecordEnemySwallow(s32 i, struct HSD_GObj* o);
void plIncrementFallDeathNum(s32 i);
void plSetGotWallStuck(s32 i);

s32 plGetGoalSpin(s32 player);
s32 plGetGoalDamaged(s32 player);
s32 plGetGoalAirborne(s32 player);
s32 plGetGoalFire(s32 player);
void plRecordRivalHit(s32 i, s32 j);
void plIncrementSwordSwingNum(s32 i);
void plIncrementTornadoDefeatNum(s32 i);
void plIncrementBoxCollectNum(s32 i, s32 k);
s32 plGetRailBit(s32 player, s32 k);
s32 plCheckAllRails(s32 player);
s32 plCheckAllLifts(s32 player);
s32 plGetSwallowNumKind(s32 player, s32 k);
s32 plGetMaxNoCopySwallowStreak(s32 player);
s32 plGetFallDeathNum(s32 player);
void plSetSkyGarden(s32 i);
void plSetDynaBladeDamaged(s32 i);
void plRecordLift(s32 i, s32 k);
void plIncrementDashPanelNum(s32 i);
void plRecordDashZone(s32 i, s32 id);
void plIncrementYakuBreakNumTotal(s32 i);
void plUpdateWaterwheel(s32 i);
void plResetAttackSerial(void);
void plClearAttackRecords(s32 idx);

s32 plGetDamagedRivalNum(s32 player);
s32 plGetItemCollectNum(s32 i, s32 k);
void plIncrementBumpNum(s32 i);
void plIncrementSpinPanelNum(s32 i);
void plSetDragonBumped(s32 i);
void plSetDynaBladeTrampled(s32 i);
void plMarkLegendaryMachineAssembled(s32 i, s32 k);
void plUpdateFerrisWheel(s32 i);
void plUpdateLapSpeed(s32 i);

#endif
