#ifndef GAME_CPDATA_H
#define GAME_CPDATA_H

/*
 * Prototypes of the cpdata functions.
 */

#include "types.h"
#include "game/sfxid.h"

#ifdef __cplusplus
extern "C" {
#endif

struct RdWork;
struct EmWork;

/* rider->cpu->level / 8 clamped to 0..1; the definition (cpdata.c) and every caller pass the RdWork */
f32 cpdata_GetLevelSkillFactor(struct RdWork* p); /* 0x80276F00 */
/* enemy-work helpers below / in cpdata.c ("cpEnemyInfo[ep->kind].kind==ep->kind"); the definitions take
 * the EmWork.  cpIsTargetActorIgnored (0x80276348): kinds 0x48..0x4A and action states 1..10 are ignored. */
s32 cpIsTargetActorIgnored(struct EmWork* ep);
s32 cpdata_GetEnemyInhaleScore(struct EmWork* ep);

struct CpWork;
struct HSD_GObj;
struct ItWork;
void cpcmdscript_TickCommandStream(struct RdWork* g);
void cpcmdscript_BeginCommandBuffer(struct RdWork* gobj);
void cpcmdscript_AppendCommandByte(struct RdWork* gobj, u8 cmd);
void cpcmdscript_AppendCommandBytes2(struct RdWork* gobj, u8 a, u8 b);
void cpcmdscript_AppendCommandBytes3(struct RdWork* gobj, u8 a, u8 b, u8 c);
void cpcmdscript_FinalizeCommandBuffer(struct RdWork* gobj);
void cpcmdscript_ResetCommandStreamState(struct RdWork* gobj);
void cpApplyRiderStateFlags(struct RdWork* gobj);
s32 cpdata_GetEnemyRadiusBonus(struct EmWork* ep);
s32 cpdata_GetLevelPressFrames(struct CpWork* cp);
void cpdata_GetLevelStick(struct CpWork* cp, s32* out1, s32* out2);
s32 cpdata_GetDefaultMode(struct RdWork* s);
s32 cpdata_IsItemPickupCandidate(struct ItWork* it);
s32 cpdata_IsBoxItem(s32 kind);
s32 cpdata_GetItemScore(struct RdWork* o, s32 kind);
s32 cpdata_GetMachineScore(struct HSD_GObj* p);
BOOL cpdata_MachineCanAlight(struct HSD_GObj* p);
BOOL cpdata_MachineCanPush(struct HSD_GObj* p);
BOOL cpdata_MachineCanPushDrift(struct HSD_GObj* p);
f32 cpdata_GetMachinePushDriftRelease(struct HSD_GObj* p);
BOOL cpdata_MachineCanRailPush(struct HSD_GObj* p);
s32 cpdata_IsMachineKindSlotFilled(struct HSD_GObj* p);
s32 cpdata_GetMachinePushDriftGate(struct HSD_GObj* p, f32* a, f32* b);
s32 cpGetChargeReleaseLevel(struct HSD_GObj* p, f32* out);
f32 cpdata_GetInverseLevelSkillFactor(struct RdWork* p);
BOOL cpdata_GetAirGliderMachineParam(struct RdWork* p, f32* a, f32* b);
BOOL cpdata_GetHighJumpMachineParam(struct RdWork* p, f32* a, f32* b);
BOOL cpdata_FindPreferredRoute(struct RdWork* p, s32* list, s32 n, s32* out);
s32 cpdata_GetDededeEscapePointNum(void);
BOOL cpdata_MachineSkipsMachine2Branch(struct HSD_GObj* p);
/* the route tables of the current course (game/cpwork.h CpObstacle / CpGood; the db cpu menu reads them) */
struct CpObstacle;
struct CpGood;
s32 cpdata_GetObstacleTable(struct CpObstacle** p);
/* cpdata.c's per-kind tables, names from its asserts: "cpEnemyInfo[ep->kind].kind==ep->kind" and "kind>It_Kind_None &&
 * kind<sizeof(cpItemData)/sizeof(CpItemData)" */
typedef struct CpEnemyInfo {
    s32 kind;               /* 0x00 the table index (asserted) */
    s16 copy_kind;          /* 0x04 cpdata_GetEnemyCopyKind: the CopyKind (rdstate.h) inhaling this enemy gives, -1
                             * none; all 79 rows agree (Sword 3, Wheelie 1, Noddy 2 Sleep, Chilly 8 Freeze, Flappy 10
                             * Wing, Plasma 5, Bombbone 4, Pichicri 6 Needle, Shaturn 9 Tornado, Walky 7 Mike, Elephant
                             * 0 Fire; the _St / second copies the same). Its one reader, Rider_CPUSelectAction, inhales
                             * a contact enemy in battle mode whenever it gives none (-1) */
    s16 inhale;             /* 0x06 cpdata_GetEnemyInhaleScore while damage is off: the weight Rider_CPUSelectAction
                             * rolls against to inhale (suikomi) this kind; Rider_CPUScanEnemies adds it while the rider
                             * has no copy ability. every reader (those two) leads to Cp_Action_Suikomi or the copy-less
                             * target score, so the karchipelago "attack score" reading is the same thing: Kirby attacks
                             * an enemy by inhaling it */
    s16 inhale_dmg;         /* 0x08 the same while gmIsDamageEnabled */
    s16 padA;
    f32 radius_bonus;       /* 0x0C cpdata_GetEnemyRadiusBonus: the CPU's enemy hit-capsule test (cpu.c) adds it to each active hit slot's radius */
    struct { u8 b7 : 1; u8 allow_attack_script : 1; u8 rest : 6; } flags; /* cpdata_EnemyAllowsAttackScript */
    u8 pad11[3];
} CpEnemyInfo;
typedef struct CpItemData {
    s32 kind;               /* 0x00 the table index ("data->kind==kind") */
    s16 val;                /* 0x04 cpdata_GetItemScore */
    struct { u8 b7 : 1; u8 b6 : 1; u8 is_box : 1; u8 var_low_hp_bonus : 1; u8 lo : 4; } flags; /* is_box: set only in the rows of
                             * ITKIND_BOX_BLUE / GREEN / RED (cpdata_IsBoxItem); var_low_hp_bonus: cpdata_GetItemScore
                             * scales val by the machine's hp */
    u8 pad;
} CpItemData;
/* the CPU's per-machine profile rows (cpGetCurrentProfileStrCos .. cpGetCurrentProfileTurnAngle read the row of the
 * rider's machine_gobj: vcSplitKind(vcGetKind(machine)) kind 0 -> cpMachineProfileStar[idx]; no machine -> row 0).
 * cpMachineProfileWheel (7 rows) is the kind-1 table, unreachable there: the second test is `kind == 0` again. */
typedef struct CpMachineProfile {
    /* 0x00 */ u32 x0;
    /* 0x04 */ f32 str_cos;     /* cpGetCurrentProfileStrCos (Rider_CPUClassifyRoute classes a route corner "str" above
                                  * this cosine; karchipelago's CpuMachineSteer +4 / +8 "align cos near / far") */
    /* 0x08 */ f32 sl_cos;      /* cpGetCurrentProfileSlCos (Rider_CPUClassifyRoute: at or below it the corner is of the "sl" / "sr" class) */
    /* 0x0C */ f32 turn_angle;  /* cpGetCurrentProfileTurnAngle */
    /* 0x10 */ f32 pushdrift_angle; /* cpGetCurrentProfilePushDriftAngle (Rider_CPUCheckPushDrift; karchipelago CpuMachineSteer +0x10) */
} CpMachineProfile; /* size 0x14 */
extern CpMachineProfile cpMachineProfileStar[19];
extern CpMachineProfile cpMachineProfileWheel[7];
f32 cpGetCurrentProfileStrCos(struct RdWork* p);
f32 cpGetCurrentProfileSlCos(struct RdWork* p);
f32 cpGetCurrentProfilePushDriftAngle(struct RdWork* p);
f32 cpGetCurrentProfileTurnAngle(struct RdWork* p);

#ifdef __cplusplus
}
#endif

