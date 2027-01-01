#ifndef GAME_CPWORK_H
#define GAME_CPWORK_H

/*
 * CpWork, the CPU-player state (cpu.c). One 0x19C block per CPU rider, allocated by Rider_InitCPU
 * (HSD_Alloc(sizeof(CpWork)), at most Cp_Cpu_Max = 5: "cpGlobal.cpuBuffNum!=Cp_Cpu_Max", cpu.c line 0xE5) and stored at
 * RdWork 0x778 (hoshi: rider `cpu`). Offsets/types: the init in Rider_InitCPU and the accesses in cpu.c. names from the
 * db cpu menu (dbCpuPrint prints buttons, stickX/Y, mode, lv (= level), action, id, br, stick, count, tlv, ignore) and
 * the hoshi-named getters Rider_GetCPUButtons / Rider_GetCPUStickX / Rider_GetCPUStickY.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/flagbits.h"

/* cpu.c / cpdata.c asserts */
#define Cp_Cpu_Max 5
#define Cp_Trace_Pos_Max 4
#define Cp_TagetCourseDedede_Point_Max 10 /* spelled as in the assert */
#define Cp_Level_Low 0
#define Cp_Level_High 8
#define Cp_CmdBuff_Max 0x80 /* cpcmdscript.c assert; cmd_buff runs to the end of CpWork (0x19C) */

/* CpWork.mode, the CPU's behaviour set: the db cpu menu prints these names (dbcpu.c: tbl0[cp->mode]);
 * cpdata_GetDefaultMode picks one by stage kind / rule, and Rider_CPUDecideState runs one Rider_CPUDecide<Mode> handler
 * per value (race, zero and any other value share Rider_CPUDecideRace; none asserts). */
enum CpMode {
    Cp_Mode_None,
    Cp_Mode_Auto,
    Cp_Mode_Race,
    Cp_Mode_City,
    Cp_Mode_Zero,
    Cp_Mode_Batt1,
    Cp_Mode_Batt2,
    Cp_Mode_Point,
    Cp_Mode_Death,
    Cp_Mode_Air,
    Cp_Mode_Dedede
};

/* CpWork.action / base_action, the maneuver: the db cpu menu prints these names (dbcpu.c: tblbc[cp->action]);
 * Rider_ProcessCPUManeuver runs one Rider_CPUAction<Name> handler per value while the command script is idle (runtowait
 * / runtoreco share one; none, startdash and any other value take Rider_CPUActionNone). */
enum CpAction {
    Cp_Action_None,
    Cp_Action_Run,
    Cp_Action_FreeRun,
    Cp_Action_RunToPush,
    Cp_Action_RunToPass,
    Cp_Action_RunToWait,
    Cp_Action_RunToReco,
    Cp_Action_PushDrift,
    Cp_Action_Fly,
    Cp_Action_Rail,
    Cp_Action_PushTurn,
    Cp_Action_AttackBox,
    Cp_Action_PickItem,
    Cp_Action_Alight,
    Cp_Action_Walk,
    Cp_Action_WalkToFly,
    Cp_Action_WalkFly,
    Cp_Action_StartDash,
    Cp_Action_Suikomi,
    Cp_Action_SpinTurn,
    Cp_Action_Start,
    Cp_Action_FallDown
};

/* the command bytes of cmd_buff (cpcmdscript.c: cpcmdscript_TickCommandStream runs them, the maneuver handlers
 * append them; operands follow the opcode). The names describe what the interpreter does; "no support cmd %d" asserts
 * on any other byte. */
enum CpCmd {
    Cp_Cmd_AOn = 0x01,          /* buttons |= A (0x100) */
    Cp_Cmd_AOff = 0x02,         /* buttons &= ~A */
    Cp_Cmd_Clear = 0x64,        /* buttons = 0 */
    Cp_Cmd_End = 0x7F,          /* end of script: wait = 0, cmd_read_ptr = NULL */
    Cp_Cmd_StickX = 0x80,       /* (v) stickX = v */
    Cp_Cmd_StickY = 0x81,       /* (v) stickY = v */
    Cp_Cmd_AOnWait = 0x96,      /* (n) press A, then wait n frames */
    Cp_Cmd_AOffWait = 0x97,     /* (n) release A, then wait n frames */
    Cp_Cmd_Wait = 0xB4,         /* (n) wait n frames */
    Cp_Cmd_StickXAdd = 0xBE,    /* (d, m) stickX += d, clamped to -m..m */
    Cp_Cmd_StickXToward = 0xC0  /* (m, t) move stickX toward t by at most m */
};

