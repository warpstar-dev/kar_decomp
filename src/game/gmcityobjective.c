#include "types.h"
#include "game/plclearchecker.h"
#include "game/lbnet.h"
#include "game/gmclearchecker.h"
#include "game/gmglobal.h"
#include "game/greventgenerator.h"
#include "game/plclearcheckerlib.h"

/*
 * Recovered from the matching decompilation at
 * refs/kar_wj (identical DOL SHA), file
 * src/kar/gm/gmclearchecker_8004db74.c, function
 * kar_gmclearchecker__near_8004db74 (that project's Object(Matching)).
 */

/* The plclearcheckerlib.c counters come from its header. plGetItemCollectNum/plGetItemCollectTotal are s32 there; this
 * caller compares their sums unsigned, as kar_wj's u32 prototypes did. plGetDamagedRivalNum returns
 * plCountDamagedRivals's s32 count; this caller compares it unsigned. */

inline u16 CLAMP_16(u32 i) { return i > 0xffff ? 0xffff : (u16) i; }

inline u8 CLAMP_8(u32 i) { return i > 0xff ? 0xff : (u8) i; }

void CityTrial_CheckForNewUnlocks(void)
{
    u32 r20;
    u32 r21;
    int r22;
    int r23;
    u32 r24;
    int i;
    GmClearChecker2 *r26;
    int r31;
    u32 r30;
    u32 r29;
    u32 r28;
    u32 r27;

    f32 f1;
    int sVar;

    r26 = gmGetClearcheckerCityP();
    r31 = 0;
    r22 = 0;
    r23 = 0;
    r24 = 0;
    r30 = 0;
    r29 = 0;
    r28 = 0;
    r27 = 0;
    r20 = 0;
    r21 = 0;

    if ((s32)lbNetIsLinked() != 0) {
        return;
    }

    for (i = 0; i < 5; i++) {
        if (plGetPKind(i) == 0) {
            f1 = r26->distance_total + plGetTotalDistance(i);
            r26->distance_total = f1 > 87500000.0f ? 87500000.0f : f1;

            r26->glide_patch_total = CLAMP_8(r26->glide_patch_total + plGetItemCollectNum(i, 0xd));

            r26->item_total = CLAMP_16(r26->item_total + plGetItemCollectTotal(i));

            r26->box_total = CLAMP_16(r26->box_total + plGetBoxCollectTotal(i));

            r26->sensor_bomb_ko_total = CLAMP_8(r26->sensor_bomb_ko_total + plGetSensorBombKONum(i));

            r26->gold_spike_ko_total = CLAMP_8(r26->gold_spike_ko_total + plGetGoldSpikeKONum(i));

            r26->firework_ko_total = CLAMP_8(r26->firework_ko_total + plGetFireworkKONum(i));

            r26->pillar_break_total = CLAMP_8(r26->pillar_break_total + plGetYakuBreakNumKind(i, 0x28));

            r26->star_pole_break_total = CLAMP_8(r26->star_pole_break_total + plGetYakuBreakNumKind(i, 0x1d));

            r26->lift_total = CLAMP_8(r26->lift_total + plGetLiftNum(i));

            r26->cpu_ko_total = CLAMP_8(r26->cpu_ko_total + plGetCPUKONum(i));

            r26->waterwheel_total = CLAMP_8(r26->waterwheel_total + plGetWaterwheelNum(i));

            r27 += plGetPlainsHoleNum(i);
            if ((u32)plGetItemCollectTotal(i) >= 0x32) {
                ClearChecker_SetNewUnlock(2, 0x4f);
            }
            if (plGetDynaBladeDamaged(i) != 0) {
                ClearChecker_SetNewUnlock(2, 0x30);
            }
            if (plGetDynaBladeTrampled(i) != 0) {
                ClearChecker_SetNewUnlock(2, 0x31);
            }
            if (plGetTacItemNum(i) >= 8) {
                ClearChecker_SetNewUnlock(2, 0x34);
            }
            if (plGetUsedRecoveryZone(i) != 0) {
                ClearChecker_SetNewUnlock(2, 0x36);
            }
            if (plGetYakuBreakNumKind(i, 0x1d) != 0) {
                ClearChecker_SetNewUnlock(2, 0x3a);
            }
            if (plGetYakuBreakNumKind(i, 0x20) != 0) {
                ClearChecker_SetNewUnlock(2, 0x3f);
            }
            if (plGetSkyGarden(i) != 0) {
                ClearChecker_SetNewUnlock(2, 0x3e);
            }
            if (plGetCastleChamber(i) != 0) {
                ClearChecker_SetNewUnlock(2, 0x38);
            }
            if (plGetCraterRail(i) != 0) {
                ClearChecker_SetNewUnlock(2, 0x42);
            }
            if (plGetFastestPillarBreakTime(i) >= 0 && plGetFastestPillarBreakTime(i) <= 0x960) {
                ClearChecker_SetNewUnlock(2, 0x33);
            }
            if (plGetSkyRingNum(i) >= 5) {
                ClearChecker_SetNewUnlock(2, 0x39);
            }
            if (plGetWheelCopyBomb(i) != 0) {
                ClearChecker_SetNewUnlock(2, 0x46);
            }
            if (plGetWheelCopySleep(i) != 0) {
                ClearChecker_SetNewUnlock(2, 0x47);
            }
            if (plGetEarlyItemNum(i) >= 0xa) {
                ClearChecker_SetNewUnlock(2, 0x48);
            }
            if (plGetEarlyRivalHit(i) != 0) {
                ClearChecker_SetNewUnlock(2, 0x49);
            }
            if ((u32)plGetDamagedRivalNum(i) >= 3) {
                ClearChecker_SetNewUnlock(2, 0x4e);
            }

            sVar = plGetAllWalkingFrames(i);
            if (sVar != -1 && sVar <= 0x3c) {
                ClearChecker_SetNewUnlock(2, 0x4a);
            }

            if ((u32)plGetItemCollectNum(i, 3) >= 10) {
                ClearChecker_SetNewUnlock(2, 0x50);
            }
            if ((u32)plGetItemCollectNum(i, 5) >= 10) {
                ClearChecker_SetNewUnlock(2, 0x52);
            }
            if ((u32)plGetItemCollectNum(i, 0xb) >= 10) {
                ClearChecker_SetNewUnlock(2, 0x54);
            }
            if ((u32)plGetItemCollectNum(i, 0xf) >= 10) {
                ClearChecker_SetNewUnlock(2, 0x56);
            }
            if ((u32)plGetItemCollectNum(i, 0x11) >= 10) {
                ClearChecker_SetNewUnlock(2, 0x58);
            }
            if ((u32)plGetItemCollectNum(i, 9) >= 10) {
                ClearChecker_SetNewUnlock(2, 0x5a);
            }
            if ((u32)plGetItemCollectNum(i, 0xd) >= 10) {
                ClearChecker_SetNewUnlock(2, 0x5c);
            }
            if ((u32)plGetItemCollectNum(i, 0x27) >= 2) {
                ClearChecker_SetNewUnlock(2, 0x61);
            }
            if ((u32)plGetItemCollectNum(i, 0x28) >= 3) {
                ClearChecker_SetNewUnlock(2, 0x62);
            }
            if ((u32)plGetItemCollectNum(i, 0x30) >= 3) {
                ClearChecker_SetNewUnlock(2, 0x6b);
            }
            if ((u32)plGetItemCollectNum(i, 0x31) >= 3) {
                ClearChecker_SetNewUnlock(2, 0x6c);
            }
        }
        if (plGetPKind(i) != 4) {
            r31++;
            if (plGetTimeUpWalking(i) != 0) {
                r22++;
            }
            if (plGetTimeUpRail(i) != 0) {
                r23++;
            }
            r24 += plGetYakuBreakNumKind(i, 0x26);
            r30 += plGetYakuBreakNumKind(i, 0x22);
            r29 += plGetYakuBreakNumKind(i, 0x23);
            r28 += plGetYakuBreakNumKind(i, 0x25);
            if (plGetHydraAssembled(i) != 0) {
                r20 = 1;
            }
            if (plGetDragoonAssembled(i) != 0) {
                r21 = 1;
            }
        }
    }
    if ((11.428572f * r26->distance_total) / 160934.40625f >=
        60.0f) {
        ClearChecker_SetNewUnlock(2, 0);
    }
    if ((11.428572f * r26->distance_total) / 160934.40625f >=
        200.0f) {
        ClearChecker_SetNewUnlock(2, 1);
    }
    if (r26->glide_patch_total >= 0x1e) {
        ClearChecker_SetNewUnlock(2, 0x5d);
    }
    if (r26->item_total >= 100) {
        ClearChecker_SetNewUnlock(2, 2);
    }
    if (r26->item_total >= 500) {
        ClearChecker_SetNewUnlock(2, 3);
    }
    if (r26->item_total >= 1000) {
        ClearChecker_SetNewUnlock(2, 4);
    }
    if (r26->item_total >= 3000) {
        ClearChecker_SetNewUnlock(2, 5);
    }
    if (r26->box_total >= 500) {
        ClearChecker_SetNewUnlock(2, 7);
    }
    if (r26->box_total >= 1000) {
        ClearChecker_SetNewUnlock(2, 8);
    }
    if (r26->sensor_bomb_ko_total >= 3) {
        ClearChecker_SetNewUnlock(2, 0x5e);
    }
    if (r26->gold_spike_ko_total >= 3) {
        ClearChecker_SetNewUnlock(2, 0x5f);
    }
    if (r26->firework_ko_total >= 10) {
        ClearChecker_SetNewUnlock(2, 0x60);
    }
    if (r26->pillar_break_total >= 5) {
        ClearChecker_SetNewUnlock(2, 0x32);
    }
    if (r26->star_pole_break_total >= 10) {
        ClearChecker_SetNewUnlock(2, 0x3b);
    }
    if (r26->lift_total >= 10) {
        ClearChecker_SetNewUnlock(2, 0x43);
    }
    if (r26->waterwheel_total >= 10) {
        ClearChecker_SetNewUnlock(2, 0x3d);
    }
    if (r26->cpu_ko_total >= 5) {
        ClearChecker_SetNewUnlock(2, 0x4d);
    }

    r26->meteor_total = CLAMP_8(r26->meteor_total + CityEvent_GetKindUseCount(2));

    if (r26->meteor_total >= 3) {
        ClearChecker_SetNewUnlock(2, 0x35);
    }

    if (r31 == r22) {
        ClearChecker_SetNewUnlock(2, 0x4b);
    }
    if (r31 == r23) {
        ClearChecker_SetNewUnlock(2, 0x4c);
    }
    if (r24 >= 0x1e) {
        ClearChecker_SetNewUnlock(2, 0x44);
    }
    if (r30 >= 0x35) {
        ClearChecker_SetNewUnlock(2, 0x45);
    }
    if (r29 >= 0x29) {
        ClearChecker_SetNewUnlock(2, 0x41);
    }
    if (r28 >= 3) {
        ClearChecker_SetNewUnlock(2, 0x3c);
    }
    if (r27 >= 3) {
        ClearChecker_SetNewUnlock(2, 0x40);
    }
    if (r20 != 0 && r21 != 0) {
        ClearChecker_SetNewUnlock(2, 0x77);
    }

    for (i = 0; i < 5; i++) {
        if (plGetPKind(i) == 0) {
            if (plGetKOMachinePairBit(i, 0) != 0) {
                ClearChecker_SetNewUnlock(2, 0x6f);
            }
            if (plGetKOMachinePairBit(i, 1) != 0) {
                ClearChecker_SetNewUnlock(2, 0x70);
            }
            if (plGetKOMachinePairBit(i, 2) != 0) {
                ClearChecker_SetNewUnlock(2, 0x71);
            }
            if (plGetKOMachinePairBit(i, 3) != 0) {
                ClearChecker_SetNewUnlock(2, 0x72);
            }
            if (plGetKOMachinePairBit(i, 4) != 0) {
                ClearChecker_SetNewUnlock(2, 0x73);
            }
            if (plGetKOMachinePairBit(i, 5) != 0) {
                ClearChecker_SetNewUnlock(2, 0x74);
            }
            if (plGetKOMachinePairBit(i, 6) != 0) {
                ClearChecker_SetNewUnlock(2, 0x75);
            }
            if (plGetKOMachinePairBit(i, 7) != 0) {
                ClearChecker_SetNewUnlock(2, 0x76);
            }
        }
    }
}

