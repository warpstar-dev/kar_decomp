#ifndef _KAR_GAME_PLWORK_H_
#define _KAR_GAME_PLWORK_H_

/*
 * per-player slot data, var_plPlayers[] (.bss 0x8055A9F0, 0x2D40 = 5 x 0x90C bytes), read and written by the
 * plclearchecker / plclearcheckerlib accessors (0x8022C054..0x8022D6B4; plGetPKind, plSetColor,
 * plSetIsBike ...).  refs/kar_wj calls the element PlClearCheckerTemplate (plclearchecker.c).  It is a static table, not GObj user data.
 *
 * Two places are read through more than one shape, so they are anonymous unions here:
 *  - 0x908/0x909 flag bits: single bits (rumble / rebirth_req: plGetRumble..plSetRebirthReq, c1: plStartRunAmok.., is_boss: the create functions),
 *    a 3-bit set hydra_bits (plUpdateHydraCollection..plGetHydraCollection), and a u16 bit range dragoon_bits (bits
 *    6..8 of the half-word, plUpdateDragoonCollection..plGetDragoonCollection); plEnterLegendaryAssembly clears the one
 *    of the machine it assembles.
 *  - 0x44..0x8B: two 0x24-byte blocks stats / stats2 (copied whole by plGetAllStats..plSetStatBonus), which the create functions
 *    (plCreateTitlePlayer, plCreateSelectMachine ...) read as six Vec3 (3 per object desc).
 */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/flagbits.h"
#include "game/plstats.h"

struct HSD_GObj;

/*
 * the plclearcheckerlib.c per-player record (PlayerData.state, plclearchecker_GetPlayerState / plGetState).
 * plResetGameStats resets it field by field (up to damaged_rivals through plClearAttackRecords).  Types from the
 * users: the u32 words are compared unsigned (plUpdateTimeSpent / plUpdateState / plRecordLapEnd /
 * plIncrementYakuBreakNumKind / plUpdateWalkAndCannonStats); all_walking_frames is compared signed (== -1 sentinel).
 */
typedef struct PlStateCnt {
    s32 n;      /* the total */
    s32 c[27];  /* per attack kind (HitAtkId byte 3) */
} PlStateCnt; /* Machine_StoreAttacker / plRecordEnemyDefeat count one entry of c[] and n */

typedef struct PlStateHist {
    u8 n : 5; /* entries in copy_history (a 6-deep history, plRecordCopyAbility) */
    u8 a : 1; /* set when the history matches one of the three plCopySequenceTable sequences */
    u8 b : 1;
    u8 c : 1;
} PlStateHist;