typedef struct CpSlot {
    /* 0x0 */ s32 id;
    /* 0x4 */ s32 dir;
} CpSlot; /* size 0x8 */

/* CpWork.behavior_flags: enable bits, written whole by each Rider_CPUDecide* handler (karchipelago docs cpu-ai-system). */
typedef struct CpBehaviorFlags {
    u8 lookahead : 1;           /* 0x80: Rider_CPUForwardLookahead runs its forward-collision scan; without it the way counts as free */
    u8 b40 : 1;
    u8 allow_backward : 1;      /* 0x20: a route may follow the spline backward: Rider_CPUSortNextRoutes drops the branches with dir 1 and
                                 * Rider_CPUBuildRoute always goes forward without it */
    u8 b10 : 1;
    u8 var_seek_box_item : 1;   /* 0x08: the Auto choice may start Cp_Action_AttackBox / Cp_Action_PickItem */
    u8 b04 : 1;
    u8 var_weapon_hazards : 1;  /* 0x02: Rider_CPUCollectHazards adds the weapons (Rider_CPUCollectWeaponHazards) */
    u8 var_push_actions : 1;    /* 0x01: the Auto choice may start PushDrift / RunToPush / RunToPass */
} CpBehaviorFlags;

/* CpWork.status_flags */
typedef struct CpStatusFlags {
    u8 b80 : 1;
    u8 var_can_alight : 1;      /* 0x40: the Auto choice may start Cp_Action_Alight */
    u8 var_avoid_enemies : 1;   /* 0x20: the contact scan keeps enemies (it skips them without it) */
    u8 var_dedede_chase : 2;    /* 0x18: the Dedede mode's sub-state: 0 escape, 1 chase */
    u8 pos_stuck : 1;           /* 0x04: the position did not leave stuck_pos for 240 frames (the per-frame update) */
    u8 var_dir_stuck : 1;       /* 0x02: the same for the direction; Rider_CPUEmitChargeStutter acts on it */
    u8 has_route : 1;           /* 0x01: Rider_CPUBuildRoute found a route; the trace direction and Rider_CPUActionFly use it only then */
} CpStatusFlags;

/* CpPath's flags byte: Rider_CPUResolveTargetPos tests valid and then scans cnt entries of slots[]; Rider_InitCPU clears valid */
typedef struct CpPathFlags {
    u8 valid : 1;               /* a path was found */
    u8 var_complete : 1;        /* every path spline fitted in slots[]: Rider_CPUPlanPath prefers such a plan */
    u8 cnt : 4;                 /* slots used */
    u8 : 2;
} CpPathFlags;

/* 0x2C: a route plan over the ground's range splines. Rider_CPUBuildRangePath builds one from the spline ids
 * grGetRangeRoute lists (cpRangePath): slots[0] = {the start spline, its direction}, then one slot per path spline
 * (at most 5 in all), dir 0 when the path enters it at its ct0 end, 1 at ct1; flags.valid = a path was found, flags.cnt =
 * slots used, flags.var_complete = every path spline fitted. Rider_CPUPlanPath keeps the shorter of the forward / backward plans in
 * CpWork.path; Rider_CPUResolveTargetPos and the db cpu menu read it. */
typedef struct CpPath {
    /* 0x00 */ CpPathFlags flags;
    /* 0x01 */ u8 pad1[3];
    /* 0x04 */ CpSlot slots[5];
} CpPath;