void cpInitInputSampleBuffer(void);
s32 cpIsInputSampleBufferFinished(void);
void fn_cpCheerSetup(void);
void cpCheerGoal(s32 a, s32 b);

/* the CPU input sample buffer cpInputSampleBuffer (0x255C8 bytes): per player, a record per 8 frames (bit n of mask:
 * the sample's flag, the stick bytes per frame), the frames recorded so far and, on replay, the count saved when
 * recording ended.  cpInitInputSampleBuffer allocates it with lbDvd_GetInputSampleBuffer and clears it (on
 * replay it moves cnt to saved instead), cpClearInputSampleBuffer clears the pointer. */
typedef struct CpInputSampleRec {
    u8 mask;
    u8 stickX[8];
    u8 stickY[8];
} CpInputSampleRec; /* one record of the buffer cpInputSampleBuffer (.sbss 0x805DD8E8) points to */
typedef struct CpInputSampleBuffer {
    s32 cnt[4];
    s32 saved[4];
    CpInputSampleRec rec[4][0x8CA];
} CpInputSampleBuffer; /* the buffer cpInputSampleBuffer (.sbss 0x805DD8E8) points to */
extern CpInputSampleBuffer* cpInputSampleBuffer;

void cpRecordPlayerInputSample(s32 i, u8 flag, s8 stickX, s8 stickY); /* the rider's s8 stick (Rider_InputThink) */
void cpReadPlayerInputSample(s32 i, u8* flag, s8* stickX, s8* stickY);
void cpCheerInit(void);
void cpCheerThink(void);