typedef struct PlState {
    /* 0x000 */ PlStateCnt attack_use;   /* plRecordAttack counts the player's own attack kinds (HitAtkId byte 3) as
                                          * each action state change enters a new one (rider / machine / weapon state
                                          * changes) */
    /* 0x070 */ PlStateCnt rival_hit;    /* Machine_StoreAttacker: rivals hit, per attack kind (getter plGetRivalHitNum; karchipelago docs:
                                          * rival-hit-by-method, kind 0x10 = Quick Spin) */
    /* 0x0E0 */ PlStateCnt enemy_defeat; /* plRecordEnemyDefeat: enemies defeated, n in all (plGetEnemyDefeatTotal) and per attack kind
                                          * (plGetEnemyDefeatNum) */
    /* 0x150 */ u32 enemy_defeat_max[27]; /* per attack kind (< 27), the most enemies one attack defeated (its record's
                                           * info.enemy_defeat_num; Machine_StoreAttacker / plRecordEnemyDefeat keep the
                                           * maximum) */
    /* 0x1BC */ u8 rival_hit_max[27];     /* per attack kind, the most rivals one attack hit (the bits of its
                                           * info.rivals.mask; the same two writers) */
    /* 0x1D7 */ u8 pad1D7;
    /* 0x1D8 */ s32 attack_use_ext[13];             /* plRecordAttack counts attack kinds 27..39 here (kind - 27) */
    /* 0x20C */ u8 pad20C[4];
    /* 0x210 */ s32 enemy_defeat_kind[72]; /* plRecordEnemyDefeat ++ per Enemy_GetKind (< 72), as swallow_num_kind */
    /* 0x330 */ u8 pushed; /* a *Push state was used (plRecordAttack: HitAtkId push) */
    /* 0x331 */ u8 damaged_rivals; /* one bit per CPU rival on a machine hit by this player (Machine_StoreAttacker sets,
                                    * plCountDamagedRivals counts them; karchipelago docs: the per-rival "damaged this
                                    * game" bitfield) */
    /* 0x332 */ u8 pad332[2];
    /* 0x334 */ s32 copy_num[11];  /* per copy kind, abilities gained (plRecordCopyAbility, called as the rider takes the ability) */
    /* 0x360 */ s32 copy_history[6]; /* the last copy kinds gained, oldest first (11 = none); copy_hist.n entries;
                                     * plRecordCopyAbility tests it against the three plCopySequenceTable sequences */
    /* 0x378 */ PlStateHist copy_hist;
    /* 0x379 */ u8 pad379;
    /* 0x37A */ union {
        u16 h;  /* bit (15 - copy kind), set by plRecordWheelCopy when the Copy Chance wheel
                 * (rdKirby_TakeCopyShuffleAbility) gives that ability */
        struct {
            u8 : 2;
            u8 sleep : 1; /* copy kind 2: plGetWheelCopySleep (City Trial cell 0x47) */
            u8 : 1;
            u8 bomb : 1;  /* copy kind 4: plGetWheelCopyBomb (cell 0x46) */
            u8 : 3;
        } b;
    } wheel_copy;
    /* 0x37C */ s32 get_on_machine_num[26]; /* plIncrementGetOnMachineNum ++ per machine (star id, bike id + 0x13) */
    /* 0x3E4 */ s32 ko_num[26]; /* plGetKONum sums it; plRecordKO ++ for the attacker, per the victim's machine */
    /* 0x44C */ s32 death_num[26]; /* plRecordKO (hoshi Ply_AddDeath) ++ for the victim, per machine */
    /* 0x4B4 */ s32 cpu_ko_num;         /* plRecordKO ++ for the attacker when the victim slot's kind is 1 (PKIND_CPU,
                                      * hoshi PKind); getter plGetCPUKONum */
    /* 0x4B8 */ s32 firework_ko_num;    /* plRecordKO ++ when the KO's attack kind is 0x11; getter plGetFireworkKONum.
                                      * The three cause counters: KAR mod docs (karchipelago checklist-stat-tracking:
                                      * cause 0x11 Firework, 0x12 Sensor Bomb, 0x13 Gold Spike), and the db City Trial
                                      * record menu (dbIndexMenuPrintCityTrialCounters) lists them in rows 6..8 next to
                                      * the records the docs call the Firework / Gold Spike / Sensor Bomb KO totals
                                      * (GmClearChecker2.firework_ko_total / gold_spike_ko_total /
                                      * sensor_bomb_ko_total) */
    /* 0x4BC */ s32 gold_spike_ko_num;  /* ++ for attack kind 0x13; getter plGetGoldSpikeKONum */
    /* 0x4C0 */ s32 sensor_bomb_ko_num; /* ++ for attack kind 0x12; getter plGetSensorBombKONum */
    /* 0x4C4 */ u16 ko_machine_pair_bits; /* plRecordKO sets bit (15 - n) when a KO's victim / attacker machines match
                                        * plKoMachinePairTable[n] (PlKoMachinePair); getter plGetKOMachinePairBit */
    /* 0x4C6 */ u8 pad4C6[2];
    /* 0x4C8 */ s32 item_collect_num[0x45]; /* plIncrementItemCollectNum / plIncrementBoxCollectNum ++ and plDecrementItemCollectNum -- per item kind (hoshi PlayerStats.item_collect_num) */
    /* 0x5DC */ u8 x5DC[8];
    /* 0x5E4 */ u32 total_time_spent_grounded; /* plUpdateTimeSpent ++ while moving on the ground (the moving-time getter adds
                                               * total_time_spent_airborne to it) */
    /* 0x5E8 */ u32 total_time_spent_airborne; /* hoshi PlayerStats; plUpdateTimeSpent ++ while moving in the air */
    /* 0x5EC */ u32 total_time_spent_rail; /* hoshi PlayerStats; plUpdateTimeSpent ++ while moving with the machine's attack id bit rail
                                          * set (the same test as total_distance_rail) */
    /* 0x5F0 */ u32 total_time_spent_wrong_way; /* plUpdateTimeSpent ++ while moving with MachineGObj_IsWrongWay */
    /* 0x5F4 */ u32 max_time_spent_airborne; /* the longest current_time_spent_airborne run */
    /* 0x5F8 */ u32 current_time_spent_airborne; /* ++ in the air, 0 on the ground (plUpdateTimeSpent) */
    /* 0x5FC */ u32 max_time_spent_moving; /* the longest current_time_spent_moving run (plUpdateState) */
    /* 0x600 */ u32 current_time_spent_moving; /* ++ while the speed is nonzero, else 0 */
    /* 0x604 */ u32 early_item_timer; /* frames, seeded from the PlData common table (1200), -1 per frame; item pickups
                                       * count into early_item_num while it runs */
    /* 0x608 */ u32 early_hit_timer;  /* the same, 600 frames; hitting a rival meanwhile sets early_rival_hit */
    /* 0x60C */ f32 total_distance_grounded; /* += |pos_delta| while ground_or_air == 0 (plUpdateState) */
    /* 0x610 */ f32 total_distance_airborne; /* ... in the air */
    /* 0x614 */ f32 total_distance_rail; /* hoshi PlayerStats; plUpdateState += |pos_delta| while the attack id bit rail is set */
    /* 0x618 */ f32 max_speed; /* the largest |move_delta| (plUpdateState) */
    /* 0x61C */ f32 rider_damage_total; /* plRecordRiderDamage (Rider_AddDamage, the rider takes damage off the machine) += each hit's damage */
    /* 0x620 */ f32 rider_damage_max; /* the largest accumulated rider damage (RdWork.damage, capped 9999) seen there */
    /* 0x624 */ f32 x624;
    /* 0x628 */ f32 x628;
    /* 0x62C */ f32 x62C;
    /* 0x630 */ f32 x630;
    /* 0x634 */ f32 x634;
    /* 0x638 */ f32 x638;
    /* 0x63C */ f32 x63C;
    /* 0x640 */ u8 yaku_break_num_kind[20]; /* hoshi PlayerStats.yaku_break_num_kind: one counter per breakable (yakumono)
                                          * kind 0x15..0x28 at [kind - 0x15] (plIncrementYakuBreakNumKind from the
                                          * yakumono break, plGetYakuBreakNumKind) */
    /* 0x654 */ u8 rail_bits[13]; /* one bit per rail ridden: plRecordRail sets bit k when the machine gets on rail k
                                   * (vcStartRailChange); plCheckAllRails tests them against the course's rail table (hoshi rail_bits) */
    /* 0x661 */ u8 lift_bits[0x3F]; /* hoshi PlayerStats; one bit per course gimmick id k: plRecordLift sets bit k (from the
                                    * dash zone / vcCheckSuperJump launch callers); plCheckAllLifts tests them against grGetHeat2LiftBits's table */
    /* 0x6A0 */ s32 swallow_num;      /* plRecordEnemySwallow ++ when Kirby's inhaled enemy is swallowed (rdkirbydraw.c: the
                                    * mouth timer ran out); getter plGetSwallowNum */
    /* 0x6A4 */ s32 swallow_num_rail; /* ... while the machine's attack id bit rail is set (the total_distance_rail test) */
    /* 0x6A8 */ s32 swallow_num_kind[72]; /* ... per Enemy_GetKind (< 0x48); getter plGetSwallowNumKind */
    /* 0x7C8 */ s32 max_nocopy_swallow_streak; /* the longest nocopy_swallow_streak (Air Ride cell 0x10: >= 5 consecutive
                                        * garbage enemies with no copy ability, & 1st); plGetMaxNoCopySwallowStreak */
    /* 0x7CC */ s32 nocopy_swallow_streak; /* plRecordEnemySwallow ++ when the enemy gives no copy ability
                                        * (Enemy_GetCopyKind == -1), else 0 */
    /* 0x7D0 */ s32 swallow_num_race; /* swallow_num counted only until the goal (finished); plGetSwallowNumRace (Air
                                        * Ride cells 0x5F / 0x62 / 0x65: swallow over 20 & 1st) */
    /* 0x7D4 */ s32 sword_swing_num; /* plIncrementSwordSwingNum: plRecordAttack entering attack kind 5 / 6 / 7 before
                                        * the goal; plGetSwordSwingNum (Air Ride cell 0x1C: swing your sword exactly 10
                                        * times) */
    /* 0x7D8 */ s32 tornado_defeat_num; /* plIncrementTornadoDefeatNum: plRecordEnemyDefeat with attack kind 14 before
                                        * the goal; plGetTornadoDefeatNum (Air Ride cell 0x1E: over 15 enemies as
                                        * Tornado Kirby) */
    /* 0x7DC */ s32 sleep_copy_num_race; /* plRecordCopyAbility ++ for copy kind 2 (Sleep) before the goal */
    /* 0x7E0 */ s32 bump_num; /* plIncrementBumpNum: both players when two riders (Rider_CheckRiderBump) or two
                                        * machines (vcCheckMachineBump) bump into each other */
    /* 0x7E4 */ s32 dash_panel_num; /* plIncrementDashPanelNum: the machine ran onto a dash panel
                                        * (vcUpdateDashZone's ground branch: mpGetDashZone, SFX_stg_dashyuka,
                                        * EfKind_Paneleffect); 0 at plResetGameStats, no reader */
    /* 0x7E8 */ s32 dash_zone_num; /* plRecordDashZone: the machine entered a dash zone volume
                                        * (vcUpdateDashZone's mpGetDashGateZone branch; the sky rings among them also
                                        * count sky_ring_num); 0 at plResetGameStats, no reader */
    /* 0x7EC */ s32 sky_ring_num; /* plRecordDashZone: a dash zone whose grIsDashRingZone kind is 1;
                                        * plGetSkyRingNum (City Trial cell 0x39: fly through the rings in the sky 5
                                        * times) */
    /* 0x7F0 */ s32 copy_wheel_zone_num; /* plIncrementCopyWheelZoneNum: vcUpdateZoneContacts enters a zone that gives
                                        * a random ability (Rider_GiveRandomAbility); plGetCopyWheelZoneNum (Air Ride
                                        * cell 0x74: the Copy Chance Wheel on top of the tree) */
    /* 0x7F4 */ s32 spin_panel_num; /* plIncrementSpinPanelNum: vcCheckSpinPanel enters a ground zone
                                        * (vcStartSpin) before the goal; plGetSpinPanelNum (Air Ride cell 0x63,
                                        * Checker Knights: use spin panels 7 times) */
    /* 0x7F8 */ s32 invisible_ball_num; /* plIncrementInvisibleBallNum: a machine triggers a gryakuinvisibleball yaku */
    /* 0x7FC */ s32 invisible_ball_num_race; /* ... before the goal; plGetInvisibleBallNumRace (Air Ride cell 0x6A, Sky Sands:
                                        * open the trapdoor exactly 3 times) */
    /* 0x800 */ s32 yaku_break_num_total; /* hoshi PlayerStats; plIncrementYakuBreakNumTotal ++ when the machine breaks through an env-sphere
                                          * breakable (vcmap.c, break_speed_loss), read by plGetYakuBreakNumTotal */
    /* 0x804 */ s32 early_item_num; /* items (kind > 2) picked up while early_item_timer runs; dropped ones count down */
    /* 0x808 */ s32 tac_item_num; /* plIncrementItemCollectNum: items whose spawn tag (ItWork.spawn_tag) is 4, the tag
                                        * Tac_ScatterItems spawns with; plGetTacItemNum (City Trial cell 0x34: steal
                                        * over 8 items from Tac) */
    /* 0x80C */ s32 x80C;
    /* 0x810 */ s32 fall_death_num; /* plIncrementFallDeathNum, run by the three rider fall-death enters
                                  * (rdKirbyFallDeath_Enter, rdDededeFallDeath_Enter, rdMetaKnightFallDeath_Enter) right
                                  * after RdWork.fall_death = 1; getter plGetFallDeathNum */
    /* 0x814 */ s32 downforce_zone_num; /* plIncrementDownforceZoneNum: vcUpdateZoneContacts enters a
                                        * Gr_YakuKind_DownForceZone (gryakudownforcezone.c); plGetDownforceZoneNum (Air
                                        * Ride cell 0x68, Sky Sands: the quicksand) */
    /* 0x818 */ u32 no_wheel_laps; /* plRecordLapEnd on ground 7: laps in a row without wheel_ride, else 0 */
    /* 0x81C */ u32 max_no_wheel_laps; /* the longest no_wheel_laps; plGetMaxNoWheelLaps (Air Ride cell 0x61, Beanstalk
                                        * Park: over 3 laps without riding the Ferris wheel) */
    /* 0x820 */ s32 waterwheel_num; /* plUpdateWaterwheel (ground 9): ++ each time the machine's attack kind becomes
                                        * 0x26; plGetWaterwheelNum (City Trial cell 0x3D: let the waterwheel carry you
                                        * 10 times) */
    /* 0x824 */ s32 lap_rank; /* plRecordLapEnd: gmGetRaceRank at the last lap line */
    /* 0x828 */ s32 prev_lap_rank; /* the lap_rank before it */
    /* 0x82C */ s32 final_lap_gain; /* set at the goal: prev_lap_rank - lap_rank, the places gained over the final
                                        * lap; plGetFinalLapGain (Air Ride cell 0x55: start the final lap 4th, win = >=
                                        * 3) */
    /* 0x830 */ u32 pillar_break_time; /* fewest event frames (CityEvent_GetActiveElapsedFrames, event kind 3) to break
                                        * yaku kind 0x28; plGetFastestPillarBreakTime returns it when one was broken,
                                        * else -1 */
    /* 0x834 */ s32 plains_hole_num; /* plRecordLift on ground 9 for an id in grGetPlainsHoleBits's table;
                                        * plGetPlainsHoleNum (City Trial cell 0x40: go into the hole in the high plains
                                        * 3 times) */
    /* 0x838 */ s32 lift_num; /* hoshi PlayerStats; plRecordLift ++ for an id set in grGetLiftBits's table (getter plGetLiftNum) */
    /* 0x83C */ s32 walking_frames; /* plUpdateWalkAndCannonStats: frames in a row with at least one player off the
                                        * machine (plCheckIsWalking), else 0 */
    /* 0x840 */ s32 all_walking_frames; /* the smallest walking_frames at a frame when every player walks (-1 = never);
                                        * i.e. how fast all got off; plGetAllWalkingFrames (City Trial cell 0x4A: <= 60)
                                        * */
    /* 0x844 */ u32 max_cannon_num; /* plUpdateWalkAndCannonStats keeps the largest number of players with
                                  * plIsMachineInCannon at once; getter plGetMaxCannonNum
                                  * (AirRide_CheckMachineCannonObjective: >= 3 on ground 5) */
    /* 0x848 */ u32 boss_ko_time;   /* plRecordKO stores the race time in frames (gmGetPlayTime) of the attacker's first KO
                                  * of slot 4 (the boss slot); getter plGetBossKOTime (rule 18 checklist: <= 3600) */
    /* 0x84C */
    u8 early_rival_hit : 1;         /* plRecordRivalHit, a rival hit while early_hit_timer runs; getter plGetEarlyRivalHit */
    u8 got_wall_stuck : 1;         /* hoshi PlayerStats; plSetGotWallStuck sets it from vcCheckWallStuck (getter plGetGotWallStuck) */
    u8 fast_lap : 1; /* plRecordLapEnd copies lap_speed_ok on ground 0; plGetFastLap (Air Ride cell 0x60,
                                     * Fantasy Meadows: race 1 lap without dropping below 20 mph) */
    u8 lap_speed_ok : 1;         /* set by plRecordLapStart on ground 0, cleared by plUpdateLapSpeed when the
                                     * machine's |pos delta| / 1.609344 drops under 0.8101851 (or there is no machine)
                                     * */
    u8 wheel_ride : 1; /* the machine's attack kind is 0x26 (plUpdateFerrisWheel on ground 7, kept until
                                     * plRecordLapStart; plUpdateWaterwheel on ground 9, cleared when it is not) */
    u8 dragon_bumped : 1;         /* plSetDragonBumped, the machine touches yaku kind 0x3D (vcActOnHitCollision);
                                     * plGetDragonBumped (Air Ride cell 0x6F, Magma Flows: bump into a flaming dragon)
                                     * */
    u8 dyna_blade_trampled : 1;         /* plSetDynaBladeTrampled, the machine is hit by enemy kind 0x4D (emDyna);
                                     * plGetDynaBladeTrampled (City Trial cell 0x31) */
    u8 dyna_blade_damaged : 1;         /* plSetDynaBladeDamaged, plRecordEnemyDefeat on enemy kind 0x4D;
                                     * plGetDynaBladeDamaged (City Trial cell 0x30) */
    /* 0x84D */
    u8 b80 : 1; /* only cleared (plgamestats.c) */
    u8 lap_digits_match : 1; /* plRecordLapEnd, the last lap time's two centisecond digits are equal;
                              * plGetLapDigitsMatch (Air Ride cell 0x53) */
    u8 used_recovery_zone : 1; /* plSetUsedRecoveryZone, from gryakurecoveryzone.c; getter plGetUsedRecoveryZone */
    u8 castle_chamber : 1; /* plSetCastleChamber, vcUpdateZoneContacts's mpGetCastleChamberZone zone;
                            * plGetCastleChamber (City Trial cell 0x38: go into the castle chamber when it
                            * opens) */
    u8 hydra_assembled : 1;  /* plMarkLegendaryMachineAssembled(i, 1), when plGetHydraCollection reaches 3
                              * (Machine_OnTouchItem); getter plGetHydraAssembled */
    u8 dragoon_assembled : 1; /* plMarkLegendaryMachineAssembled(i, 0), when plGetDragoonCollection reaches 3;
                               * getter plGetDragoonAssembled */
    u8 sky_garden : 1; /* plSetSkyGarden, from cpCheerUpdateZone entering a grIsSkyGardenFace area;
                        * plGetSkyGarden (City Trial cell 0x3E: make your way to the garden in the sky) */
    u8 : 1;
    /* 0x84E */ u8 pad84E[2];
    /* 0x850 */ s32 crater_rail; /* plRecordRail on ground 9 for a rail in grGetCraterRailBits's table;
                                        * plGetCraterRail (City Trial cell 0x42: use the grind rail to break into the
                                        * crater) */
    /* 0x854 the goal_* bits are set once at the goal by plclearcheckerlib_SetGoalFlags
                                  * (gmCheckRaceGoal), the timeup_* bits at time-up by
                                  * plclearcheckerlib_SetTimeUpFlags (Game_Think checkTimeUp) */
    u8 goal_spin : 1;                /* the machine is spinning (MachineGObj_IsInputQuickSpin, the QuickSpinTurn anims' test); plGetGoalSpin */
    u8 goal_airborne : 1;            /* MachineGObj_GetGroundOrAir == 1; plGetGoalAirborne */
    u8 goal_damaged : 1;             /* plTrickGetAtkRec's record byte 2 low nibble == 3; plGetGoalDamaged (Air Ride
                                      * cell 0x57: finish in 1st place while taking damage) */
    u8 timeup_rail : 1;              /* the machine's attack id bit rail (the total_distance_rail test); plGetTimeUpRail */
    u8 timeup_walking : 1;           /* plCheckIsWalking; plGetTimeUpWalking */
    u8 goal_sleep : 1;               /* plGetCopyKind == 2 (hoshi COPYKIND_SLEEP); plGetGoalSleep */
    u8 goal_fire : 1;                /* copy kind 0 (COPYKIND_FIRE); plGetGoalFire */
    u8 goal_needle : 1;              /* copy kind 6 (COPYKIND_NEEDLE); plGetGoalNeedle */
    /* 0x855 */
    u8 goal_wing : 1;                /* copy kind 10 (hoshi COPYKIND_BIRD, our RDKIRBY_WINGGET); plGetGoalWing */
    u8 finished : 1;                 /* set last by plclearcheckerlib_SetGoalFlags at the goal; the per-race
                                      * counters (plIncrementSwordSwingNum, plIncrementYakuBreakNumKind,
                                      * plRecordEnemySwallow ...) stop then */
    u8 : 1;
    u8 : 1;
    u8 : 1;
    u8 : 1;
    u8 : 1;
    u8 : 1;
    /* 0x856 */ u8 pad856[2];
} PlState; /* size 0x858 */