typedef struct CpWork {
    /* 0x000 */ s32 buttons;       /* the CPU's pad buttons (Rider_GetCPUButtons; db cpu menu "A" for 0x100) */
    /* 0x004 */ s16 stickX;        /* Rider_GetCPUStickX / Rider_GetCPUStickY; the db cpu menu "(%4d %4d" */
    /* 0x006 */ s16 stickY;
    /* 0x008 */ s32 mode;          /* enum CpMode; the db cpu menu prints its name: none/auto/race/city/zero/batt1/batt2/point/death/air/dedede;
                                      cpdata_GetDefaultMode(rider) (by stage kind / rule) unless the creator passes one */
    /* 0x00C */ s8 is_bike;        /* MachineGObj_GetKind(rider->machine_gobj) each frame, -1 on foot (karchipelago docs is_bike) */
    /* 0x00D */ s8 vc_kind;        /* vcGetKind(rider->machine_gobj) (the absolute VCKIND), -1 on foot */
    /* 0x00E */ u8 rule;           /* gmGetRule() at init (Rider_CPURivalSelect tests 0x12, Rider_CPUSteerFlight 8 / 9 / 11, Rider_CPUEmitAbilityAction 0xD / 0xE) */
    /* 0x00F */ s8 stage_kind;     /* stGetCurrentStageKind() at init; s8: Rider_CPUDecideAir compares it signed (lbz + extsb) with 14/15/16 */
    /* 0x010 */ s32 action;        /* enum CpAction; the db cpu menu prints its name: none/run/freerun/runtopush/../pushdrift/fly/rail/.. */
    /* 0x014 */ s32 base_action;   /* the action a decide handler falls back to (`action = base_action` when a maneuver
                                      ends; the Batt1, Death and Dedede handlers set FreeRun) (karchipelago docs
                                      base_maneuver) */
    /* 0x018 */ s32 x18;           /* Rider_CPUDecideState clears it with desire_flags */
    /* 0x01C */ u32 desire_flags;  /* inhibitor bits: Rider_CPUDecideState clears them, cpApplyRiderStateFlags ORs in the rider state's row,
                                      Rider_CPUDecideAuto adds 0xF00; a set bit mutes a reaction (karchipelago docs) */
    /* 0x020 */ u8 br_off_timer;   /* frames during which the per-frame update forces br to -1 (counted down there; set to 8 / 0x23 by course kind when the
                                      action-3 handler Rider_CPUActionRunToPush hands back to base_action) */
    /* 0x021 */ u8 pad21;
    /* 0x022 */ s16 level;         /* cpdata.c asserts "cp->level>=Cp_Level_Low&&cp->level<=Cp_Level_High" (cpdata_GetLevelPressFrames / cpdata_GetLevelStick:
                                      0..8 index var_cpLevelPressFrames / var_cpLevelStick); Rider_InitCPU's level argument; the db cpu menu "%s lv=%d" */
    /* 0x024 */ f32 skill_rand;    /* HSD_Randf() at init, this CPU's own random share of the steering skill: the stick helpers of Rider_CPUEmitSteerStick
                                      / Rider_CPUSteerFlight use 0.25 * (3 * cpdata_GetLevelSkillFactor + it) */
    /* 0x028 */ s32 frame;         /* +1 per frame (the scans run on frame % 300 / % 10, odd frames) */
    /* 0x02C */ CpBehaviorFlags behavior_flags; /* what the mode lets the CPU do (karchipelago docs behavior_flags) */
    /* 0x02D */ CpStatusFlags status_flags; /* (karchipelago docs status_flags) */
    /* 0x02E */ u8 stick : 1;      /* the db cpu menu "stick %s" (S / -); Rider_CPUEmitSteerStick sets it when the heading is within 5 degrees of the steer
                                      target (stick centred), Rider_CPUBeginFrame clears it each frame;
                                      Rider_CPUActionPushTurn / PushDrift / PickItem and the ability actions read it */
    u8 : 7;
    /* 0x02F */ u8 pad2F;
    /* 0x030 */ s16 stuck_dir_frames; /* frames the rider has been too slow or moving against its facing (the per-frame update's isStuckDir: past 60 it sets
                                      status_flags.var_dir_stuck and restarts) */
    /* 0x032 */ s16 stutter_step;  /* Rider_CPUEmitChargeStutter's step: 1 press, 2 press + hold 20, 3 press + hold 40, then 0 */
    /* 0x034 */ s16 walkfly_frames; /* frames since the walkfly action last pressed A: it presses again once the rider falls and this is past 10
                                      (Rider_CPUActionWalkFly; Rider_CPUActionWalkToFly clears it on the hand-over) */
    /* 0x036 */ s16 city_frames; /* +1 per Rider_CPUDecideCity frame (0 at init); in City Trial (gmIsInCity) Rider_CPUGetTraceDir drops the route
                                      steering in every other 1200-frame period (city_frames / 1200 odd) */
    /* 0x038 */ s32 id;            /* the db cpu menu "id %d"; the spline id, param its parameter (grFindNearestRangePosition(rider pos, &id, &param)); -1 = none */
    /* 0x03C */ f32 param;         /* id's spline parameter (grFindNearestRangePosition / splArcLengthNearestParameter give it, 0..1; Rider_CPUBuildRoute
                                      starts the route at {id, param, dir}) */
    /* 0x040 */ f32 dir;           /* +1.0f / -1.0f, the direction of travel along spline id (Rider_CPUBuildRoute sets it; Rider_CPUPlanPath keeps the
                                      forward or the backward route plan by its sign) */
    /* 0x044 */ s32 br;            /* the db cpu menu "br %d"; -1 at init */
    /* 0x048 */ s32 br_dir;        /* br's direction slot (Rider_CPUPlanPath copies the plan's slots[1] {id, dir} into br / br_dir) */
    /* 0x04C */ s32 ignore;        /* the db cpu menu "ignore %d"; -1 at init */
    /* 0x050 */ Vec3 ignore_ofs;   /* the offset the stuck escape sweep (Rider_CPUDecideCity / Rider_CPUDecideBatt2) found behind the rider, landing on
                                      another spline: it sets ignore = the current id and stores the offset; while
                                      ignore != -1 every spline lookup (Rider_CPUUpdateNavTarget,
                                      Rider_CPUGetTraceDir, ..) uses pos + ignore_ofs */
    /* 0x05C */ u8 count;          /* the db cpu menu "count %d" */
    /* 0x05D */ u8 tlv;            /* the db cpu menu "tlv %d " */
    /* 0x05E */ s16 phase_timer;   /* 1200 at init; Rider_CPUDecideDedede (mode "dedede") counts it down and, past 0,
                                      toggles status_flags.var_dedede_chase between 0 and 1 and reloads 900 */
    /* 0x060 */ Vec3 stuck_pos;     /* where the position stuck test measures from: re-taken whenever the rider is away from it (the per-frame update's
                                      isStuckPos) */
    /* 0x06C */ s32 stuck_pos_frames; /* frames spent near stuck_pos: past 240 it sets status_flags.pos_stuck and restarts */
    /* 0x070 */ s16 rival_ply;     /* the player the CPU pursues, 5 = none: the rival scan scores the 5 slots (distance
                                      band, copy ability, human, low HP; under rule 0x12 only slot 4) and keeps the best
                                      (karchipelago docs rival_player_idx) */
    /* 0x072 */ s16 rival_timer;   /* frames before the rival scan runs again: HSD_Randi(60) + 60 after a pick, 30 after none */
    /* 0x074 */ struct HSD_GObj* target_item; /* the item the CPU heads for (Rider_CPUScanItems: best-scored GObj of link 13; user_data = ItWork: kind, pos) */
    /* 0x078 */ Vec3 target_item_pos; /* target_item's ItWork.pos when picked (the steering target falls back to it) */
    /* 0x084 */ struct HSD_GObj* target_machine; /* the machine the CPU heads for (Rider_CPUScanMachines: best-scored machine GObj; MachineGObj_GetPos) */
    /* 0x088 */ Vec3 target_machine_pos; /* MachineGObj_GetPos(target_machine) */
    /* 0x094 */ struct HSD_GObj* target_enemy; /* Rider_CPUResolveAvoidVector compares its user_data with the entries it skips; the best-scored enemy GObj of link 12
                                      (EmWork), bonus while the rider has no copy ability (karchipelago docs route_goal)
                                      */
    /* 0x098 */ Vec3 target_enemy_pos; /* target_enemy's EmWork.pos */
    /* 0x0A4 */ Vec3* waypoint;  /* the point the mode routes through this frame, copied over nav_target_pos when set (below goal_pos): cpLookAheadPos a
                                      fixed distance ahead along the course spline (auto / race / point / air),
                                      cpDededeEscapePos (dedede, Rider_CPUSelectDededeEscapePoint); NULL = none; the db
                                      cpu menu marks it */
    /* 0x0A8 */ Vec3* rock_pos;    /* Rider_CPUDecideCity: the breakable rock fn_grYakuFindActiveRockPos found (cpRockPos) when it is in range, else NULL;
                                      overrides target_item as the nav target and in the arbitration */
    /* 0x0AC */ Vec3* reco_pos;  /* Rider_CPUDecideCity: the recovery zone or lighthouse light point
                                      (fn_grYakuFindRecoveryZonePos / fn_grYakuFindLighthouseLightPos, cpRecoPos) when
                                      in range, else NULL; with it set, City Trial picks action runtoreco below an HP
                                      fraction, and runtoreco steers at it */
    /* 0x0B0 */ Vec3* goal_pos;    /* the fixed point the "point" / "air" modes steer at (Rider_CPUDecidePoint: cpPointGoalPos, Rider_CPUDecideAir:
                                      cpAirGoalPos); copied to nav_target_pos when set */
    /* 0x0B4 */ s32 panel;         /* the Point Strike panel the "point" mode heads for (Rider_CPUSelectPanel picks one of the grlib panels
                                      grGetPointStrikePanelNum counts, ranked by grGetPointStrikePanelScore;
                                      grGetPointStrikePanelPos gives its position); -1 at init = none */
    /* 0x0B8 */ Vec3 nav_target_pos; /* the point the CPU steers at: target_machine_pos / the zone points / target_item_pos / target_enemy_pos / the rival's
                                      position by mode (karchipelago docs nav_target_pos); steer_target_pos keeps a copy
                                      */
    /* 0x0C4 */ Vec3 steer_target_pos; /* what the maneuvers steer at (target - pos): the decide handlers copy nav_target_pos or a closer override into it
                                      (karchipelago docs steer_target_pos) */
    /* 0x0D0 */ s32 target_zone; /* the ground zone (grGetZoneTranslate index) the runtopush / runtopass actions head for: the nearest cpTargetList entry
                                      of kind 1 (push) / 0 (pass) when picked; -1 at init. Rider_CPUGetZoneTargetPos
                                      walks the approach point along it (grIsDashZone / grIsPointInZone /
                                      grGetDashZoneParam on the zone) */
    /* 0x0D4 */ Vec3 target_zone_pos; /* target_zone's position (CpTarget.pos) */
    /* 0x0E0 */ struct LbKdColl* kd_query; /* the CPU's ground kd-tree query object (Rider_InitCPU: fn_grkdtree_AllocQueryObject);
                                  * passed to grkdtree_QuerySegmentAabb (scan90_80271790) and the lookahead / route
                                  * scans */
    /* 0x0E4 */ CpPath path;        /* Rider_CPUPlanPath's route plan to the steer target's spline (its slots[1] is copied into br / br_dir) */
    /* 0x110 */ u32 wait;          /* cpcmdscript: frames until the next command (cpcmdscript_TickCommandStream counts it down,
                                      the wait commands 0x96/0x97/0xB4 load it; FinalizeCommandBuffer sets 1) */
    /* 0x114 */ u8* cmd_read_ptr;  /* "cp->cmd_read_ptr>=cp->cmd_buff" (cpcmdscript.c asserts); NULL = no script */
    /* 0x118 */ u8* cmd_write_ptr; /* BeginCommandBuffer points it at cmd_buff, the Append* helpers store through it */
    /* 0x11C */ u8 cmd_buff[Cp_CmdBuff_Max]; /* "cp->cmd_read_ptr<cp->cmd_buff+Cp_CmdBuff_Max" */
} CpWork; /* size 0x19C */

