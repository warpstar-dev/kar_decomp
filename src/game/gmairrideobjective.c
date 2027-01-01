#include "types.h"
#include "game/gmglobal.h"
#include "game/lbnet.h"
#include "game/gmclearchecker.h"
#include "game/plclearchecker.h"
#include "game/plclearcheckerlib.h"
#include "game/stage.h"
#include "game/grlib.h"

typedef BOOL (*CheckFn)(s32 id);

BOOL AirRide_CheckLapTotalObjective(s32 type);
BOOL AirRide_CheckAirborneTimeObjective(s32 id);
BOOL AirRide_CheckEnemyDefeatObjective(s32 id);
BOOL AirRide_CheckSwallowKindObjective(s32 id);
BOOL AirRide_CheckGoalTotalObjective(s32 id);
BOOL AirRide_CheckSwallowTotalObjective(s32 id);
BOOL AirRide_CheckStarShotTotalObjective(s32 id);
BOOL AirRide_CheckNoCopySwallowObjective(s32 id);
BOOL AirRide_CheckSwordSwingObjective(s32 id);
BOOL AirRide_CheckTornadoDefeatObjective(s32 id);
BOOL AirRide_CheckSpinDefeatObjective(s32 id);
BOOL AirRide_CheckSpinHitObjective(s32 id);
BOOL AirRide_CheckLapDigitsObjective(s32 id);
BOOL AirRide_CheckAllGroundsObjective(s32 id);
BOOL AirRide_CheckFinalLapGainObjective(s32 id);
BOOL AirRide_CheckGoalSpinObjective(s32 id);
BOOL AirRide_CheckGoalDamagedObjective(s32 id);
BOOL AirRide_CheckGoalAirborneObjective(s32 id);
BOOL AirRide_CheckGoalSleepObjective(s32 id);
BOOL AirRide_CheckGoalFireObjective(s32 id);
BOOL AirRide_CheckGoalNeedleObjective(s32 id);
BOOL AirRide_CheckGoalWingObjective(s32 id);
BOOL AirRide_CheckFallDeathObjective(s32 id);
BOOL AirRide_CheckPlantsSwallowObjective(s32 id);
BOOL AirRide_CheckPlantsFastLapObjective(s32 id);
BOOL AirRide_CheckSkyNoWheelObjective(s32 id);
BOOL AirRide_CheckSkySwallowObjective(s32 id);
BOOL AirRide_CheckCheckSpinPanelObjective(s32 id);
BOOL AirRide_CheckCheckYakuBreakObjective(s32 id);
BOOL AirRide_CheckCheckSwallowObjective(s32 id);
BOOL AirRide_CheckIceYakuBreakObjective(s32 id);
BOOL AirRide_CheckDesertCoralObjective(s32 id);
BOOL AirRide_CheckDesertDownforceObjective(s32 id);
BOOL AirRide_CheckDesertInvisibleBallObjective(s32 id);
BOOL AirRide_CheckMachineCannonObjective(s32 id);
BOOL AirRide_CheckMachineNoWallStuckObjective(s32 id);
BOOL AirRide_CheckHeatAllRailsObjective(s32 id);
BOOL AirRide_CheckHeatDragonObjective(s32 id);
BOOL AirRide_CheckHeatAllLiftsObjective(s32 id);
BOOL AirRide_CheckValleyAllRailsObjective(s32 id);
BOOL AirRide_CheckValleyCopyWheelObjective(s32 id);

static CheckFn var_AirRide_RaceFinishObjectiveChecks[0x1E] = {
    AirRide_CheckLapTotalObjective,
    AirRide_CheckLapTotalObjective,
    AirRide_CheckSwallowKindObjective,
    AirRide_CheckSwallowKindObjective,
    AirRide_CheckSwallowKindObjective,
    AirRide_CheckSwallowKindObjective,
    AirRide_CheckGoalTotalObjective,
    AirRide_CheckNoCopySwallowObjective,
    AirRide_CheckSwordSwingObjective,
    AirRide_CheckTornadoDefeatObjective,
    AirRide_CheckFinalLapGainObjective,
    AirRide_CheckGoalSpinObjective,
    AirRide_CheckGoalDamagedObjective,
    AirRide_CheckGoalAirborneObjective,
    AirRide_CheckGoalSleepObjective,
    AirRide_CheckGoalFireObjective,
    AirRide_CheckGoalNeedleObjective,
    AirRide_CheckGoalWingObjective,
    AirRide_CheckPlantsSwallowObjective,
    AirRide_CheckSkySwallowObjective,
    AirRide_CheckCheckSpinPanelObjective,
    AirRide_CheckCheckYakuBreakObjective,
    AirRide_CheckCheckSwallowObjective,
    AirRide_CheckIceYakuBreakObjective,
    AirRide_CheckDesertCoralObjective,
    AirRide_CheckDesertDownforceObjective,
    AirRide_CheckDesertInvisibleBallObjective,
    AirRide_CheckMachineNoWallStuckObjective,
    AirRide_CheckHeatAllRailsObjective,
    AirRide_CheckHeatAllLiftsObjective,
};