/* the state of the crowd cheers, cpCheerState (0x364; cpCheerInit sets it up, the cheer code
 * 0x80277BFC..0x8027A7C4 reads it).  Member names are the users'. */
/* the request ids of the cheer calls (cpCheerRequestForPlayer): rows of the {sfx, slot, pri} table cpCheerSfxTable,
 * whose sfx are the crowd sounds SFX_cheer_appl_s .. SFX_cheer_kansei_l in this order (applause, crowd stir, cheer;
 * slots 1 / 2 / 0; a higher pri may cut the slot's running sound). */
enum CpCheerId {
    Cp_Cheer_appl_s,
    Cp_Cheer_appl_l,
    Cp_Cheer_doyo_s,
    Cp_Cheer_doyo_l,
    Cp_Cheer_kansei_s,
    Cp_Cheer_kansei_m,
    Cp_Cheer_kansei_l
};
/* one row of cpCheerSfxTable (.data 0x804B9138, 7 rows, indexed by CpCheerId) */
typedef struct SfxDef {
    SfxId sfx;                          /* SFX_cheer_* */
    s32 slot;                           /* the CpCheerState.slots[] entry it plays in */
    s16 pri;                            /* a request may cut a running sound of lower pri (or one past 240 frames) */
    s16 pad;
} SfxDef;
extern SfxDef cpCheerSfxTable[];
typedef struct CpCheerSlot {
    s32 id;                             /* the request id playing in this slot (-1 none) */
    s32 handle;                         /* its sound handle (-1 none) */
    s32 timer;                          /* frames since (cpCheerTickSlotTimer, capped at 10000) */
} CpCheerSlot;
typedef struct CpCheerRankHist {
    s32 rank;
    s32 time;
} CpCheerRankHist;
typedef struct CpCheerPlayer {
    u8 super_jump : 1;                  /* set while airborne in a super jump (MachineGObj_IsInSuperJump), cleared on
                                         * landing; cpCheerPerfectLanding (the landing call) requests sound 2 while set
                                         * */
    u8 var_ko : 1;                      /* a rider KO was cheered (cpCheerRiderKO); taken as the rider gets on (cpCheerGetOn) */
    u8 fall_death : 1;                  /* the rider fell out (RiderGObj_IsFallDeath): sound 3 was requested once */
    u8 var_on_sky_garden : 1;           /* the City Trial spot the player is at, each cheered once (cpCheerUpdateZone) */
    u8 var_on_kansei : 1;
    u8 var_on_doyo : 1;
    u8 rest : 2;
    u8 pad1[3];
    CpCheerRankHist hist[16];            /* a ring of (rank, frames held) */
    s32 idx;                            /* its slot */
    s32 air_frames;                     /* frames flying or jumping (MachineGObj_IsFlying / IsJumping), 0 on the ground;
                                         * the first frame at speed requests sound 5; cpCheerPerfectLanding requests
                                         * sound 1 over 240, sound 0 over 90 */
    s32 from_last_frames;               /* frames since the player overtook from last place (1 then +1 per frame without
                                         * a rank change, 0 on falling back); reaching first in under 240 requests sound
                                         * 1 */
} CpCheerPlayer; /* size 0x90 */
/* one per machine damage kind (cpCheerDamage(player, Rider_GetMachineDamageKind) from Rider_StartMachineDamage):
 * when a second player takes the same kind within the window, cpCheerUpdatePlayers requests sound 4 and resets the
 * entry */