/* 0x10: an obstacle sphere of the CPU route data (cpdata_GetObstacleTable returns the table; the db cpu menu "obstacle %d/%d") */
typedef struct CpObstacle {
    /* 0x0 */ Vec3 pos;
    /* 0xC */ f32 r;
} CpObstacle;

/* 0x14: a "good" point (cpdata_GetGoodTable; the db cpu menu "good %d/%d"); kind 0..2 = "pass", "push", "wait" */
typedef struct CpGood {
    /* 0x00 */ Vec3 pos;
    /* 0x0C */ f32 r;
    /* 0x10 */ s32 kind;
} CpGood;

/* one contact the CPU's look-ahead found (cpu.c Rider_CPUCollectRiderHazards riders, Rider_CPUCollectMachineHazards
 * machines, Rider_CPUCollectWeaponHazards weapons, Rider_CPUCollectEnemyHazards enemies,
 * Rider_CPUCollectObstacleHazards the route's obstacle spheres): exactly one of the four owners is set (none for an
 * obstacle). */
typedef struct CpContact {
    /* 0x00 */ struct EmWork* em;
    /* 0x04 */ struct RdWork* rider;
    /* 0x08 */ struct WnWork* weapon;
    /* 0x0C */ struct VcWork* machine;
    /* 0x10 */ Vec3 pos;       /* the contact sphere's centre */
    /* 0x1C */ Vec3 diff;      /* pos - the CPU's position */
    /* 0x28 */ Vec3 vel;       /* the closing velocity */
    /* 0x34 */ f32 rad;
    /* 0x38 */ f32 time;       /* Rider_CPUCollectHazards: |diff| / |vel|, 0 when |vel| is 0, 10000 when it is 10 or more */
    /* 0x3C */ u8 in_time : 1; /* Rider_CPUCollectHazards: time is under the cap */
    u8 obstacle : 1;           /* a route obstacle sphere (Rider_CPUCollectObstacleHazards) */
    u8 : 6;
    /* 0x3D */ u8 pad3D[3];
} CpContact; /* size 0x40 */