static CheckFn var_AirRide_PerFrameObjectiveChecks[0x11] = {
    AirRide_CheckAirborneTimeObjective,
    AirRide_CheckAirborneTimeObjective,
    AirRide_CheckEnemyDefeatObjective,
    AirRide_CheckEnemyDefeatObjective,
    AirRide_CheckSwallowTotalObjective,
    AirRide_CheckStarShotTotalObjective,
    AirRide_CheckSpinDefeatObjective,
    AirRide_CheckSpinHitObjective,
    AirRide_CheckLapDigitsObjective,
    AirRide_CheckAllGroundsObjective,
    AirRide_CheckFallDeathObjective,
    AirRide_CheckPlantsFastLapObjective,
    AirRide_CheckSkyNoWheelObjective,
    AirRide_CheckMachineCannonObjective,
    AirRide_CheckHeatDragonObjective,
    AirRide_CheckValleyAllRailsObjective,
    AirRide_CheckValleyCopyWheelObjective,
};

static u8 var_AirRide_RaceFinishObjectiveIds[0x1E] = { 0x00, 0x01, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x10, 0x1C, 0x1E, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x5B, 0x5C, 0x5F, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x6A, 0x6D, 0x6E, 0x70 };

static u8 var_AirRide_PerFrameObjectiveIds[0x11] = { 0x02, 0x03, 0x04, 0x05, 0x0E, 0x0F, 0x1F, 0x20, 0x53, 0x54, 0x5E, 0x60, 0x61, 0x6B, 0x6F, 0x72, 0x74 };

void AirRide_CheckObjectivesPerFrame(void) {
    GmGlobal* g;
    s32 i;
    u8 id;
    CheckFn fn;

    if ((s32)lbNetIsLinked() || gmIsReplay() || gmIsTitleMode() || gmIsTimeAttackEnded()) {
        return;
    }
    if (gmGetCurrentMajor() == 4) {
        g = gmGetGlobalP();
        for (i = 0; i < 4; i++) {
            id = var_AirRide_PerFrameObjectiveIds[g->race.clearchecker_index];
            if (!(ClearChecker_GetClearKindFlags(0, id) & 5)) {
                fn = var_AirRide_PerFrameObjectiveChecks[g->race.clearchecker_index];
                if (fn != NULL && fn(id) == 1) {
                    ClearChecker_SetNewUnlock(0, id);
                }
            }
            g->race.clearchecker_index++;
            if (g->race.clearchecker_index >= 0x11) {
                g->race.clearchecker_index = 0;
            }
        }
    }
}

void AirRide_CheckPlayerFreeRunLapObjectives(s32 ply) {
    if ((s32)lbNetIsLinked() || gmIsReplay() || gmIsTitleMode()) {
        return;
    }
    if (gmGetCurrentMajor() == 4 && plGetPKind(ply) == 0 && gmGetAirRideMode() == 2) {
        AirRide_CheckFreeRunLapObjectives(ply);
    }
}

void AirRide_CheckPlayerFinishObjectives(s32 ply) {
    s8 kind;

    if ((s32)lbNetIsLinked() || gmIsReplay() || gmIsTitleMode()) {
        return;
    }
    if (gmGetCurrentMajor() == 4 && plGetPKind(ply) == 0) {
        kind = gmGetAirRideMode();
        if (kind == 0 && gmGetGameTempo() == 1) {
            if (gmGetRule() == 0) {
                AirRide_CheckRaceTimeObjectives(ply);
            }
        } else if (kind == 1) {
            AirRide_CheckTimeAttackObjectives(ply);
        }
    }
}

void AirRide_CheckRaceFinishObjectives(void) {
    GmClearChecker0* cc;
    s32 i;
    u8 id;
    CheckFn fn;

    if ((s32)lbNetIsLinked() || gmIsReplay() || gmIsTitleMode()) {
        return;
    }
    if (gmGetCurrentMajor() == 4) {
        cc = gmGetClearcheckerAirRideP();
        for (i = 0; i < 0x1E; i++) {
            id = var_AirRide_RaceFinishObjectiveIds[i];
            if (!(ClearChecker_GetClearKindFlags(0, id) & 5)) {
                fn = var_AirRide_RaceFinishObjectiveChecks[i];
                if (fn != NULL && fn(id) == 1) {
                    ClearChecker_SetNewUnlock(0, id);
                }
            }
        }
        if (gmGetRule() == 1) {
            AirRide_CheckTimeLimitDistanceObjectives();
        }
        cc->lap_total = AirRide_GetLapTotal();
        cc->airborne_time_total = AirRide_GetAirborneTimeTotal();
        cc->enemy_defeat_total = AirRide_GetEnemyDefeatTotal();
        cc->goal_total = AirRide_GetGoalTotal();
        cc->swallow_total = AirRide_GetSwallowTotal();
        cc->star_shot_total = AirRide_GetStarShotTotal();
        cc->spin_defeat_total = AirRide_GetSpinDefeatTotal();
        cc->spin_hit_total = AirRide_GetSpinHitTotal();
        cc->ground_mask = AirRide_GetGroundMask();
    }
}