typedef struct PlayerData {
    /* 0x000 */ s32 kind;
    /* 0x004 */ s32 rider_kind; /* hoshi Ply_GetRiderKind / SetRiderKind = plGetRiderKind / plSetRiderKind; RdDesc.kind -> RdWork.kind */
    /* 0x008 */ Vec3 pos;
    /* 0x014 */ Vec3 forward; /* -> VcDesc / RdDesc forward (plGetForwardAndUpVector) */
    /* 0x020 */ Vec3 up;      /* -> VcDesc / RdDesc up */
    /* 0x02C */ f32 rider_scale;
    /* 0x030 */ f32 machine_scale;
    /* 0x034 */ f32 hp; /* plSetHp (hoshi Ply_SetHP); VcDesc.hp -> VcWork.hp */
    /* 0x038 */ f32 hp_max;
    /* 0x03C */ struct HSD_GObj* rider_gobj; /* plGetRiderGObj (hoshi Ply_GetRiderGObj); Rider_Create result; kar_wj: cl_object */
    /* 0x040 */ struct HSD_GObj* machine_gobj; /* plGetMachineGObj; Machine_Create result, MachineGObj_SetHp (plSetHp) */
    /* 0x044 */ PlBlk24 stats; /* the player's stat block: plGetAllStats / plStoreStats copy it whole, plApplyStatBonus adds
                     * the stat bonus stats2 to each entry (clamped to the patch range), the spawners copy it into
                     * VcDesc.stats / RdDesc.stats -> VcWork.stats / RdWork.stats */
    /* 0x068 */ PlBlk24 stats2; /* the second stat block: the spawners copy it into VcDesc.stats2 -> VcWork.stats2;
                     * plApplyStatBonus adds it to stats; plGetStatBonus / plSetStatBonus get / set it whole (the latter
                     * refreshes the machine, MachineGObj_SetStatBonus) */
    /* 0x08C */ u8 color;
    /* 0x08D */ u8 controller_index; /* plGetControllerIndex (hoshi Ply_GetControllerIndex) */
    /* 0x08E */ u8 is_bike; /* plSetIsBike(2) = hoshi Ply_SetIsBike / Ply_GetIsBike */
    /* 0x08F */ u8 machine_kind; /* plGetMachineKind / MachineI = hoshi Ply_GetMachineKind / Ply_SetMachineKind */
    /* 0x090 */ u8 team;
    /* 0x091 */ u8 own_lod;
    /* 0x092 */ u8 other_lod;
    /* 0x093 */ u8 start_anim;
    /* 0x094 */ u8 pad94[2];
    /* 0x096 */ u16 start_frame;
    /* 0x098 */ f32 air_glider_dist; /* vcStartAdhere in stadium kind 4: grGetAirGliderDistance's distance along z
                                     * from the GrSDK_AirGlider start joint to where the machine landed (setter
                                     * plSetAirGliderDist) */
    /* 0x09C */ s32 point_strike_score; /* vcStartAdhere in stadium kind 5: the points of the target face the machine
                                         * stuck to (grGetFacePoint, grpointstrike.c's get-point callbacks; 100 plays
                                         * the bonus); gmracecommon's rule 9 takes it as the race score */
    /* 0x0A0 */ s32 var_high_jump_score; /* write-only: fn_plSetHighJumpScore stores fn_grGetHighJumpScore's value (always 0xF) when vcStartAdhere runs in
                      * stadium kind 6 (vcadhere.c; HighJump in dbtopmenu.c's stage list); nothing reads it */
    /* 0x0A4 */ s32 rider_ko_num; /* times this player's rider was KO'd: Rider_DieOnMachine (RdWork.ko = 1) adds 1;
                                   * gmracecommon's rule 18 ends a player's race when it is nonzero, everyone's when
                                   * slot 4's is */
    /* 0x0A8 */ s32 all_up_collected; /* plGetAllUpCollected / plSetAllUpCollected */
    /* 0x0AC */ s32 cpu_level; /* the slot's cpu_level (gmracenormal.c copies slots[player].cpu_level; -1 for a human);
                                * the CPU stat growth (CityTrial_GrowCpuStats) and gmhandicap.c's tables index by it;
                                * karchipelago docs: Ply_Get/SetCpuLevel */
    /* 0x0B0 */ PlState state; /* plclearchecker_GetPlayerState */
    /* 0x908 */ union {
        struct {
            u8 b80 : 1;
            u8 rumble : 1;
            u8 rebirth_req : 1;
            u8 hydra_bits : 3;
            u8 b2 : 2;
            u8 c0 : 1;      /* 0x909 */
            u8 c1 : 1;
            u8 is_boss : 1; /* the VS King Dedede boss: plSetIsBoss sets it for player 4 in stadium kind 0x17 (gmracenormal.c) */
            u8 c2 : 5;
        };
        struct {
            u16 : 6;
            u16 dragoon_bits : 3;
            u16 : 7;
        };
    };
    /* 0x90A */ u8 pad90A[2];
} PlayerData; /* size 0x90C */