/* 0x210: cpu.c's .bss contact table (Rider_CPUCollectHazards fills it every frame; Rider_CPUResolveAvoidVector steers around the nearest) */
typedef struct CpContactList {
    /* 0x000 */ CpContact e[8];
    /* 0x200 */ s32 n;
    /* 0x204 */ Vec3 dir; /* the CPU's travel direction the table was built along */
} CpContactList;

/* 0x14: a grkdtree object of kind 1 ahead of the CPU (Rider_CPUForwardLookahead) */
typedef struct CpTarget {
    /* 0x00 */ s32 id;
    /* 0x04 */ Vec3 pos;
    /* 0x10 */ s32 kind;
} CpTarget;

/* 0xB0: cpu.c's .bss target table (Rider_CPUForwardLookaheadSetup fills it through Rider_CPUForwardLookahead) */
typedef struct CpTargetList {
    /* 0x00 */ CpTarget e[8];
    /* 0xA0 */ s32 n;
    /* 0xA4 */ Vec3 dir;
} CpTargetList;

/* 0x14: one ground collision zone the CPU heads for (cpInitJumpZones lists every zone whose faces are kind 7 (grIsSuperJumpZone: flag 1)
 * or pass grIsJumpZone (flag 0), with its position grGetZoneTranslate; Rider_CPUDecideCity / Rider_CPUDecideBatt2 pick the nearest). */