void fn_8004E5B8(void) {
    if ((s32)lbNetIsLinked() == 0) {
        return;
    }
}

void CityTrial_AddMoveTimeTotal(void) {
    s32 i;
    s32 sum;
    GmClearChecker2* p;

    p = gmGetClearcheckerCityP();
    sum = 0;
    if ((s32)lbNetIsLinked() == 0) {
        for (i = 0; i < 5; i++) {
            if (plGetPKind(i) == 0) {
                sum += plGetTotalTimeSpentMoving(i);
            }
        }
        p->move_time_total += sum;
    }
}

void CityTrial_CheckFreeRunObjectives(void) {
    s32 i;
    s32 sum;
    GmClearChecker2* p;
    u32 total;

    p = gmGetClearcheckerCityP();
    sum = 0;
    if ((s32)lbNetIsLinked() == 0) {
        for (i = 0; i < 5; i++) {
            if (plGetPKind(i) == 0) {
                if (plGetGetOnMachineNum(i) >= 10) {
                    ClearChecker_SetNewUnlock(2, 6);
                }
                sum += plGetTotalTimeSpentMoving(i);
            }
        }
        total = sum += p->move_time_total;
        if (total >= 36000) {
            ClearChecker_SetNewUnlock(2, 9);
        }
        if (total >= 108000) {
            ClearChecker_SetNewUnlock(2, 10);
        }
        if (total >= 432000) {
            ClearChecker_SetNewUnlock(2, 11);
        }
    }
}