s32 AirRide_GetLapTotal(void) {
    s8 mode = gmGetAirRideMode();
    GmClearChecker0* cc = gmGetClearcheckerAirRideP();
    s32 i;
    s32 sum = 0;
    s32 kind;
    s32 v;

    for (i = 0; i < 5; i++) {
        kind = plGetPKind(i);
        if (kind == 0 || (kind == 1 && mode == 1)) {
            v = gmGetRaceLap(i);
            if (v > 0) {
                sum += v;
            }
        }
    }
    sum += cc->lap_total;
    return sum;
}

BOOL AirRide_CheckLapTotalObjective(s32 type) {
    s32 need;
    s32 total = AirRide_GetLapTotal();

    if (type == 0) {
        need = 100;
    } else if (type == 1) {
        need = 300;
    }
    if (total >= need) {
        return TRUE;
    }
    return FALSE;
}

s32 AirRide_GetAirborneTimeTotal(void) {
    s8 mode = gmGetAirRideMode();
    GmClearChecker0* cc = gmGetClearcheckerAirRideP();
    s32 i;
    s32 sum = 0;
    s32 kind;

    for (i = 0; i < 5; i++) {
        kind = plGetPKind(i);
        if (kind == 0 || (kind == 1 && mode == 1)) {
            sum += plGetTotalTimeSpentAirborne(i);
        }
    }
    sum += cc->airborne_time_total;
    return sum;
}

BOOL AirRide_CheckAirborneTimeObjective(s32 id)
{
    s32 thresh;
    s32 n;

    n = AirRide_GetAirborneTimeTotal();
    if (id == 2) {
        thresh = 0x1A5E0;
    } else if (id == 3) {
        thresh = 0x34BC0;
    }
    if (n >= thresh) {
        return TRUE;
    }
    return FALSE;
}

s32 AirRide_GetEnemyDefeatTotal(void)
{
    s32 kind;
    s32 i;
    s32 sum;
    s8 mode;
    GmClearChecker0* p;

    mode = gmGetAirRideMode();
    p = gmGetClearcheckerAirRideP();
    sum = 0;
    for (i = 0; i < 5; i++) {
        kind = plGetPKind(i);
        if (kind == 0 || (kind == 1 && mode == 1)) {
            sum += plGetEnemyDefeatTotal(i);
            sum += plGetSwallowNum(i);
        }
    }
    sum += p->enemy_defeat_total;
    return sum;
}

BOOL AirRide_CheckEnemyDefeatObjective(s32 id)
{
    u32 thresh;
    u32 n;

    n = AirRide_GetEnemyDefeatTotal();
    if (id == 4) {
        thresh = 300;
    } else if (id == 5) {
        thresh = 1000;
    }
    if (n >= thresh) {
        return TRUE;
    }
    return FALSE;
}

static inline BOOL anyFlag(void)
{
    s32 i;

    for (i = 0; i < 5; i++) {
        if (plGetPKind(i) == 0 && gmGetRaceGoal(i) != 0) {
            return TRUE;
        }
    }
    return FALSE;
}

static inline BOOL isActive(void)
{
    if (gmGetAirRideMode() == 0) {
        if (gmGetRule() == 0) {
            if (anyFlag()) {
                return TRUE;
            }
        } else if (gmGetRaceTimeLeft() <= 0) {
            return TRUE;
        }
    }
    return FALSE;
}

BOOL AirRide_CheckSwallowKindObjective(s32 id)
{
    u32 n;
    u32 thresh;
    s32 i;

    if (isActive()) {
        for (i = 0; i < 5; i++) {
            if (plGetPKind(i) == 0 && gmGetRaceRank(i) == 0) {
                n = 0;
                switch (id) {
                case 6:
                    n = plGetSwallowNumKind(i, 0xB);
                    n += plGetSwallowNumKind(i, 0x23);
                    n += plGetSwallowNumKind(i, 0x3B);
                    thresh = 3;
                    break;
                case 7:
                    n = plGetSwallowNumKind(i, 0xD);
                    n += plGetSwallowNumKind(i, 0x25);
                    n += plGetSwallowNumKind(i, 0x3D);
                    thresh = 3;
                    break;
                case 8:
                    n = plGetSwallowNumKind(i, 5);
                    n += plGetSwallowNumKind(i, 0x1D);
                    n += plGetSwallowNumKind(i, 0x35);
                    thresh = 3;
                    break;
                case 9:
                    n = plGetSwallowNumKind(i, 8);
                    n += plGetSwallowNumKind(i, 0x20);
                    n += plGetSwallowNumKind(i, 0x38);
                    thresh = 3;
                    break;
                }
                if (n >= thresh) {
                    return TRUE;
                }
            }
        }
    }
    return FALSE;
}

s32 AirRide_GetGoalTotal(void)
{
    GmClearChecker0* cc = gmGetClearcheckerAirRideP();
    s32 i;
    s32 sum;

    sum = cc->goal_total;
    for (i = 0; i < 5; i++) {
        if (plGetPKind(i) == 0 && gmGetRaceGoal(i) != 0) {
            sum++;
        }
    }
    return sum;
}