extern PlayerData var_plPlayers[5];

/* 0x8022CB74: var_plPlayers[i].rider_gobj, the player's rider GObj. */
/*
 * The spawn descriptors the pl create functions (plCreateTitlePlayer, plCreateSelectMachine, plCreateReadyPlayer, ...) fill from a PlayerData
 * slot: VcDesc for Machine_Create (the machine), RdDesc for Rider_Create (the rider). Sources per member:
 * VcDesc is_bike / machine_kind / pos / forward / up = the PlayerData members, model_scale = machine_scale, hp / hp_max = hp / hp_max,
 * stats / stats2 = stats / stats2; RdDesc kind = rider_kind, player = the slot, is_bike / machine_kind / pos / forward / up as VcDesc,
 * base_scale = rider_scale, stats = stats, is_demo = kind == 2, is_boss = is_boss.
 */
typedef struct VcDesc {
    /* 0x00 */ s32 is_bike;         /* PlayerData.is_bike -> VcWork.kind (hoshi MachineSpawnDesc.is_bike) */
    /* 0x04 */ u8 machine_kind;      /* PlayerData.machine_kind -> VcWork.machine_kind (hoshi MachineSpawnDesc.kind) */
    /* 0x08 */ Vec3 pos;             /* -> VcWork.pos (hoshi MachineSpawnDesc.pos) */
    /* 0x14 */ Vec3 forward;         /* -> VcWork.forward (vcInitWork) */
    /* 0x20 */ Vec3 up;              /* -> VcWork.up */
    /* 0x2C */ f32 model_scale;
    /* 0x30 */ f32 hp;               /* PlayerData.hp -> VcWork.hp */
    /* 0x34 */ f32 hp_max;
    /* 0x38 */ PlBlk24 stats;      /* PlayerData.stats -> VcWork.stats (vcInitWork); zero for a vcgenerator machine */
    /* 0x5C */ PlBlk24 stats2;     /* PlayerData.stats2 -> VcWork.stats2 */
    /* 0x80 */ u8 matanim_frame; /* vcInitMatAnimFrame: the frame the machine model's material anim is posed at (HSD_JObjReqAnimAllByFlags(jobj, 0x10, it)); plCreateMachine and the spawners pass 0, Rider_ReplaceMachine its own argument */
    /* 0x81 */ u8 replaced : 1;
    u8 is_demo : 1; /* PlayerData.kind == 2 -> VcWork.is_demo */
    u8 snap_to_ground : 1; /* -> VcWork.snap_to_ground */
    u8 timed_vanish : 1; /* -> VcWork.timed_vanish */
    u8 b0F : 4;
} VcDesc;