s32 CityTrial_CheckStadiumUnlockObjectives(void) {
    s32 i;
    s32 count;
    s32 ret;

    gmGetClearcheckerCityP();
    ret = 0;
    for (i = 0, count = 0; i < 24; i++) {
        count += gmIsStadiumAvailable(i) != 0;
    }
    if (count >= 10) {
        ClearChecker_SetNewUnlock(2, 12);
        if (!(ClearChecker_GetClearKindFlags(2, 12) & 4)) {
            ret = 1;
        }
    }
    if (count >= 20) {
        ClearChecker_SetNewUnlock(2, 13);
        if (!(ClearChecker_GetClearKindFlags(2, 13) & 4)) {
            ret++;
        }
    }
    return ret;
}

void fn_CityTrial_CheckFlightObjectives(void) {
  GmGlobal *r30;
  GmClearChecker2 *r31;
  GmRaceState *r29;
  s32 i;

  r30 = gmGetGlobalP();
  r29 = &r30->race;
  r31 = gmGetClearcheckerCityP();

  for (i = 0; i < 5; i++) {
    if (plGetPKind(i) == 0) {
      switch (r30->options.rule) {
      case 11:
        if (r29->goal[i] != 0) {
          if (r29->dist[i] / 0.304788f >= 500.0f) {
            ClearChecker_SetNewUnlock(2, 0x16);
          }
          if (r29->dist[i] / 0.304788f >= 1000.0f) {
            ClearChecker_SetNewUnlock(2, 0x17);
          }
          if (plGetMaxTimeSpentAirborne(i) >= 600) {
            ClearChecker_SetNewUnlock(2, 0x18);
          }
        }
        break;
      case 9:
        if (r29->goal[i] != 0) {
          r31->target_flight_score_total = CLAMP_16(r31->target_flight_score_total + r29->score[i]);
          if (plGetMaxTimeSpentAirborne(i) >= 900) {
            ClearChecker_SetNewUnlock(2, 0x1c);
          }
        }
        break;
      }
    }
  }

  switch (r30->options.rule) {
  case 9:
    if (r31->target_flight_score_total >= 1500) {
      ClearChecker_SetNewUnlock(2, 0x1e);
    }
  }
}