BOOL AirRide_CheckGoalTotalObjective(s32 id)
{
    if (AirRide_GetGoalTotal() >= 3) {
        return TRUE;
    }
    return FALSE;
}

s32 AirRide_GetSwallowTotal(void)
{
    s32 kind;
    s32 sum;
    s32 i;
    s8 mode;
    GmClearChecker0* p;

    mode = gmGetAirRideMode();
    p = gmGetClearcheckerAirRideP();
    sum = 0;
    for (i = 0; i < 5; i++) {
        kind = plGetPKind(i);
        if (kind == 0 || (kind == 1 && mode == 1)) {
            sum += plGetSwallowNum(i);
        }
    }
    sum += p->swallow_total;
    return sum;
}

BOOL AirRide_CheckSwallowTotalObjective(s32 id)
{
    if ((u32)AirRide_GetSwallowTotal() >= 200) {
        return TRUE;
    }
    return FALSE;
}

s32 AirRide_GetStarShotTotal(void)
{
    s32 kind;
    s32 sum;
    s32 i;
    s8 mode;
    GmClearChecker0* p;

    mode = gmGetAirRideMode();
    p = gmGetClearcheckerAirRideP();
    sum = 0;
    for (i = 0; i < 5; i++) {
        kind = plGetPKind(i);
        if (kind == 0 || (kind == 1 && mode == 1)) {
            sum += plGetEnemyDefeatNum(i, 0xF);
            sum += plGetEnemyDefeatNum(i, 0x15);
        }
    }
    sum += p->star_shot_total;
    return sum;
}

BOOL AirRide_CheckStarShotTotalObjective(s32 id)
{
    if ((u32)AirRide_GetStarShotTotal() >= 100) {
        return TRUE;
    }
    return FALSE;
}

