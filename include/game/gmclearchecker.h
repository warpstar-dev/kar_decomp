#ifndef GAME_GMCLEARCHECKER_H
#define GAME_GMCLEARCHECKER_H

/*
 * gmclearchecker.c: the clear checker (unlock) tables, addressed by checker type and entry index.
 */

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

u8 ClearChecker_GetRewardNum(u8 type);
u8 ClearChecker_GetClearKindFromRewardKind(u8 type, u8 i);
u8 ClearChecker_GetRewardTypeFromRewardKind(u8 type, u8 i);
u8 ClearChecker_GetRewardValueFromRewardKind(u8 type, u8 i);
/* BOOL; every caller tests the full word (an u8 return would add a clrlwi in mnclearchecker.c) */
s32 ClearChecker_CheckUnlocked(u8 type, u8 i);
void ClearChecker_FindRewardByClearKind(u8 type, u8 id, u8* outIdx, u8* outVal);
void ClearChecker_SetNewUnlock(u8 type, u8 idx);
void ClearChecker_SetNewUnlockNoSfx(u8 type, u8 idx);
u8 ClearChecker_GetClearKindFlags(u8 type, u8 idx);

#ifdef __cplusplus
}
#endif

void ClearChecker_MarkUnlockSfxPlayedThisFrame(void);
void AirRide_CheckObjectivesPerFrame(void);
void AirRide_CheckPlayerFreeRunLapObjectives(s32 ply);
void AirRide_CheckPlayerFinishObjectives(s32 ply);
void fn_8004E5B8(void);
void CityTrial_CheckFreeRunObjectives(void);
void fn_CityTrial_CheckFlightObjectives(void);
void CityTrial_CheckStadiumKOObjectives(void);
s32 CityTrial_CheckStadiumUnlockObjectives(void);

/* the functions CityTrial_MajorExit calls */
void CityTrial_CheckForNewUnlocks(void);
void CityTrial_AddMoveTimeTotal(void);
void CityTrial_CheckStadiumObjectives(void);

/* the functions AirRide_CheckRaceFinishObjectives calls: the live counters whose results it
 * banks in GmClearChecker0 lap_total..ground_mask, and the rule-1 check it runs after the unlock table. */
s32 AirRide_GetLapTotal(void);
s32 AirRide_GetAirborneTimeTotal(void);
s32 AirRide_GetEnemyDefeatTotal(void);
s32 AirRide_GetGoalTotal(void);
s32 AirRide_GetSwallowTotal(void);
s32 AirRide_GetStarShotTotal(void);
s32 AirRide_GetSpinDefeatTotal(void);
s32 AirRide_GetSpinHitTotal(void);
s32 AirRide_GetGroundMask(void);
void AirRide_CheckTimeLimitDistanceObjectives(void);

s32 ClearChecker_CheckForNewUnlocks(u8 type);
void ClearChecker_ShuffleRewardSlots(u8 type);
void AirRide_CheckRaceFinishObjectives(void);
void AirRide_CheckRaceTimeObjectives(s32 arg); /* AirRide_CheckPlayerFinishObjectives passes the player; its first call is gmGetRaceTime(arg) */
void AirRide_CheckTimeAttackObjectives(s32 arg);
void AirRide_CheckFreeRunLapObjectives(s32 arg);

#endif