typedef struct RdDesc {
    /* 0x00 */ s32 kind;            /* PlayerData.rider_kind -> RdWork.kind */
    /* 0x04 */ u8 player;            /* the slot -> RdWork.player */
    /* 0x08 */ s32 is_bike;          /* PlayerData.is_bike -> RdWork.is_bike */
    /* 0x0C */ u8 machine_kind;       /* PlayerData.machine_kind -> RdWork.machine_kind */
    /* 0x10 */ Vec3 pos;             /* -> RdWork.pos */
    /* 0x1C */ Vec3 forward;         /* Rider_UpdateGroundedMovementVectors(rd, &forward, &up) */
    /* 0x28 */ Vec3 up;
    /* 0x34 */ f32 base_scale;
    /* 0x38 */ PlBlk24 stats;     /* PlayerData.stats -> RdWork.stats (Rider_InitData) */
    /* 0x5C */ u8 is_demo : 1; /* PlayerData.kind == 2 -> RdWork.is_demo */
    u8 is_boss : 1; /* PlayerData.is_boss -> RdWork.is_boss */
    u8 rest : 6;
} RdDesc;

#ifdef __cplusplus
extern "C" {
#endif
struct HSD_GObj* plGetRiderGObj(s32 i);
void plGetForwardAndUpVector(s32 i, Vec3* fwd, Vec3* up); /* PlayerData forward / up */
void plStorePosition(int i, Vec3* in);
void plGetPosDelta(s32 i, Vec3* v); /* the player's machine's position delta, else its rider's */
f32 plGetBombChargeRatio(s32 i); /* the player's rider: RiderGObj_GetBombChargeRatio (rider.h) */
f32 plGetPlasmaChargeRatio(s32 i);
s32 plGetCopyKind(s32 i);

s32 plGetCopyShuffleKind(s32 i);
s32 plIsKO(s32 i);
s32 plIsChargeNone(s32 i);
struct CmCam* plGetRiderCam(s32 i);

#ifdef __cplusplus
}
#endif

extern s8 var_plControllerPlayers[8];                /* the player of each controller port (plSetControllerIndex) */
extern u16 plNextAttackSerial;                  /* the next attack serial (plIncrementAttackSerial; 0 is skipped) */

void plStoreForwardAndUpVector(int i, Vec3* a, Vec3* b);

#endif