BOOL AirRide_CheckNoCopySwallowObjective(s32 id)
{
    s32 i;

    if (anyFlag()) {
        for (i = 0; i < 5; i++) {
            if (plGetPKind(i) == 0 && gmGetRaceRank(i) == 0 && plGetMaxNoCopySwallowStreak(i) >= 5) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

BOOL AirRide_CheckSwordSwingObjective(s32 id)
{
    s32 i;

    if (isActive()) {
        for (i = 0; i < 5; i++) {
            if (plGetPKind(i) == 0 && gmGetRaceRank(i) == 0 && plGetSwordSwingNum(i) == 10) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

BOOL AirRide_CheckTornadoDefeatObjective(s32 id)
{
    s32 i;

    if (isActive()) {
        for (i = 0; i < 5; i++) {
            if (plGetPKind(i) == 0 && gmGetRaceRank(i) == 0 && plGetTornadoDefeatNum(i) >= 15) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

s32 AirRide_GetSpinDefeatTotal(void)
{
    s32 kind;
    s32 sum;
    s32 i;
    s8 mode;
    GmClearChecker0* p;

    mode = gmGetAirRideMode();
    p = gmGetClearcheckerAirRideP();
    sum = 0;
    for (i = 0; i < 5; i++) {
        kind = plGetPKind(i);
        if (kind == 0 || (kind == 1 && mode == 1)) {
            sum += plGetEnemyDefeatNum(i, 0x10);
        }
    }
    sum += p->spin_defeat_total;
    return sum;
}

BOOL AirRide_CheckSpinDefeatObjective(s32 id)
{
    if ((u32)AirRide_GetSpinDefeatTotal() >= 10) {
        return TRUE;
    }
    return FALSE;
}

s32 AirRide_GetSpinHitTotal(void)
{
    s32 kind;
    s32 sum;
    s32 i;
    s8 mode;
    GmClearChecker0* p;

    mode = gmGetAirRideMode();
    p = gmGetClearcheckerAirRideP();
    sum = 0;
    for (i = 0; i < 5; i++) {
        kind = plGetPKind(i);
        if (kind == 0 || (kind == 1 && mode == 1)) {
            sum += plGetRivalHitNum(i, 0x10);
        }
    }
    sum += p->spin_hit_total;
    return sum;
}

BOOL AirRide_CheckSpinHitObjective(s32 id)
{
    if ((u32)AirRide_GetSpinHitTotal() >= 20) {
        return TRUE;
    }
    return FALSE;
}

BOOL AirRide_CheckLapDigitsObjective(s32 id)
{
    s32 i;

    for (i = 0; i < 5; i++) {
        if (plGetPKind(i) == 0 && plGetLapDigitsMatch(i) != 0) {
            return TRUE;
        }
    }
    return FALSE;
}

s32 AirRide_GetGroundMask(void)
{
    GmClearChecker0* cc = gmGetClearcheckerAirRideP();
    s32 mask;

    mask = cc->ground_mask;
    mask |= 1 << stGetGroundId(gmGetCurrentStageKind());
    return mask;
}

BOOL AirRide_CheckAllGroundsObjective(s32 id)
{
    BOOL result;
    s32 mask;
    s32 i;

    result = TRUE;
    mask = AirRide_GetGroundMask();
    for (i = 0; i < 9; i++) {
        if (!(mask & (1 << i)) && i != 6) {
            result = FALSE;
        }
    }
    return result;
}

BOOL AirRide_CheckFinalLapGainObjective(s32 id)
{
    s32 i;

    if (anyFlag()) {
        for (i = 0; i < 5; i++) {
            if (plGetPKind(i) == 0 && gmGetRaceRank(i) == 0 && plGetFinalLapGain(i) >= 3) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

BOOL AirRide_CheckGoalSpinObjective(s32 id)
{
    s32 i;

    if (anyFlag()) {
        for (i = 0; i < 5; i++) {
            if (plGetPKind(i) == 0 && gmGetRaceRank(i) == 0 && plGetGoalSpin(i) != 0) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

BOOL AirRide_CheckGoalDamagedObjective(s32 id)
{
    s32 i;

    if (anyFlag()) {
        for (i = 0; i < 5; i++) {
            if (plGetPKind(i) == 0 && gmGetRaceRank(i) == 0 && plGetGoalDamaged(i) != 0) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

BOOL AirRide_CheckGoalAirborneObjective(s32 id)
{
    s32 i;

    if (anyFlag()) {
        for (i = 0; i < 5; i++) {
            if (plGetPKind(i) == 0 && gmGetRaceRank(i) == 0 && plGetGoalAirborne(i) != 0) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

BOOL AirRide_CheckGoalSleepObjective(s32 id)
{
    s32 i;

    if (anyFlag()) {
        for (i = 0; i < 5; i++) {
            if (plGetPKind(i) == 0 && gmGetRaceRank(i) == 0 && plGetGoalSleep(i) != 0) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

BOOL AirRide_CheckGoalFireObjective(s32 id)
{
    s32 i;

    if (anyFlag()) {
        for (i = 0; i < 5; i++) {
            if (plGetPKind(i) == 0 && gmGetRaceRank(i) == 0 && plGetGoalFire(i) != 0) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

BOOL AirRide_CheckGoalNeedleObjective(s32 id)
{
    s32 i;

    if (anyFlag()) {
        for (i = 0; i < 5; i++) {
            if (plGetPKind(i) == 0 && gmGetRaceRank(i) == 0 && plGetGoalNeedle(i) != 0) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

BOOL AirRide_CheckGoalWingObjective(s32 id)
{
    s32 i;

    if (anyFlag()) {
        for (i = 0; i < 5; i++) {
            if (plGetPKind(i) == 0 && gmGetRaceRank(i) == 0 && plGetGoalWing(i) != 0) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

BOOL AirRide_CheckFallDeathObjective(s32 id)
{
    s32 i;

    for (i = 0; i < 5; i++) {
        if (plGetPKind(i) == 0 && (u32)plGetFallDeathNum(i) >= 3) {
            return TRUE;
        }
    }
    return FALSE;
}

BOOL AirRide_CheckPlantsSwallowObjective(s32 id)
{
    s32 i;

    if (isActive() && stGetGroundId(gmGetCurrentStageKind()) == 0) {
        for (i = 0; i < 5; i++) {
            if (plGetPKind(i) == 0 && gmGetRaceRank(i) == 0 && plGetSwallowNumRace(i) >= 20) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

BOOL AirRide_CheckPlantsFastLapObjective(s32 id)
{
    s32 i;

    if (stGetGroundId(gmGetCurrentStageKind()) == 0) {
        for (i = 0; i < 5; i++) {
            if (plGetPKind(i) == 0 && plGetFastLap(i) != 0) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

BOOL AirRide_CheckSkyNoWheelObjective(s32 id)
{
    s32 i;

    if (stGetGroundId(gmGetCurrentStageKind()) == 7) {
        for (i = 0; i < 5; i++) {
            if (plGetPKind(i) == 0 && plGetMaxNoWheelLaps(i) >= 3) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

static inline s32 anyHuman(void) {
    s32 i;
    for (i = 0; i < 5; i++) {
        if (plGetPKind(i) == 0 && gmGetRaceGoal(i) != 0) {
            return 1;
        }
    }
    return 0;
}

static inline s32 checkMode(void) {
    if (gmGetAirRideMode() == 0) {
        if (gmGetRule() == 0) {
            if (anyHuman()) {
                return 1;
            }
        } else if (gmGetRaceTimeLeft() <= 0) {
            return 1;
        }
    }
    return 0;
}

BOOL AirRide_CheckSkySwallowObjective(s32 id) {
    s32 i;
    if (checkMode() && stGetGroundId(gmGetCurrentStageKind()) == 7) {
        for (i = 0; i < 5; i++) {
            if (plGetPKind(i) == 0 && gmGetRaceRank(i) == 0 && plGetSwallowNumRace(i) >= 20) {
                return 1;
            }
        }
    }
    return 0;
}

BOOL AirRide_CheckCheckSpinPanelObjective(s32 id) {
    s32 i;
    if (checkMode() && stGetGroundId(gmGetCurrentStageKind()) == 3) {
        for (i = 0; i < 5; i++) {
            if (plGetPKind(i) == 0 && gmGetRaceRank(i) == 0 && plGetSpinPanelNum(i) >= 7) {
                return 1;
            }
        }
    }
    return 0;
}

BOOL AirRide_CheckCheckYakuBreakObjective(s32 id) {
    s32 i;
    if (checkMode() && stGetGroundId(gmGetCurrentStageKind()) == 3) {
        for (i = 0; i < 5; i++) {
            if (plGetPKind(i) == 0 && gmGetRaceRank(i) == 0 && plGetYakuBreakNumTotal(i) >= 2) {
                return 1;
            }
        }
    }
    return 0;
}

BOOL AirRide_CheckCheckSwallowObjective(s32 id) {
    s32 i;
    if (checkMode() && stGetGroundId(gmGetCurrentStageKind()) == 3) {
        for (i = 0; i < 5; i++) {
            if (plGetPKind(i) == 0 && gmGetRaceRank(i) == 0 && plGetSwallowNumRace(i) >= 20) {
                return 1;
            }
        }
    }
    return 0;
}

BOOL AirRide_CheckIceYakuBreakObjective(s32 id) {
    s32 i;
    if (checkMode() && stGetGroundId(gmGetCurrentStageKind()) == 8) {
        for (i = 0; i < 5; i++) {
            if (plGetPKind(i) == 0 && gmGetRaceRank(i) == 0 && plGetYakuBreakNumKind(i, 0x20) >= 20) {
                return 1;
            }
        }
    }
    return 0;
}

BOOL AirRide_CheckDesertCoralObjective(s32 id) {
    s32 i;
    if (checkMode() && stGetGroundId(gmGetCurrentStageKind()) == 2) {
        for (i = 0; i < 5; i++) {
            if (plGetPKind(i) == 0 && gmGetRaceRank(i) == 0 && plCheckAllCoralBroken(i) != 0) {
                return 1;
            }
        }
    }
    return 0;
}

BOOL AirRide_CheckDesertDownforceObjective(s32 id) {
    s32 i;
    if (checkMode() && stGetGroundId(gmGetCurrentStageKind()) == 2) {
        for (i = 0; i < 5; i++) {
            if (plGetPKind(i) == 0 && gmGetRaceRank(i) == 0 && plGetDownforceZoneNum(i) == 3) {
                return 1;
            }
        }
    }
    return 0;
}

BOOL AirRide_CheckDesertInvisibleBallObjective(s32 id) {
    s32 i;
    if (checkMode() && stGetGroundId(gmGetCurrentStageKind()) == 2) {
        for (i = 0; i < 5; i++) {
            if (plGetPKind(i) == 0 && gmGetRaceRank(i) == 0 && plGetInvisibleBallNumRace(i) == 3) {
                return 1;
            }
        }
    }
    return 0;
}

BOOL AirRide_CheckMachineCannonObjective(s32 id) {
    s32 i;
    if (stGetGroundId(gmGetCurrentStageKind()) == 5) {
        for (i = 0; i < 5; i++) {
            if (plGetPKind(i) == 0 && plGetMaxCannonNum(i) >= 3) {
                return 1;
            }
        }
    }
    return 0;
}

BOOL AirRide_CheckMachineNoWallStuckObjective(s32 id) {
    s32 i;
    if (checkMode() && stGetGroundId(gmGetCurrentStageKind()) == 5) {
        for (i = 0; i < 5; i++) {
            if (plGetPKind(i) == 0 && gmGetRaceRank(i) == 0 && plGetGotWallStuck(i) == 0) {
                return 1;
            }
        }
    }
    return 0;
}

BOOL AirRide_CheckHeatAllRailsObjective(s32 id) {
    s32 i;
    if (checkMode() && stGetGroundId(gmGetCurrentStageKind()) == 1) {
        for (i = 0; i < 5; i++) {
            if (plGetPKind(i) == 0 && gmGetRaceRank(i) == 0 && plCheckAllRails(i) != 0) {
                return 1;
            }
        }
    }
    return 0;
}

BOOL AirRide_CheckHeatDragonObjective(s32 id) {
    s32 i;
    if (stGetGroundId(gmGetCurrentStageKind()) == 1) {
        for (i = 0; i < 5; i++) {
            if (plGetPKind(i) == 0 && plGetDragonBumped(i) != 0) {
                return 1;
            }
        }
    }
    return 0;
}

BOOL AirRide_CheckHeatAllLiftsObjective(s32 id) {
    s32 i;
    if (checkMode() && stGetGroundId(gmGetCurrentStageKind()) == 1) {
        for (i = 0; i < 5; i++) {
            if (plGetPKind(i) == 0 && gmGetRaceRank(i) == 0 && plCheckAllLifts(i) != 0) {
                return 1;
            }
        }
    }
    return 0;
}

BOOL AirRide_CheckValleyAllRailsObjective(s32 id) {
    s32 result = 1;
    s32 k;
    s32 i;
    s32 j;
    u8* p;
    if (stGetGroundId(gmGetCurrentStageKind()) == 4) {
        p = grGetValley2RailBits();
        for (i = 0; i < 13; p++, i++) {
            if (*p != 0) {
                for (j = 0; j < 8; j++) {
                    if (*p & (1 << j)) {
                        for (k = 0; k < 5; k++) {
                            if (plGetPKind(k) == 0 && plGetRailBit(k, i * 8 + j) != 0) {
                                break;
                            }
                        }
                        if (k == 5) {
                            result = 0;
                        }
                    }
                }
            }
        }
    } else {
        result = 0;
    }
    return result;
}

BOOL AirRide_CheckValleyCopyWheelObjective(s32 id) {
    s32 i;
    if (stGetGroundId(gmGetCurrentStageKind()) == 4) {
        for (i = 0; i < 5; i++) {
            if (plGetPKind(i) == 0 && plGetCopyWheelZoneNum(i) != 0) {
                return 1;
            }
        }
    }
    return 0;
}

void AirRide_CheckRaceTimeObjectives(s32 arg) {
    s32 thr[2];
    s32 ids[2];
    s32 i;
    s32 val = gmGetRaceTime(arg);
    s32 kind = stGetGroundId(gmGetCurrentStageKind());
    if (stGetCurrentLapNum() != gmGetLaps()) {
        return;
    }
    switch (kind) {
    case 0:
        ids[0] = 0x23;
        thr[0] = 0xEC4;
        ids[1] = 0x19;
        thr[1] = 0x12C0;
        break;
    case 4:
        ids[0] = 0x24;
        thr[0] = 0x1B30;
        ids[1] = 0x1A;
        thr[1] = 0x20D0;
        break;
    case 2:
        ids[0] = 0x25;
        thr[0] = 0x189C;
        ids[1] = 0x1B;
        thr[1] = 0x1D4C;
        break;
    case 8:
        ids[0] = 0x26;
        thr[0] = 0x1B30;
        ids[1] = 0x1D;
        thr[1] = 0x20D0;
        break;
    case 1:
        ids[0] = 0x27;
        thr[0] = 0x1C5C;
        ids[1] = 0xD;
        thr[1] = 0x20D0;
        break;
    case 7:
        ids[0] = 0x28;
        thr[0] = 0x1B30;
        ids[1] = 0x11;
        thr[1] = 0x2058;
        break;
    case 5:
        ids[0] = 0x29;
        thr[0] = 0x1950;
        ids[1] = 0x12;
        thr[1] = 0x1E78;
        break;
    case 3:
        ids[0] = 0x2A;
        thr[0] = 0x2580;
        ids[1] = 0x13;
        thr[1] = 0x2B5C;
        break;
    }
    for (i = 0; i < 2; i++) {
        if (val != 0 && thr[i] != 0 && val <= thr[i]) {
            if (!(ClearChecker_GetClearKindFlags(0, ids[i]) & 5)) {
                ClearChecker_SetNewUnlock(0, ids[i]);
            }
        }
    }
}

void AirRide_CheckTimeLimitDistanceObjectives(void) {
    s32 target = 0;
    s32 kind = stGetGroundId(gmGetCurrentStageKind());
    s32 id;
    s32 cnt = gmGetTimeLimit() * 0x3C;
    f32 thr;
    s32 i;

    switch (kind) {
    case 0:
        thr = 4500.0f;
        id = 0x14;
        target = 0x1C20;
        break;
    case 4:
        thr = 6000.0f;
        id = 0x15;
        target = 0x1C20;
        break;
    case 2:
        thr = 4000.0f;
        id = 0x16;
        target = 0x1C20;
        break;
    case 8:
        thr = 5300.0f;
        id = 0x17;
        target = 0x1C20;
        break;
    case 1:
        thr = 4800.0f;
        id = 0x0C;
        target = 0x1C20;
        break;
    case 7:
        thr = 5500.0f;
        id = 0x22;
        target = 0x1C20;
        break;
    case 5:
        thr = 4500.0f;
        id = 0x21;
        target = 0x1C20;
        break;
    case 3:
        thr = 5500.0f;
        id = 0x0B;
        target = 0x1C20;
        break;
    default:
        break;
    }
    for (i = 0; i < 5; i++) {
        if (plGetPKind(i) == 0) {
            f32 ratio = gmGetRaceDist(i) / 0.304788f;
            if (cnt != 0 && target != 0 && cnt == target && ratio >= thr) {
                if (!(ClearChecker_GetClearKindFlags(0, id) & 5)) {
                    ClearChecker_SetNewUnlock(0, id);
                }
            }
        }
    }
}

void AirRide_CheckTimeAttackObjectives(s32 arg) {
    u32 thr[3];
    s32 ids[3];
    s32 i;
    s32 val = gmGetRaceTime(arg);
    s32 kind = stGetGroundId(gmGetCurrentStageKind());
    s8 c;
    thr[0] = thr[1] = thr[2] = 0;
    c = plGetVcKind(arg);
    switch (kind) {
    case 0:
        ids[0] = 0x2b;
        ids[1] = 0x2c;
        ids[2] = 0x5d;
        thr[0] = 0x10e0;
        thr[1] = 0xe10;
        if (c == 6) {
            thr[2] = 0xf3c;
        }
        break;
    case 4:
        ids[0] = 0x2d;
        ids[1] = 0x2e;
        ids[2] = 0x69;
        thr[0] = 0x2ee0;
        thr[1] = 0x2940;
        if (c == 13) {
            thr[2] = 0x29b8;
        }
        break;
    case 2:
        ids[0] = 0x2f;
        ids[1] = 0x30;
        ids[2] = 0x6c;
        thr[0] = 0x2c88;
        thr[1] = 0x2580;
        if (c == 9) {
            thr[2] = 0x2580;
        }
        break;
    case 8:
        ids[0] = 0x31;
        ids[1] = 0x32;
        ids[2] = 0x71;
        thr[0] = 0x2d78;
        thr[1] = 0x27d8;
        if (c == 12) {
            thr[2] = 0x2c88;
        }
        break;
    case 1:
        ids[0] = 0x33;
        ids[1] = 0x34;
        ids[2] = 0x73;
        thr[0] = 0x2ee0;
        thr[1] = 0x2b20;
        if (c == 3) {
            thr[2] = 0x2db4;
        }
        break;
    case 7:
        ids[0] = 0x35;
        ids[1] = 0x36;
        ids[2] = 0x75;
        thr[0] = 0x2c88;
        thr[1] = 0x2904;
        if (c == 10) {
            thr[2] = 0x2a30;
        }
        break;
    case 5:
        ids[0] = 0x37;
        ids[1] = 0x38;
        ids[2] = 0x76;
        thr[0] = 0x2c88;
        thr[1] = 0x2760;
        if (c == 22) {
            thr[2] = 0x27d8;
        }
        break;
    case 3:
        ids[0] = 0x39;
        ids[1] = 0x3a;
        ids[2] = 0x77;
        thr[0] = 0x3f48;
        thr[1] = 0x3840;
        if ((s8)c == 0) {
            thr[2] = 0x3714;
        }
        break;
    }
    if (val != 0) {
        for (i = 0; i < 3; i++) {
            if (thr[i] != 0 && (u32)val <= thr[i]) {
                if (!(ClearChecker_GetClearKindFlags(0, ids[i]) & 5)) {
                    ClearChecker_SetNewUnlock(0, ids[i]);
                }
            }
        }
    }
}

void AirRide_CheckFreeRunLapObjectives(s32 arg) {
    s32 thr[3];
    s32 ids[3];
    s32 i;
    s32 val = gmGetRaceBestLap(arg);
    s32 kind = stGetGroundId(gmGetCurrentStageKind());
    s8 c;
    thr[0] = thr[1] = thr[2] = 0;
    c = plGetVcKind(arg);
    switch (kind) {
    case 0:
        ids[0] = 0x3b;
        ids[1] = 0x3c;
        ids[2] = 0x3d;
        thr[0] = 0x5a0;
        thr[1] = 0x4ec;
        if (c == 9) {
            thr[2] = 0x564;
        }
        break;
    case 4:
        ids[0] = 0x3e;
        ids[1] = 0x3f;
        ids[2] = 0x40;
        thr[0] = 0x1068;
        thr[1] = 0xd5c;
        if (c == 6) {
            thr[2] = 0xe88;
        }
        break;
    case 2:
        ids[0] = 0x41;
        ids[1] = 0x42;
        ids[2] = 0x43;
        thr[0] = 0xf3c;
        thr[1] = 0xc6c;
        if (c == 5) {
            thr[2] = 0xf3c;
        }
        break;
    case 8:
        ids[0] = 0x44;
        ids[1] = 0x45;
        ids[2] = 0x46;
        thr[0] = 0x1068;
        thr[1] = 0xd98;
        if (c == 7) {
            thr[2] = 0x1068;
        }
        break;
    case 1:
        ids[0] = 0x47;
        ids[1] = 0x48;
        ids[2] = 0x49;
        thr[0] = 0x1068;
        thr[1] = 0xe4c;
        if (c == 12) {
            thr[2] = 0xe88;
        }
        break;
    case 7:
        ids[0] = 0x4a;
        ids[1] = 0x4b;
        ids[2] = 0x4c;
        thr[0] = 0xfb4;
        thr[1] = 0xd98;
        if (c == 2) {
            thr[2] = 0xd98;
        }
        break;
    case 5:
        ids[0] = 0x4d;
        ids[1] = 0x4e;
        ids[2] = 0x4f;
        thr[0] = 0xf3c;
        thr[1] = 0xd20;
        if (c == 11) {
            thr[2] = 0xd5c;
        }
        break;
    case 3:
        ids[0] = 0x50;
        ids[1] = 0x51;
        ids[2] = 0x52;
        thr[0] = 0x1644;
        thr[1] = 0x12c0;
        if (c == 10) {
            thr[2] = 0x13ec;
        }
        break;
    }
    if (val != 0) {
        for (i = 0; i < 3; i++) {
            if (thr[i] != 0 && val <= thr[i]) {
                if (!(ClearChecker_GetClearKindFlags(0, ids[i]) & 5)) {
                    ClearChecker_SetNewUnlock(0, ids[i]);
                }
            }
        }
    }
}