typedef struct CpCheerDamageEnt {
    s32 window;                         /* frames left: counts down from 10 while count != 0; at 0 the entry resets */
    s32 count;                          /* players counted (cpCheerDamage, once per player) */
    s8 players : 4;                     /* bits 1 << player already counted (cpCheerDamage) */
    u8 lo : 4;
    u8 pad9[3];
} CpCheerDamageEnt;
typedef struct CpCheerState {
    CpCheerSlot slots[3];            /* 0x000 */
    s32 player_num;                     /* 0x024: gmGetPlayerNum() (last place is player_num - 1) */
    CpCheerPlayer pl[5];             /* 0x028 */
    CpCheerDamageEnt ent[8];               /* 0x2F8 */
    s32 last_intro_state;                           /* 0x358: the last gmGetIntroState() */
    s32 race_frames;                    /* 0x35C: frames while it is 0 (the race clock the rank calls wait on: > 300 / > 600) */
    s32 sfx_timer;                           /* 0x360: a countdown to playSfx(6) (cpCheerTimeUp sets 30) */
} CpCheerState; /* size 0x364 */
extern CpCheerState cpCheerState;
void cpCheerTickSlotTimer(CpCheerSlot* p);
/* a player's request for a cheer; the definition returns BOOL, callers ignore it. */
BOOL cpCheerRequestForPlayer(enum CpCheerId id, s32 port, s32 flag);
BOOL cpCheerRequest(enum CpCheerId id, s32 flag);
void cpCheerUpdateGlobal(void);
void cpCheerUpdatePlayers(void);

struct EmWork;
struct RdWork;
struct WnWork;
void fn_cpInitCourseJumpZones(void);
void plEnableCPU(s32 i);
s32 cpdata_GetEnemyCopyKind(struct EmWork* ep);
s32 cpdata_EnemyAllowsAttackScript(struct EmWork* ep);
void cpCheerRiderWeaponHit(struct RdWork* a, struct WnWork* b);
void cpCheerTimeUp(void);

void fn_cpInitPlayerWork(s32 i, s32 b);
s32 cpdata_GetGoodTable(struct CpGood** p);
void cpClearInputSampleBuffer(void);
void cpCheerPerfectLanding(s32 i);
struct VcWork;
struct WnWork;
void cpCheerMachineWeaponHit(struct VcWork* p, struct WnWork* weapon); /* vcActOnHitCollision: a weapon hit the machine */
void cpCheerRiderKO(s32 i);
void cpCheerGetOn(s32 i);
void cpCheerFallDeath(s32 x);
void cpCheerSleepGet(s32 x);
void cpCheerBombGet(s32 x);
void cpCheerPlasmaShot(s32 x);
void cpCheerSleepEnd(s32 x);
void cpCheerLap(s32 a, s32 b);
void cpCheerUpdateZone(s32 idx, s32 face);
void cpCheerDeathReturn(s32 x);
void cpCheerGetOffDamage(s32 x);
void cpCheerPointStrikeGet(s32 port);
void cpCheerPointStrikeMax(s32 x);
void cpCheerPointStrikeFail(s32 x);
void cpCheerDashRing(s32 x);
void cpCheerItemGet(s32 a, s32 b, s32 c, s32 d);

void cpCheerPatchGet(s32 a, s32 b);
void cpCheerLegendaryMachine(s32 a, s32 b);
void cpCheerFullHeal(s32 x);
void cpCheerEventStart(s32 i);
void cpCheerDamage(s32 b, s32 i);
void cpCheerShuffle(s32 x);
void cpCheerPlainsHole(s32 x);
void cpCheerYakuBreak(s32 a, s32 kind);

struct SimpleShadow;
void SimpleShadow_FreeUserData(void* user_data); /* the shadow GObj's user-data remove callback (GObj_InitUserData) */

void cpCheerRecoveryZone(s32 x);
void fn_cpCheerBoardFormation(s32 x);
void cpCheerDoyoLift(s32 x);
void cpCheerKanseiLift(s32 x);
void cpCheerStationFireRail(s32 x);
void cpCheerWhispyWoods(s32 x);
s32 SimpleShadow_IsPrimaryPass(void);
void cpCheerStationFireHit(s32 x);

#endif