void CityTrial_CheckStadiumObjectives(void) {
    GmClearChecker2* cc;
    GmGlobal* g;
    GmRaceState* race;
    s32 i;
    u32 sum;
    u32 t;

    g = gmGetGlobalP();
    race = &g->race;
    cc = gmGetClearcheckerCityP();
    sum = 0;
    if ((s32)lbNetIsLinked() != 0) {
        return;
    }
    CityTrial_CheckStadiumUnlockObjectives();
    for (i = 0; i < 5; i++) {
        if (plGetPKind(i) == 0) {
            switch (g->options.rule) {
            case 7:
                switch (g->stadium.kind) {
                case 0:
                    if (race->goal[i] != 0) {
                        if (race->time[i] <= 1440) {
                            ClearChecker_SetNewUnlock(2, 0xE);
                        }
                        if (race->time[i] <= 1200) {
                            ClearChecker_SetNewUnlock(2, 0xF);
                        }
                        if (plGetIsBike(i) == 0 && plGetMachineKind(i) == 0 && race->time[i] <= 1560) {
                            ClearChecker_SetNewUnlock(2, 0x63);
                        }
                        if (plGetIsBike(i) == 0 && plGetMachineKind(i) == 7 && race->time[i] <= 1020) {
                            ClearChecker_SetNewUnlock(2, 0x64);
                        }
                    }
                    break;
                case 1:
                    if (race->goal[i] != 0) {
                        if (race->time[i] <= 1440) {
                            ClearChecker_SetNewUnlock(2, 0x10);
                        }
                        if (race->time[i] <= 1200) {
                            ClearChecker_SetNewUnlock(2, 0x11);
                        }
                        if (plGetIsBike(i) == 0 && plGetMachineKind(i) == 9 && race->time[i] <= 1620) {
                            ClearChecker_SetNewUnlock(2, 0x65);
                        }
                        if (plGetIsBike(i) == 0 && plGetMachineKind(i) == 2 && race->time[i] <= 1740) {
                            ClearChecker_SetNewUnlock(2, 0x66);
                        }
                    }
                    break;
                case 2:
                    if (race->goal[i] != 0) {
                        if (race->time[i] <= 2100) {
                            ClearChecker_SetNewUnlock(2, 0x12);
                        }
                        if (race->time[i] <= 1620) {
                            ClearChecker_SetNewUnlock(2, 0x13);
                        }
                        if (plGetIsBike(i) == 0 && plGetMachineKind(i) == 11 && race->time[i] <= 1680) {
                            ClearChecker_SetNewUnlock(2, 0x67);
                        }
                        if (plGetIsBike(i) == 1 && plGetMachineKind(i) == 2 && race->time[i] <= 1860) {
                            ClearChecker_SetNewUnlock(2, 0x68);
                        }
                    }
                    break;
                case 3:
                    if (race->goal[i] != 0) {
                        if (race->time[i] <= 1440) {
                            ClearChecker_SetNewUnlock(2, 0x14);
                        }
                        if (race->time[i] <= 1140) {
                            ClearChecker_SetNewUnlock(2, 0x15);
                        }
                        if (plGetIsBike(i) == 0 && plGetMachineKind(i) == 12 && race->time[i] <= 1980) {
                            ClearChecker_SetNewUnlock(2, 0x69);
                        }
                        if (plGetIsBike(i) == 1 && plGetMachineKind(i) == 3 && race->time[i] <= 1440) {
                            ClearChecker_SetNewUnlock(2, 0x6A);
                        }
                    }
                    break;
                }
                break;
            case 9:
                if (race->goal[i] != 0) {
                    if (race->score[i] >= 150) {
                        ClearChecker_SetNewUnlock(2, 0x19);
                    }
                    if (race->score[i] >= 200) {
                        ClearChecker_SetNewUnlock(2, 0x1B);
                    }
                    if (race->score[i] == 90) {
                        ClearChecker_SetNewUnlock(2, 0x1A);
                    }
                }
                break;
            case 8:
                if (race->goal[i] != 0) {
                    if (race->dist[i] / 0.304788f >= 330.0f) {
                        ClearChecker_SetNewUnlock(2, 0x1F);
                    }
                    if (race->dist[i] / 0.304788f >= 660.0f) {
                        ClearChecker_SetNewUnlock(2, 0x20);
                    }
                    if (race->dist[i] / 0.304788f >= 1300.0f) {
                        ClearChecker_SetNewUnlock(2, 0x21);
                    }
                    if (plGetMaxTimeSpentAirborne(i) >= 1800) {
                        ClearChecker_SetNewUnlock(2, 0x22);
                    }
                }
                break;
            case 14:
                t = cc->derby_score_total + race->score[i];
                cc->derby_score_total = t > 0xFFFF ? 0xFFFF : (u16)t;
                break;
            case 13:
                t = cc->melee_score_total + race->score[i];
                cc->melee_score_total = t > 0xFFFF ? 0xFFFF : (u16)t;
                break;
            case 18:
                t = plGetBossKOTime(i);
                if (t != 0 && t <= 3600) {
                    ClearChecker_SetNewUnlock(2, 0x2F);
                }
                break;
            }
        }
        if (plGetPKind(i) != 4 && g->options.rule == 14 && g->stadium.kind == 9) {
            sum += plGetYakuBreakNumKind(i, 0x17);
        }
    }
    switch (g->options.rule) {
    case 9:
        t = cc->target_flight_plays + 1;
        cc->target_flight_plays = t > 0xFF ? 0xFF : (u8)t;
        if (cc->target_flight_plays >= 15) {
            ClearChecker_SetNewUnlock(2, 0x1D);
        }
        break;
    case 14:
        if (cc->derby_score_total >= 50) {
            ClearChecker_SetNewUnlock(2, 0x29);
        }
        if (cc->derby_score_total >= 150) {
            ClearChecker_SetNewUnlock(2, 0x2A);
        }
        if (sum >= 2) {
            ClearChecker_SetNewUnlock(2, 0x28);
        }
        break;
    case 13:
        if (cc->melee_score_total >= 500) {
            ClearChecker_SetNewUnlock(2, 0x2D);
        }
        if (cc->melee_score_total >= 1500) {
            ClearChecker_SetNewUnlock(2, 0x2E);
        }
        break;
    }
}