typedef struct CpZone {
    /* 0x0 */ s32 id;     /* the GrGlobal zone index */
    /* 0x4 */ s8 flag : 1;  /* signed: cpInitJumpZones stores (k != 0) through an extsb */
    u8 rest : 7;
    u8 pad5[3];
    /* 0x8 */ Vec3 pos;
} CpZone;

/* 0x9C: one route segment of CpRoute (cpCutSegByTriangle builds it, Rider_CPURouteClipRough / Rider_CPUCutRouteCorners clamp along it) */
typedef struct CpRouteSeg {
    Vec3 p0;
    Vec3 p1;
    f32 lo[16];
    f32 hi[16];
    s32 n;
} CpRouteSeg;

/* CpRoute.kind, the route's bend class (Rider_CPUClassifyRoute). The names are the db strings that follow the action
 * names in dbcpu.c's tblbc ("----", "str", "l", "r", "sl", "sr", "cl", "cr"), and they fit what
 * Rider_CPUClassifyRoute computes: l / r a bend (side -1 / +1 at every point), sl / sr a sharp bend (same sides), cl /
 * cr a crank (one way, then the other: sides -1 -1 +1 +1 / +1 +1 -1 -1), str no bend (sides 0); the decide handlers
 * reset it to none before Rider_CPUBuildRoute. */
enum CpRouteKind {
    Cp_Route_None,
    Cp_Route_Str,
    Cp_Route_L,
    Cp_Route_R,
    Cp_Route_SL,
    Cp_Route_SR,
    Cp_Route_CL,
    Cp_Route_CR
};

/* 0x2F4: cpu.c's .bss route block cpRoute (0x2F0 memset each frame by Rider_CPUBeginFrame): Rider_CPUBuildRoute fills it (field names from
 * there), Rider_CPUClassifyRoute / Rider_CPURouteClipRough / Rider_CPUCutRouteCorners / Rider_CPUGetTraceDir / Rider_CPUCheckPushDrift read it (kind 4 / 5 = a valid route) */
typedef struct CpRoute {
    s32 kind;      /* enum CpRouteKind: Rider_CPUClassifyRoute's bend class of the route */
    f32 side[4];   /* Rider_CPUClassifyRoute sets all four by kind: -1 (kinds 2 / 4), +1 (3 / 5), 0 (1), and -1 -1 +1 +1
                    * / +1 +1 -1 -1 for the S-bends 6 / 7 (the lateral sign of each route point) */
    Vec3 a[4];
    Vec3 mid[4];
    Vec3 p0[4];
    Vec3 p1[4];
    Vec3 d[3];
    Vec3 n[3];
    CpRouteSeg seg[3];
    u8 padw53g[0x2F4 - 0x2F0];
} CpRoute;

/* 0x1C: cpGlobal ("cpGlobal.cpuBuffNum!=Cp_Cpu_Max", cpu.c line 0xE5: Rider_InitCPU appends each new CpWork) */
typedef struct CpGlobal {
    /* 0x00 */ struct CpWork* cpuBuff[Cp_Cpu_Max];
    /* 0x14 */ u8 cpuBuffNum;
    /* 0x15 */ u8 entry_num;               /* cpInitJumpZones: the number of entries at zones */
    /* 0x16 */ u8 pad16[2];
    /* 0x18 */ CpZone* zones;           /* cpInitJumpZones's zone list (entry_num entries); the city / batt2 decide handlers pick the nearest */
} CpGlobal;

extern CpGlobal cpGlobal; /* .bss, defined in cpu.c */

/* the rider's CPU input getters and command tick (fn_cpUpdateRider..Rider_GetCPUButtons) */
struct RdWork;
void fn_cpUpdateRider(struct RdWork* p);
s32 Rider_GetCPUStickX(struct RdWork* rd);
s32 Rider_GetCPUStickY(struct RdWork* rd);
s32 Rider_GetCPUButtons(struct RdWork* rd);

/* cpu.c per-frame stages: Rider_UpdateCPU runs Rider_CPUDecideState (one Rider_CPUDecide<Mode> per CpMode), then
 * Rider_ProcessCPUManeuver (one Rider_CPUAction<Name> per CpAction) */
struct RdWork;
void Rider_ProcessCPUManeuver(struct RdWork* gobj);
s32 Rider_CPUSelectPanel(struct RdWork* p);
void Rider_CPUActionNone(struct RdWork* gobj);
void Rider_CPUActionRun(struct RdWork* gobj);
void Rider_CPUActionFreeRun(struct RdWork* gobj);
void Rider_CPUActionRunToPush(struct RdWork* gobj);
void Rider_CPUActionRunToPass(struct RdWork* gobj);
void Rider_CPUActionPushDrift(struct RdWork* gobj);
void Rider_CPUActionRunToWait(struct RdWork* gobj);
void Rider_CPUActionPushTurn(struct RdWork* gobj);
void Rider_CPUActionFly(struct RdWork* o);
void Rider_CPUActionRail(struct RdWork* gobj);
void Rider_CPUActionAttackBox(struct RdWork* p);
void Rider_CPUActionPickItem(struct RdWork* p);
void Rider_CPUActionAlight(struct RdWork* gobj);
void Rider_CPUActionStart(struct RdWork* gobj);
void Rider_CPUActionFallDown(struct RdWork* gobj);
void Rider_CPUActionWalk(struct RdWork* p);
void Rider_CPUActionWalkToFly(struct RdWork* p);
void Rider_CPUActionWalkFly(struct RdWork* p);
void Rider_CPUActionSuikomi(struct RdWork* gobj);
void Rider_CPUActionSpinTurn(struct RdWork* gobj);
void Rider_CPUDecideState(struct RdWork* gobj);
void Rider_CPUDecideAuto(struct RdWork* gobj);
void Rider_CPUDecideRace(struct RdWork* gobj);
void Rider_CPUDecideCity(struct RdWork* o);
void Rider_CPUDecideBatt1(struct RdWork* gobj);
void Rider_CPUDecideBatt2(struct RdWork* o);
void Rider_CPUDecidePoint(struct RdWork* o);
void Rider_CPUDecideAir(struct RdWork* o);
void Rider_CPUDecideDeath(struct RdWork* gobj);
void Rider_CPUDecideDedede(struct RdWork* gobj);
s32 Rider_CPUEmitAbilityAction(struct RdWork* gobj);
void Rider_CPUSelectAction(struct RdWork* o);

#endif