void CityTrial_CheckStadiumKOObjectives(void) {
    GmGlobal* g;
    GmRaceState* r;
    s32 i;

    g = gmGetGlobalP();
    r = &g->race;
    if ((s32)lbNetIsLinked() == 0) {
        for (i = 0; i < 5; i++) {
            if (plGetPKind(i) == 0) {
                switch (g->options.rule) {
                case 14:
                    switch (g->stadium.kind) {
                    case 9:
                        if (r->score[i] >= 5) {
                            ClearChecker_SetNewUnlock(2, 0x23);
                        }
                        if (r->score[i] >= 10) {
                            ClearChecker_SetNewUnlock(2, 0x51);
                        }
                        break;
                    case 10:
                        if (r->score[i] >= 5) {
                            ClearChecker_SetNewUnlock(2, 0x24);
                        }
                        if (r->score[i] >= 10) {
                            ClearChecker_SetNewUnlock(2, 0x53);
                        }
                        break;
                    case 11:
                        if (r->score[i] >= 5) {
                            ClearChecker_SetNewUnlock(2, 0x25);
                        }
                        break;
                    case 12:
                        if (r->score[i] >= 5) {
                            ClearChecker_SetNewUnlock(2, 0x26);
                        }
                        if (r->score[i] >= 10) {
                            ClearChecker_SetNewUnlock(2, 0x55);
                        }
                        break;
                    case 13:
                        if (r->score[i] >= 5) {
                            ClearChecker_SetNewUnlock(2, 0x27);
                        }
                        if (r->score[i] >= 10) {
                            ClearChecker_SetNewUnlock(2, 0x57);
                        }
                        break;
                    }
                    break;
                case 13:
                    switch (g->stadium.kind) {
                    case 7:
                        if (r->score[i] >= 50) {
                            ClearChecker_SetNewUnlock(2, 0x2B);
                        }
                        if (r->score[i] >= 75) {
                            ClearChecker_SetNewUnlock(2, 0x59);
                        }
                        break;
                    case 8:
                        if (r->score[i] >= 30) {
                            ClearChecker_SetNewUnlock(2, 0x2C);
                        }
                        if (r->score[i] >= 40) {
                            ClearChecker_SetNewUnlock(2, 0x5B);
                        }
                        break;
                    }
                    break;
                }
            }
        }
    }
}
