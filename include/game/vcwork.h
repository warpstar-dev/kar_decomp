#ifndef GAME_VCWORK_H
#define GAME_VCWORK_H

/*
 * The machine (vehicle) work block: the user data of a machine GObj (gobj + 0x2C), 0x1BC0 bytes from its
 * HSD_ObjAlloc pool (vcInit: HSD_ObjAllocInit(&vc_alloc_data, 0x1BC0, 4)), zeroed and seeded by
 * vcInitWork. HAL calls it `vp` (vcdevice.c:271 `damage <= vcGetParam(vp)->hp_max`); the vc* functions
 * (vcdevice.c, the wheel/star action-state tables) take it as their first argument.
 * The rider (Kirby) block is a different 0xAA0 one (Rider_InitData).
 * field types come from every accessor-macro / raw access in the vc units;
 * names only where the code says what a field is, the rest keep their offset (xNNN). Bits bytes are the
 * MSB-first flag bytes of game/flagbits.h.
 * 0x1B48..0x1B9F is a scratch region each state types its own way: a union of per-state structs
 * (VcMoveVars, as Melee's Fighter.mv); a unit's member follows from its .text range.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/sfxid.h"
#include "game/vcstate.h"
#include "game/flagbits.h"
#include "game/lbcolanim.h"
#include "game/grcoursespline.h"

struct HSD_AnimJoint;
#include "game/hitcoll.h"
#include "game/plstats.h"
#include "game/rdmash.h"
#include "game/mpcontactpush.h"



/* 0x1B48..0x1B9F of VcWork: per-state state; co is the view most states share. Members keep the block offset (xNNN). */
/* machine state 4, the machine side of the rider's FreeMove state: rdFreeMove_Input passes the rider's
 * dead-zone-rescaled stick / C stick and the held L / R bits (RdWork.button & 0x40 / 0x20, the SDK PAD_TRIGGER_L /
 * PAD_TRIGGER_R) to MachineGObj_SetFreeMoveInput, which stores them here; vcFreeMove_Phys turns the machine with the C
 * stick while R is held and moves it with the stick while L is held. */
typedef struct VcMoveFreeMove {
    f32 stick_x;
    f32 stick_y;
    f32 substick_x;
    f32 substick_y;
    s32 button_l;
    s32 button_r;
} VcMoveFreeMove;
/* shared state 0, VCSTATE_BOARD (vcBoard_Enter / vcBoard_Anim) */
typedef struct VcMoveBoard {
    s32 ready_delay;                    /* 0x1B48: vcBoard_Enter's f argument (as s32); vcBoard_Anim passes it to vcReady_Enter when the
                                         *  board motion ends (VcMoveReady.push_delay) */
} VcMoveBoard;
/* shared state 7, VCSTATE_BLUEIMPULSEMOVE (vcblueimpulsemove.c: the formation flight, vcBlueImpulseMove_Enter(p, a, b, c, d)):
 * the machine flies at a, after c frames at b, after d more at a again (in formation, SFX_event_teamfly_bye), then
 * vanishes c frames later */
typedef struct VcMoveBlueImpulseMove {
    s32 turn_timer;                     /* 0x1B48: c; counted down first, at 0 vel = turn_vel */
    s32 return_timer;                   /* 0x1B4C: d; counted down next, at 0 vel = return_vel, in_formation = 1 and the bye SFX */
    s32 vanish_timer;                   /* 0x1B50: c; counted down last: colanim 0x33 at 60, HSD_GObjFree at 0 */
    Vec3 turn_vel;                      /* 0x1B54: the enter's b */
    Vec3 return_vel;                    /* 0x1B60: the enter's a (also the starting vel) */
} VcMoveBlueImpulseMove;
/* the wait states (vcWait_DisableFeatures / vcWaitRun_Enter / vcWait_EnterAir and the WaitStop enter vcWaitStop_Enter clear it) */
typedef struct VcMoveWait {
    s32 stop_armed;                     /* 0x1B48: the WaitStop check (vcWaitStop_CanEnter, from vcStarWaitStop_CheckEnter / its wheel twin) enters
                                         *  WaitStop only once a previous check has set it, so never on the first frame */
} VcMoveWait;
/* the Ready states (vcReady_Enter) */
typedef struct VcMoveReady {
    s32 push_delay;                     /* 0x1B48: vcReady_Enter's argument (VcMoveBoard.ready_delay, 0 from MachineGObj_EnterReady); the Ready anim
                                         *  counts it down (vcReady_Anim), the Ready input tries ReadyPush only at 0 */
} VcMoveReady;
/* the breakdown after a KO (vcOnKO -> breakdown_enter; vcBreakDown_Explode the explosion) */
typedef struct VcMoveBreakDown {
    s32 ko_ply;                         /* 0x1B48: vcGetRiderPly at the KO (5 = none): the explosion's quake / rumble go to that player */
} VcMoveBreakDown;
/* shared state 2 = VCSTATE_WAITCRASH (vcCommon_StateTable row 2: enter vcWaitCrash_Enter, coll vcWaitCrash_Coll):
 * anim_len the anim length (vcGetAnimFrames(p, motion)), sfx the sfx id (0x2002B / 0x2002C by the crash strength),
 * sfx_count its repeat count. */
typedef struct VcMoveShared2 {
    f32 anim_len;                       /* 0x1B48 */
    s32 sfx;                            /* 0x1B4C */
    s32 sfx_count;                      /* 0x1B50 vcWaitCrash_Coll plays sfx while it counts down (from vcSoundCommon->crash_sfx_count) */
} VcMoveShared2;
/* shared state 3 (Shared row 3: enter vcWaitVanish_Enter, anim vcWaitVanish_Anim): timer the countdown
 * (stc_vcCommonParam->vanish_frames, -1 per frame), effect the efRequest effect key (u64) re-requested until the
 * countdown ends, then waited on before the machine GObj is freed. */
typedef struct VcMoveShared3 {
    f32 timer; /* common vanish_frames at the enter, -1 per frame: the smoke is requested until it runs out */
    u8 pad1B4C[0x1B50 - 0x1B4C];
    u64 effect; /* the last EfKind_P_2_RocketSmoke: the machine is freed once it has ended (vcWaitVanish_Anim) */
} VcMoveShared3;
/* the super-jump states (vcSuperJump_Init / vcAnimSuperJumpPath / vcFollowSuperJumpPath are called from the SuperJump
 * rows of both families; vcSuperJump_Init installs vcSuperJumpRemovePath as the state_on_interrupt cleanup): path_jobj
 * the jump's joint (HSD_JObjLoadJoint, animated by vcAnimSuperJumpPath, removed by vcSuperJumpRemovePath), path_pos its
 * last position. */
/* the super jump (vcSuperJump_Init enter, vcSuperJump_InitFromSave the re-create restore, vcFollowSuperJumpPath
 * per frame, vcAnimSuperJumpPath end): the machine rides an animated joint. */
typedef struct VcMoveSuperJump {
    struct HSD_AnimJoint* path_anim;    /* 0x1B48: the anim the path joint plays (the enter's arg; HSD_JObjAddAnim) */
    struct HSD_JObj* path_jobj;         /* 0x1B4C: a joint loaded from lbGetDummyJoint and animated with path_anim; vcFollowSuperJumpPath takes
                                         *  its rotation as the machine's axes and its position change as vel; removed when the
                                         *  anim ends (vcAnimSuperJumpPath) */
    Vec3 path_pos;                      /* 0x1B50: path_jobj's position last frame (grGetScaledJObjTranslation): vel = now - path_pos */
    s32 blend_frames;                   /* 0x1B5C: common superjump_blend_frames at the enter, counted down: the axes are slerped
                                         *  from the machine's own toward path_jobj's by blend_frames / superjump_blend_frames */
    /* 0x1B60 */
    u8 jump_cam : 1;                    /* 0x80: VcWork.jump_cam, kept for vcSaveWork */
    u8 var_strong : 1; /* 0x40: the cannon launch: rumble, quake and colour animation */
    u8 : 6;
} VcMoveSuperJump;
/* the Drop states (Star/Wheel DROP rows): vcDrop_Enter (called from the Fly / Jump rows, it enters Drop through the
 * kind table's +0x7C) sets anim_len to the drop anim length (vcGetAnimFrames) and clears timer; the Drop anim's
 * vcDrop_CheckEnd counts timer down (re-armed from stc_vcCommonParam->drop_wait_frames), the Drop coll's
 * vcDrop_BounceOffGround divides by anim_len. */
typedef struct VcMoveDrop {
    f32 anim_len;                       /* 0x1B48 the drop anim length (vcGetAnimFrames) */
    s32 timer;                          /* 0x1B4C vcDrop_CheckEnd counts it down; the Drop ends at 0 */
} VcMoveDrop;
typedef struct VcMoveStarrun { /* the star machines' Run state (vcStarRun_*) */
    f32 anim_rate;                      /* the push-forward motion rate: 1.0 at vcStarRunPushForward_Enter, nml_stickX * push_forward_anim_rate in _Phys, handed
                                         *  to vcSetMotionRate in _Anim */
} VcMoveStarrun;
typedef struct VcMoveStarlanding { /* star Landing state (vcStarLanding_Enter, vcStarLanding_Coll):
                                    * contact_dir from vcGetUnderContactOfs, ground_found latched when vcStarHasNoGroundBelow is 0 */
    Vec3 contact_dir; /* the under contact's direction at the enter (vcGetUnderContactOfs, normalized): vcUpdateProbeHit probes along it */
    s32 ground_found; /* the probe along the machine's own down axis (vcStarHasNoGroundBelow) has met the ground: once it has, losing it again starts the Fly state (vcStarLanding_Coll); before that contact_dir is probed too */
} VcMoveStarlanding;
typedef struct VcMoveWheelrun { /* the wheel machines' Run state (vcWheelRun_*) */
    f32 anim_rate;                      /* as VcMoveStarrun.anim_rate (vcWheelRunPushForward_Enter / _Phys / _Anim) */
} VcMoveWheelrun;
typedef struct VcMoveCo { /* the shared view (vcSaveWork, the Ready / FallDeath states, ...) */
    s32 x1B48;                          /* no reader through co: the wait / ready / breakdown arms */
    Vec3 x1B4C;
    s32 x1B58;
    s32 x1B5C;
    Vec3 x1B60;
    Vec3 x1B6C;
    Vec3 x1B78;
    Vec3 x1B84;
    s32 x1B90;
    s32 x1B94;
    s32 x1B98;
} VcMoveCo;
/* the rail states (the users are the RailRun / RailRunPush / RailChange rows of both families, and their enters
 * vcStarRailRun_EnterOnRail / vcWheelRailRun_EnterOnRail clear stick_up_frames/stick_down_frames). The spline-follow
 * state (vcrail.c vcStartRail..vcStartRailFromSave, vcApplyRailThrust..vcApplyRailAccelBonus, vcWheelApplyRailDash..
 * vcWheelApplyRailBrake, vcStarApplyRailFriction, vcStarAddRailEffect, MachineGObj_GetRailParam,
 * vcGetRailSpeedRatio, vcRailEnvColl/vcSetRailGroundContact, vcaudio.c): rail_id = the rail handle and param the
 * place on it (grGetRailPoint/grGetRailThrustParam/grGetRailGroundType(rail_id, param)), speed the speed along it (+=
 * each frame), pos a Vec3 (grGetRailPoint(.., &pos, ..)); co's members do not fit these units. */
typedef struct VcMoveRail {
    s32 rail_id;                        /* 0x1B48: the rail (grlib.c's asserts on these arguments: "rail_id", */
    f32 param;                          /* 0x1B4C:  "0.0F <= param && param <= 1.0F") */
    f32 speed;                          /* 0x1B50: the speed along the spline */
    Vec3 pos;                           /* 0x1B54: the rail point, grGetRailPoint(rail_id, &pos, &tangent, &normal, param) (vcUpdateRailFrame) */
    Vec3 lift_pos;                      /* 0x1B60: pos + normal * lift_accum, the rail point lifted to the machine
                                         * (vcUpdateLiftPos); + blend_offset is where the machine sits (vcrail.c) */
    Vec3 tangent;                       /* 0x1B6C: the rail direction there; speed = tangent . move (vcStartRail) */
    Vec3 normal;                        /* 0x1B78: the rail's up there (vcSetOrientation(p, tangent, normal) in vcrail.c) */
    Vec3 blend_offset;                  /* 0x1B84: the machine pos - the rail pos at the attach (vcStartRailChange,
                                         * vcrail.c); shrinks to 0 by 1 / blend_frames of itself per frame, so the
                                         * machine slides onto the rail */
    s32 blend_frames;                   /* 0x1B90: frames left of that slide: common rail_blend_time at the attach (the
                                         * rail change keeps rail_change_timer, vcStartRailChange), counted down in
                                         * vcrail.c */
    s32 stick_up_frames;                          /* frames the stick has been held up (vcUpdateRailStickFrames: nml_stickY >= limit) */
    s32 stick_down_frames;                          /* frames the stick has been held down; vcCheckRailChange picks the rail branch at stc_vcCommonParam->rail_stick_frames */
    s32 rail_change_timer;                          /* the rail-change countdown (vcStartRailChange sets it, vcTickRailChangeTimer counts it down) */
} VcMoveRail;
/* the gondola states (vcStartGondola enter, vcStartGondolaFromSave the re-create restore, vcFollowGondola per frame) */
typedef struct VcMoveGondola {
    s32 slide_frames;                   /* 0x1B48: common gondola_slide_frames at the enter, counted down by vcFollowGondola */
    Vec3 ofs;                           /* 0x1B4C: machine pos - the gondola point at the enter (grGetYakuReferencePositionAndVectors); loses 1 / slide_frames
                                         *  of itself per frame, so the machine slides onto the gondola (as EmWork.gondola_ofs) */
} VcMoveGondola;
/* the fall death (Machine_SetFallDead enter, vcFallDeath_Anim / *FallDeath_Phys, the rebirth vcRebirth_Enter) =
 * RdMoveCo dead_zone / respawn_pos / fall_timer (rdGetOffFallDeath_Enter, rdKirbyWkRebirth_Enter) */
typedef struct VcMoveFallDeath {
    s32 dead_zone;                      /* 0x1B48: the dead zone that was entered (Machine_CheckFallDeath), -1 = off the course bounds;
                                         *  vcRebirth_Enter respawns at grGetLocalDeadZoneParam(it) when valid (grIsInvalidZone == 0) */
    CoursePos respawn_pos;              /* 0x1B4C: course_pos (or last_course_pos) at the fall; the respawn point otherwise
                                         *  (grGetRebirthPos) */
    s32 fall_timer;                     /* 0x1B58: common fall_death_frames at the enter; the *FallDeath_Phys fall only while it
                                         *  runs, vcFallDeath_Anim stops the machine (vcClearAllVel) at 0 */
} VcMoveFallDeath;
typedef union VcMoveVars {
    VcMoveFreeMove freemove;
    VcMoveBoard board;
    VcMoveBlueImpulseMove blueimpulse;
    VcMoveWait wait;
    VcMoveReady ready;
    VcMoveBreakDown breakdown;
    VcMoveShared2 shared2;
    VcMoveShared3 shared3;
    VcMoveSuperJump superjump;
    VcMoveDrop drop;
    VcMoveStarrun starrun;
    VcMoveStarlanding starlanding;
    VcMoveWheelrun wheelrun;
    VcMoveCo co;
    VcMoveGondola gondola;
    VcMoveFallDeath falldeath;
    VcMoveRail rail;
    u8 raw[0x58];
} VcMoveVars;

/* VcWork 0x1BA0..0x1BBB, two views by the state family that owns it. The damage reaction: vcEnterDamage (vcDmgApply
 * -> vcInterruptByDamage) runs vcSetDamage with the HitDamage, then the reaction vcActionDamage_EnterTable[kind]
 * (vcActionDamage_Enter .. vcActionDamageNumb_Enter: vcSetAction action 4.. with an anim from a table by dir / level),
 * and sets VcWork.damaged; the rider reads the set through MachineGObj_ConsumeDamageReact / MachineGObj_GetDamageDir
 * .. MachineGObj_GetDamageTaken. */
typedef struct VcDamageVars {
    s32 frames;                         /* 0x1BA0: HitDamage.amount * common damage_frames_scale (at least 1) * scale
                                         *  (vcSetDamage); vcActionDamage_UpdateHitStun counts it down and clears
                                         *  hit_stun at 0 */
    s32 kind;                           /* 0x1BA4: HitDamage.kind, picks the reaction (vcActionDamage_EnterTable) and the colour anim;
                                         *  vcDmgApply scales by fn_vcGetHitlagScale(it); MachineGObj_GetDamageKind returns it */
    s32 react;                          /* 0x1BA8: 1 at each new hit (vcEnterDamage); MachineGObj_ConsumeDamageReact returns and clears it (the rider's cue) */
    s32 dir;                            /* 0x1BAC: where the attack_vector points: 3 forward, 2 back (|forward . v| > 0.5),
                                         *  else 1 / 0 side + / - (vcSetDamage); MachineGObj_GetDamageDir returns it */
    s32 level;                          /* 0x1BB0: 0..2 from frames against common damage_level_frames[0] / [1] unless
                                         *  the caller passes one (vcSetDamage); indexes common damage_intangible_frames
                                         *  (the intangibility frames); MachineGObj_GetDamageLevel returns it */
    s32 anim;                           /* 0x1BB4: the reaction's anim index: level, or HSD_Randi(4) (vcActionDamageElec_Enter / vcActionDamageNumb_Enter /
                                         *  vcActionDamageIce_Enter), 0 in vcActionDamageSleep_Enter; MachineGObj_GetDamageAnim returns it */
    f32 taken;                          /* 0x1BB8: HitDamage.taken (vcSetDamage); MachineGObj_GetDamageTaken returns it */
} VcDamageVars;
/* The quick spin: vcStartQuickSpin (from the rider's input, MachineGObj_StartQuickSpin's dir) or vcStartSpin (a spin
 * panel, vcCheckSpinPanel: frames common spin_panel_frames, dir = the panel's grGetSpinZoneParam), each entering
 * through vcActionQuickSpinTurn_Enter / vcActionSpinTurn_Enter (anim 0x41.. by dir and flags, vcSoundKind quick_spin)
 * with VcWork.quick_spin set. */
typedef struct VcQuickSpinVars {
    f32 frames;                         /* 0x1BA0: the spin length: 0 from the input, the panel's frames (raised by a new
                                         *  panel); vcActionSpinTurn_Anim counts it down and ends the spin below 0 at the anim's end */
    f32 anim_len;                       /* 0x1BA4: vcGetAnimFrames of the spin anim (vcActionQuickSpinTurn_Enter); vcActionQuickSpinTurn_Anim spawns the end effect
                                         *  common spin_end_effect_frames frames before it */
    s32 dir;                            /* 0x1BA8: the spin direction: -1 picks the first anim of each pair (vcGetSpinEndMotionId,
                                         *  vcActionQuickSpinTurn_Enter), the effects get dir != -1; MachineGObj_GetQuickSpinDir returns it */
    s32 start;                          /* 0x1BAC: 1 at each spin start; the rider's MachineGObj_ConsumePanelQuickSpinStart / MachineGObj_ConsumeMininadoQuickSpinStart / MachineGObj_ConsumeTornadoQuickSpinStart
                                         *  return and clear it */
    s32 brake_frames;                   /* 0x1BB0: common spin_brake_frames frames for an input spin (vcStartQuickSpin)
                                         *  and a plain panel spin (from_panel); vcActionSpinTurn_Phys counts down and
                                         *  brakes by common spin_brake (vcApplyBrake) on the ground */
    /* 0x1BB4 */
    u8 tornado : 1;                     /* 0x80: the rider holds Tornado (vcRiderHasTornado: copy_kind 9); no spin effect */
    u8 mininado : 1;                    /* 0x40: the rider holds the Mininado power-up (vcRiderHasMininado: RdWork.powerup_kind == 3): the spin uses its own
                                         *  anims / effects (vcGetSpinEndMotionId, vcRequestSpinTurnEffect 0x3A9AF,
                                         *  vcRequestSpinTurnEndEffect); MachineGObj_IsMininadoQuickSpin reports it */
    u8 from_input : 1;                  /* 0x20: started by vcStartQuickSpin (the rider's input) */
    u8 from_panel : 1;                  /* 0x10: a spin panel spin with neither tornado nor 0x40 (vcStartSpin) */
    u8 end_effect : 1;                  /* 0x08: the end effect was spawned (vcActionQuickSpinTurn_Anim) */
    u8 : 3;
} VcQuickSpinVars;

/* VcWork.attr (0x650): the machine's attribute block, HSD_ObjAlloc'd by vcAllocAttrStruct (0x1A4 bytes) and filled by the kind's
 * VcKindFuncs attr hook: vcCopyCommonAttributes (star: the class block VcKindStarAttr over 0x00..0xAC, the machine's VcDataStarAttr
 * handling block from 0xAC) or vcCopyCommonAttributesBike (wheel: VcKindWheelAttr over 0x00..0x1C, VcDataWheelAttr from 0x1C), then
 * scaled by vcApplyStarStatScaling / vcApplyBikeStatScaling.
 * the two families lay the block out differently (the wheel's handling block starts at 0x1C, and the same word means
 *  different things to the star code vcstar.c..vcstarwagon.c and the wheel code vcwheel.c..vcwheeljump.c) so
 *  VcAttr is a union of two views; the star units read `attr->star.*`, the wheel units `attr->wheel.*`.  Words neither family's code
 *  reads, or whose role is unsettled, keep their offset. Every access is f32 but wheel takeoff_ground_frames. */
/* the star view: 0x00..0xAC the star class block, from 0xAC the machine's handling block (karchipelago docs
 * machine-attributes: vcData.handling_attr is copied to attr + 0xAC).  karchipelago's handling names are taken only
 * where the star code confirms them (its turn / slip names for ground_accel..air_slip_turn_scale are not:
 * vcRotateDuringCharge reads air_turn_lo / air_turn_hi off contact and ground_turn_slow_speed..ground_turn_traction on
 * it). */
typedef struct VcStarAttr {
    f32 contact_accel[5];               /* 0x0000: the thrust by speed ratio (step 0.25) while ground_contact (vcStarApplyGroundThrust; the class block the
                                         *  kind's VcKindStarAttr copies) */
    u8 pad14[0x1C - 0x14];
    f32 speed_max;                      /* 0x001C: vcStarClampAccel clamps |vel + accel| to it (karchipelago: the class-wide speed cap) */
    f32 x20;                            /* 0x0020 */
    f32 x24;                            /* 0x0024 */
    f32 stop_speed;                     /* 0x0028: below it a machine with no ground_accel brakes by stop_brake while nothing pushes forward
                                         *  (vcStarApplyStopBrake: prev_fwd_accel_sum == 0) */
    f32 stop_brake;                     /* 0x002C: that brake (vcApplyBrake limit) */
    f32 rumble_speed;                   /* 0x0030: vcStarUpdateRumble starts the rumble at this speed or more (the wheel rumble_speed's twin) */
    f32 push_out_step;                  /* 0x0034: vcStarAdjustRideHeight's x (vcStarKeepRideHeight / vcStarSettleRideHeight): the most the sphere is
                                         *  pushed out of the ground per frame, depth^2 / it below it */
    f32 air_impulse_min;                /* 0x0038: vcStarApplyAirImpulse kicks only when -n . relative airflow reaches it */
    f32 x3C;                            /* 0x003C */
    f32 x40;                            /* 0x0040 */
    f32 x44;                            /* 0x0044 */
    u8 pad48[0x4C - 0x48];
    f32 x4C;                            /* 0x004C */
    f32 x50;                            /* 0x0050 */
    f32 star_rate_step;                            /* 0x0054: the star anim-rate step (vcStarUpdateChargeAnim) */
    f32 x58;                            /* 0x0058 */
    f32 x5C;                            /* 0x005C */
    f32 x60;                            /* 0x0060 */
    f32 skid_ef_z;                      /* 0x0064: the skid effect's (0x4EA8) Z offset in center_joint space (vcStarUpdateDriftEffect) */
    f32 probe_part_push;                /* 0x0068: off the ground: the moving ground part's push under probe_tri is scaled by it (vcStarApplyGroundPush; 1 on
                                         *  contact) */
    f32 probe_part_align;               /* 0x006C: off the ground: the Slerp of forward toward the part's direction (vcStarApplyGroundPush; 1 on contact) */
    f32 probe_conveyor_push;            /* 0x0070: off the ground: the conveyor push under probe_tri is scaled by it (vcStarApplyGroundPush; 1 on contact) */
    f32 var_thrust_step;                /* 0x0074: the thrust sum is taken down in these steps */
    f32 var_thrust_step_max;            /* 0x0078: ... at most this many per frame */
    f32 x7C;                            /* 0x007C */
    u8 pad80[0x84 - 0x80];
    f32 x84;                            /* 0x0084 */
    f32 x88;                            /* 0x0088 */
    f32 x8C;                            /* 0x008C */
    f32 x90;                            /* 0x0090 */
    f32 x94;                            /* 0x0094 */
    f32 x98;                            /* 0x0098 */
    f32 x9C;                            /* 0x009C */
    f32 xA0;                            /* 0x00A0 */
    f32 xA4;                            /* 0x00A4 */
    f32 xA8;                            /* 0x00A8 */
    f32 lift_ceiling;                   /* 0x00AC: VcWork.lift_max / lift_accum seed (vcStarInit); the Glide stat row scales it (karchipelago
                                         *  handling.lift_ceiling) */
    f32 ground_accel;                   /* 0x00B0: the ground thrust: thrust = vcCalcDragCoef(top_speed_ground, min(it, top speed)) (vcStarSetThrust /
                                         *  vcStarOnGrounded; air_accel's twin); the floor of the ground thrust
                                         *  (vcStarApplyGroundThrust) */
    f32 slip_accel_scale;               /* 0x00B4: off contact the ground thrust is scaled by lerp(1, it, slip angle / 90 deg) (vcStarApplyGroundThrust) */
    f32 air_turn_lo;                    /* 0x00B8: off contact the yaw per frame at full stick at speed ratio 0 (vcRotateDuringCharge: lerp(it, air_turn_hi,
                                         *  vcGetSpeedRatio)) */
    f32 air_turn_hi;                    /* 0x00BC: that yaw at speed ratio 1 */
    f32 air_side_brake;                 /* 0x00C0: off contact the sideways (off forward) velocity loses up to it per frame, times probe normal . up
                                         *  (vcStarApplyAirSideBrake) */
    f32 air_side_brake_slip;            /* 0x00C4: air_side_brake's scale at air_slip_angle (vcStarApplyAirSideBrake: lerp(1, it, slip / air_slip_angle)) */
    f32 air_slip_angle;                 /* 0x00C8: degrees: off contact, from this slip angle on the yaw is scaled by air_slip_turn_scale
                                         *  (vcRotateDuringCharge); the top of the air skid ramp (vcStarUpdateSkidLevel)
                                         *  and of vcStarApplyAirSideBrake's slip ratio */
    f32 air_slip_turn_scale;            /* 0x00CC: the yaw scale past air_slip_angle (vcRotateDuringCharge) */
    f32 push_sink;                      /* 0x00D0: off contact the push (charge) states lower the lift by it per frame (vcApplyLiftPush(-it): vcStar*Push_Phys;
                                         *  vcAddLift(-it) on a rail) */
    f32 lift_rise;                      /* 0x00D4: the lift regained per frame without a push (vcStarApplyLiftRise, vcAddLift in vcStarRailRun_Phys /
                                         *  vcStarRailChange_Phys) */
    f32 friction_slick[5];              /* 0x00D8: the ground friction by speed ratio (step 0.25) at ground_traction 0: vcStarApplyFriction takes up to
                                         *  lerp(friction_slick, friction, ground_traction) off the ground-plane
                                         *  velocity, vcStarApplyRailFriction off the rail speed */
    f32 friction[5];                    /* 0x00EC: that friction at ground_traction 1; five patch stat rows scale it */
    f32 friction_top_scale;             /* 0x0100: friction's scale at or over top_speed_ground (vcStarApplyFriction, vcStarApplyRailFriction) */
    f32 land_frames;                    /* 0x0104: friction is scaled by land_friction_scale while star.frame (contact frames) is below it (vcStarApplyFriction) */
    f32 land_friction_scale;            /* 0x0108: that scale (vcStarApplyFriction) */
    f32 contact_accel_slip;             /* 0x010C: the contact thrust at a 90-degree slip (vcStarApplyGroundThrust: lerp(contact_accel, it, slip / 90 deg)) */
    f32 friction_slip_scale;            /* 0x0110: friction's scale at a 90-degree slip (vcStarApplyFriction: lerp(1, it, slip / 90 deg)) */
    f32 x114;                           /* 0x0114: only scaled (the Turn stat row of vcApplyStarStatScaling) */
    f32 ground_turn_slow_speed;         /* 0x0118: on contact, up to this speed the yaw is ground_turn_slow (vcRotateDuringCharge) */
    f32 ground_turn_slow;               /* 0x011C: that yaw per frame at full stick */
    f32 ground_turn_lo;                 /* 0x0120: above ground_turn_slow_speed: lerp(it, ground_turn_hi, (speed - ground_turn_slow_speed) / top_speed_current)
                                         *  (vcRotateDuringCharge) */
    f32 ground_turn_hi;                 /* 0x0124: that yaw at top speed */
    f32 ground_turn_traction;           /* 0x0128: the ground yaw's scale at ground_traction 1 (vcRotateDuringCharge: lerp(1, it, ground_traction)) */
    f32 slope_cone_scale;               /* 0x012C: vcStarApplySlopeSpeedLoss (the run / landing Coll): the param slope_limit_pitch / slope_limit_roll slope cone's scale for vcIsInSlopeCone */
    f32 off_slope_speed_scale;          /* 0x0130: the speed kept when the attitude is outside that cone (vcStarApplySlopeSpeedLoss) */
    f32 up_align_rate;                  /* 0x0134: the Slerp of up toward the probe normal (gravity_up without one) per frame (vcStarAlignUp) */
    f32 snap_down_step;                 /* 0x0138: vcStarAdjustRideHeight's y: the most the machine is pulled down to the ground per frame
                                         *  (vcStarKeepRideHeight / vcStarSnapDownRideHeight /
                                         *  vcStarSettleRideHeight) */
    f32 accel_pitch;                    /* 0x013C: the model pitch per unit of forward move_accel (vcStarUpdateAccelPitch / vcStarLevelBody:
                                         *  -vcGetForwardAccel * it, clamped by pitch_max_up / pitch_max_down) */
    f32 lean_approach;                  /* 0x0140: handling.lean_approach, the model lean step factor (vcStarUpdateAccelPitch..vcStarLevelBody) */
    f32 lean_step_max;                  /* 0x0144: handling.lean_step_max, max lean step (degrees) toward a nonzero target */
    f32 lean_step_max_0;                /* 0x0148: handling.lean_step_max_0, max lean step (degrees) back to 0 */
    f32 pitch_max_down;                 /* 0x014C: handling.pitch_max_down, model pitch clamp (degrees, vcStarUpdateAccelPitch) */
    f32 pitch_max_up;                   /* 0x0150: handling.pitch_max_up, the other clamp (Boost stat row in vcApplyStarStatScaling) */
    f32 roll_max;                       /* 0x0154: handling.roll_max, model roll (degrees) per unit of stick (vcStarUpdateRoll) */
    f32 push_roll_scale;                /* 0x0158: the push states' model roll: roll_max * it at full stick (vcStarUpdatePushRoll, from vcStarRunPush_Phys /
                                         *  vcStarRunPushForward_Phys; vcStarUpdateRoll uses roll_max) */
    f32 probe_dist;                     /* 0x015C: the ground probe length below the sphere (vcProbeGround / vcUpdateProbeHit / vcStarAdjustRideHeight) */
    s32 fly_ramp_frames;                /* 0x0160: star: vcStarFly_Phys scales the air impulse by fly_frames / it until fly_frames passes it */
    f32 air_accel;                      /* 0x0164: the airborne thrust (vcStarSetThrust); handling.air_accel */
    f32 air_accel_fwd;                  /* 0x0168: air thrust scale, stick forward (vcStarApplyAirThrust); handling.air_accel_fwd */
    f32 air_accel_back;                 /* 0x016C: air thrust scale, stick back (vcStarApplyAirThrust); handling.air_accel_back */
    f32 air_impulse;                    /* 0x0170: vcStarApplyAirImpulse's kick scale; handling.air_impulse */
    f32 air_recover_len;                /* 0x0174: air_frames span of vcStarGetAirRecoverRatio / vcStarApplyAirThrust; handling.air_recover_len */
    f32 fly_push_sink;                  /* 0x0178: vcStarFlyPush_Phys: push_vel = gravity_dir * it (vcStarSetPushAlongGravity) */
    f32 air_bump_scale;                 /* 0x017C: off contact over a probe normal: vcUpdateBumpHeight's bump scale (vcStarUpdateBump) */
    f32 air_bump_step;                  /* 0x0180: that bump_height step limit per frame (vcStarUpdateBump) */
    f32 air_skid_angle;                 /* 0x0184: degrees: off contact the skid ramps from this slip angle to air_slip_angle (vcStarUpdateSkidLevel ->
                                         *  vcSetSkidLevel; on contact param skid_angle .. skid_speed_scale) */
    f32 air_skid_level;                 /* 0x0188: the skid_level at the top of that ramp (vcSetSkidLevel's s) */
    f32 air_skid_speed_scale;           /* 0x018C: its scale by the ground speed ratio (vcSetSkidLevel's t) */
    f32 star_rate_map;                           /* 0x0190: star_rate_map..anim_rate_speed the star speed -> anim-rate map (vcStarAnimThink) */
    f32 anim_rate_min;                  /* 0x0194: the star anim rate at or below anim_rate_speed (vcStarAnimThink) */
    f32 anim_rate_max;                  /* 0x0198: the cap of that rate (vcStarAnimThink) */
    f32 anim_rate_speed;                /* 0x019C: the speed the rate map starts from (vcStarAnimThink: (|vel| - it) / top_speed_current lerps anim_rate_min ->
                                         *  star_rate_map) */
    f32 star_rate_decay;                           /* 0x01A0: the star anim-rate decay (vcStarUpdateChargeAnim) */
} VcStarAttr;
/* the wheel view: 0x00..0x1C the wheel class block, from 0x1C the machine's handling block (VcDataWheelAttr); names
 * from the wheel physics vcwheel.c / vcwheelmove.c (karchipelago's bike stat table agrees on the Turn rows 0x74 ..
 * 0xA0). */
typedef struct VcWheelAttr {
    f32 rumble_speed;                   /* 0x0000: charging on the ground at this speed or more starts the rumble (vcWheelThink; the star rumble_speed's twin)
                                         *  */
    f32 bump_heights[6];                /* 0x0004: added to bump_height one per frame while skidding (vcWheelUpdateSkidBump: wheel.bump_step) */
    f32 wheel_radius;                   /* 0x001C: spin = speed / (2 pi it) (vcAdjustAttributesBike spin_max, vcWheelAddAccel, vcWheelSpinUp,
                                         *  vcWheelCalcTireGrip ..); the first word of the wheel handling block
                                         *  (VcDataWheelAttr) */
    f32 accel_curve[11];                /* 0x0020: the drive by spin ratio (step 0.1): vcWheelGetAccel samples it at spin / spin_max, the thrust takes the
                                         *  sample at 1 (vcWheelGetMaxAccel / vcWheelSetGroundThrust); the Boost / Top
                                         *  Speed / Weight rows scale [0..9] */
    f32 drive_lean_scale;               /* 0x004C: the drive's scale at a full lean (vcWheelApplyGroundThrust: lerp(1, it, lean / wheel.charge_steer_max)) */
    f32 var_push_accel;                 /* 0x0050: the RunPush drive at slip angle 0 */
    f32 var_push_accel_slip;                            /* 0x0054: vcWheelApplyPushThrust lerps var_push_accel .. it by the slip angle / 90 deg */
    f32 traction_bonus;                 /* 0x0058: added to ground_traction, capped at 1, for the grip limits (vcWheelGetTraction) */
    f32 ground_friction_scale;          /* 0x005C: vcWheelApplyGroundFriction brakes the wheel by VcWork.ground_friction * it (vcApplyBrake; the wheel run / push phys) */
    f32 speed_max;                      /* 0x0060: vcWheelClampAccel clamps |vel + accel| to it (the star speed_max's twin) */
    f32 probe_dist;                     /* 0x0064: the ground probe length along -ground_normal (vcWheelKeepOnGround -> vcWheelSnapToGround; the star probe_dist's twin) */
    f32 ground_impact_decay;            /* 0x0068: taken off wheel.ground_impact per frame while it is over 0.0405 (vcWheelUpdateLandUpright) */
    f32 land_upright_rate;              /* 0x006C: while wheel.ground_impact is over 0.0405, up turns toward ground_normal by angle * it per frame
                                         *  (vcWheelUpdateLandUpright) */
    f32 land_upright_step;              /* 0x0070: degrees: that turn's limit per frame (vcWheelUpdateLandUpright) */
    f32 steer_rate_lo;                  /* 0x0074: degrees: wheel.steer's change per frame toward the stick at speed ratio 0 (vcWheelUpdateSteer: lerp(it,
                                         *  steer_rate_hi, vcGetSpeedRatio)) */
    f32 steer_rate_hi;                  /* 0x0078: that rate at speed ratio 1 */
    f32 steer_max;                      /* 0x007C: degrees: wheel.steer's limit at full stick (vcWheelUpdateSteer) */
    u8 pad80[0x4];
    f32 steer_return_lo;                /* 0x0084: degrees: wheel.steer's return toward 0 per frame at speed ratio 0 (vcWheelUpdateSteer) */
    f32 steer_return_hi;                /* 0x0088: that return at speed ratio 1 */
    f32 steer_return_angle;             /* 0x008C: degrees: the return added at a 90-degree steer (vcWheelUpdateSteer: |steer| / (pi / 2) * it) */
    f32 steer_charge_scale;             /* 0x0090: steer_max's scale while charge_held (vcWheelUpdateSteer); wheel.charge_steer_max = steer_max * it
                                         *  (vcWheelInit) */
    f32 turn_scale_lo;                  /* 0x0094: the yaw per radian of wheel.steer at speed ratio 0 (vcWheelApplySteerTurn: lerp(it, turn_scale_hi,
                                         *  vcGetSpeedRatio)) */
    f32 turn_scale_hi;                  /* 0x0098: that yaw scale at speed ratio 1 */
    f32 turn_scale_charge;              /* 0x009C: its scale while charge_held (vcWheelApplySteerTurn) */
    f32 turn_scale_slip;                /* 0x00A0: its scale at a 90-degree slip (vcWheelApplySteerTurn: lerp(1, it, slip / 90 deg)) */
    f32 turn_slow_speed;                /* 0x00A4: up to this speed the yaw scale is turn_scale_slow (vcWheelApplySteerTurn) */
    f32 turn_scale_slow;                /* 0x00A8: that yaw scale */
    f32 steer_side_scale;               /* 0x00AC: the sideways velocity wheel.steer adds: speed * steer / (pi / 2) * it (vcWheelApplySideGrip) */
    f32 grip;                           /* 0x00B0: the tyre's grip limit (vcWheelCalcTireGrip: past it * x * traction the force slips) */
    f32 slide_grip;                     /* 0x00B4: the force the tyre still passes while slipping (vcWheelCalcTireGrip) */
    f32 grip_charge;                    /* 0x00B8: grip while charge_held (vcWheelCalcTireGrip) */
    f32 skid_max;                       /* 0x00BC: the cap of the slip excess, wheel.skid_level (vcWheelCalcTireGrip) */
    f32 var_skid_spin_scale;                            /* 0x00C0: vcWheelCalcTireGrip: while slipping with the drive past its target, it scales the force taken off the spin (role unsettled) */
    f32 side_grip;                      /* 0x00C4: the sideways velocity lost per frame, at no lean (vcWheelApplySideGrip: lerp(it, side_grip_lean, lean /
                                         *  wheel.charge_steer_max) * traction) */
    f32 side_grip_lean;                 /* 0x00C8: that loss at a full lean */
    f32 side_grip_charge;               /* 0x00CC: its scale while charge_held (vcWheelApplySideGrip) */
    f32 brake_slick[5];                 /* 0x00D0: the brake by speed ratio (step 0.25) at ground_traction 0: the charge_held drive vcWheelApplyBrake and the
                                         *  rail vcWheelApplyRailBrake slow the wheel by lerp(brake_slick, brake,
                                         *  ground_traction) */
    f32 brake[5];                       /* 0x00E4: that brake at ground_traction 1 (also the charging spin loss of vcWheelUpdateAirSpin) */
    f32 brake_slip_scale;               /* 0x00F8: the brake's scale at a 90-degree slip (vcWheelApplyBrake) */
    f32 air_accel;                      /* 0x00FC: the airborne thrust (vcWheelSetAirThrust / vcWheelSetThrust; the star air_accel's role) */
    f32 gravity_scale;                  /* 0x0100: vcWheelApplyGravity adds the gravity accel times it (vcWheelJump_Phys / JumpPush / FallDeath) */
    f32 jump_push_sink;                 /* 0x0104: vcWheelJumpPush_Phys: push_vel = gravity_dir * it (the star fly_push_sink's twin) */
    f32 land_grip;                      /* 0x0108: the landing drive's grip scale at no lean (vcWheelApplyPerfectLandThrust: lerp(it, land_grip_lean, lean /
                                         *  wheel.charge_steer_max) -> vcWheelApplyLandThrust; vcWheelApplyLanding
                                         *  uses it alone) */
    f32 land_grip_lean;                 /* 0x010C: that scale at a full lean */
    f32 surface_ef_dist_scale;                           /* vcUpdateGroundSurfaceEffectScaled (run, drop and rail states): VcWork.surface_ef_dist drops by |move_delta| * it; 0x0110: vcWheelUpdateGroundSurfaceEffect's vcUpdateGroundSurfaceEffectScaled argument (the surface effects) */
    u32 takeoff_ground_frames;          /* 0x0114: frames on the ground before leaving it kicks a takeoff (vcWheelJump_CheckEnter ->
                                         *  vcWheelJump_EnterWithTakeoff, vcTakeoff(p, 1); else
                                         *  vcWheelJump_Enter) */
    f32 takeoff_tilt_max;               /* 0x0118: degrees: the sideways tilt of the last ground normal that still allows that takeoff (vcWheelJump_CheckEnter) */
    f32 skid_ef_interval;               /* 0x011C: wheel.skid_ef_accum sums wheel.skid_level; at it the skid effect 0x4EAC spawns (vcWheelUpdateSkidEffect) */
    f32 rumble_skid_level;                   /* 0x0120: vcWheelThink: wheel.skid_level at or over it starts the rumble (vcStartRumble, wheel.rumble_on); rumble_speed's twin */
} VcWheelAttr;
typedef union VcAttr {
    VcStarAttr star;
    VcWheelAttr wheel;
} VcAttr;

/* a machine state's callbacks, copied from the state table row (vcstate.h) and called with the machine's own work by
 * vcAnim / vcInput / vcPhysics / vcEnvCollThink (machine.c vcAnimThink..: cb.anim(p)). */
struct VcWork;
struct HitObject; /* game/hitcoll.h */
struct MpColl; /* game/mpcoll.h */
struct HSD_GObj;
typedef void (*VcWorkFn)(struct VcWork*);
typedef struct VcStateCallbacks {
    VcWorkFn anim;                      /* 0x0BD4 */
    VcWorkFn input;                     /* 0x0BD8 */
    VcWorkFn phys;                      /* 0x0BDC */
    VcWorkFn coll;                      /* 0x0BE0 */
} VcStateCallbacks;
/* a row of the VcWork.common_actions (common, vcCommon_ActionTable from vcInitWork) / kind_actions (kind,
 * VcKindFuncs.actions) action tables: vcSetAction picks row [action] (kind_actions from action 0xE on) and copies it
 * into the work. */
typedef struct VcActionRow {
    s32 anim;                           /* the motion2 motion id unless the caller passes one */
    s32 atk_id;                         /* 0x4: the action's attack id -> VcWork.action_atk_id (vcSetAction) */
    VcWorkFn anim_pre_cb;               /* 0x8: vcSetAction copies it to VcWork.anim_pre_cb */
    VcWorkFn input_pre_cb;              /* 0xC: -> VcWork.input_pre_cb */
    VcWorkFn phys_pre_cb;               /* 0x10: -> VcWork.phys_pre_cb */
} VcActionRow;
/* one row of a machine state table (VcWork.common_states common / kind_states kind rows, 0x18 bytes, e.g.
 * vcStar_StateTable): Machine_ActionStateChange takes the anim id from it (unless the caller passes one), copies atk_id
 * to VcWork.state_atk_id and the four callbacks to VcWork.cb. */
typedef struct VcStateRow {
    s32 anim;
    s32 atk_id;                         /* 0x4: the state's attack id -> VcWork.state_atk_id (Machine_ActionStateChange; = RdStateRow.atk_id) */
    VcStateCallbacks cb;
} VcStateRow; /* size 0x18 */

/* the machine data (VcWork.data = stc_vcDataLookup[kind][machine_kind]); the hurt table has the ItData / EmData row
 * layout, but sits at 0x8 here. */
/* the machine's display-group table (VcModelDesc 0x0C; VcDispGroups.group_desc points here): rdwork.h's PartsVisDesc with
 * 6 channels: group_num display groups, and per channel a table of group_num RdDispEntry (or NULL) */
typedef struct VcPartsVisDesc {
    s32 group_num;
    struct RdDispEntry* channel[6];
} VcPartsVisDesc;
typedef struct VcModelDesc {
    struct HSD_Joint* joint_desc;               /* 0x00: the model's joint tree (Machine_Create: VcWork.joint_desc = it, HSD_JObjLoadJoint) */
    struct HSD_MatAnimJoint* matanim;          /* 0x04: the model's material animation (vcInitMatAnimFrame: HSD_JObjAddAnimAll's mjoint) */
    u8 joint_num;                              /* 0x08: the VcWork.joints entry count (vcwheel.c loops) */
    u8 pad9[0xC - 0x9];
    VcPartsVisDesc disp_groups;         /* 0x0C: the display-group table (VcWork.model_groups.group_desc points here, vcInitDisplayGroups) */
    void* var_shadow_joint;                          /* 0x28: the shadow's joint desc: SimpleShadow_CreateGObj(it) (vcCreateShadow; its definer
                                         * takes void* desc, NULL = the default joint); vcUpdateShadowSizeAndVis scales the volume when set */
} VcModelDesc;
/* VcWork.model_groups, the machine's display-group block (RdWork's RdModelGroups with 6 channels: vcInitDisplayGroups
 * inits it, vcHideDisplayGroupChannel hides channel ch's DObjs of the dobjs table); VcWork.disp_group[group] as
 * RdDispGroupState (req, cur). */
/* VcWork.dobjs: the model's DObj list (count, then the list: vcAllocJoints allocates it from vc_dobj_alloc_data,
 * vcInitJointsAndDObjs fills it in JObj tree order, vcHideDisplayGroupChannel takes &dobjs); the machine copy of
 * RdModelDObjs */
typedef struct VcModelDObjs {
    s32 count;                          /* 0x0: the number of DObjs (vcInitJointsAndDObjs) */
    struct HSD_DObj** list;             /* 0x4: every DObj of the model, in JObj tree order */
} VcModelDObjs;
typedef struct VcDispGroups {
    VcPartsVisDesc* group_desc;         /* 0x0: &data->model->disp_groups: the group count, then channel ch's RdDispEntry table (vcSetDisplayChannelVisible); as
                                         *  RdModelGroups.group_desc */
    u8 channel_shown[6];                /* 0x4: as RdModelGroups.channel_shown: 1 for every channel at init (vcInitDisplayGroups); vcSetDisplayChannelVisible
                                         *  shows a channel only while clear, hides it only while set */
} VcDispGroups; /* size 0xC */
typedef struct VcDispGroupState {
    s8 req;                             /* the requested state (vcRequestDisplayGroup) */
    s8 cur;                             /* the state applied (vcSetDisplayGroupState; vcApplyDirtyDisplayGroups re-applies req where they differ) */
} VcDispGroupState;
typedef struct VcHurtDesc {
    s32 joint;                          /* 0x00: VcWork.joints entry index (8-byte entries) */
    HitDesc desc;                       /* 0x04: clobject_SetSegmentDesc's desc */
} VcHurtDesc; /* size 0x18 */
typedef struct VcHurtTable {
    VcHurtDesc* descs;                  /* 0x0 */
    s32 count;                          /* 0x4: the hurt segment count (vcInitHurtData's collision handle size) */
} VcHurtTable;
/* the environment-collision sphere description (vcInitEnvSpheres: mpInitSphere / SetSphereRoughCheckVectors) */
typedef struct VcSphereDesc {
    f32 solo_size;                             /* 0x00: the sphere size without a rider (vcInitEnvSpheres), and the radius_end mpUpdateSweptSphereSegment gets in the ground / air collision */
    Vec3 offset;                              /* 0x04: vcInitEnvSpheres: both env spheres' offset in the machine frame (mpInitSphere's local_pos); as WnSphereDesc.offset */
    Vec3 rough_pos[3];                   /* 0x10: the three rough-check points in the machine frame: MpCollSphere.rough[i].pos (mpSetSphereRoughCheckVectors);
                                         *  mplib.h asserts "0 <= roughChkId && roughChkId < Mp_SphereRough_Num" on
                                         *  their index */
    s32 has_sphere2;                            /* 0x34: != 0: a second sphere handle (VcWork.env_sphere2, vcAllocEnvSpheres) */
} VcSphereDesc;
/* one animation entry of the family description (VcData.star / VcData.wheel): the star init vcStarInitAnims /
 * vcStarInitDashAnims read six, the wheel init vcWheelInitAnims four, one per VcAnimSet (star.anim_set[k],
 * wheel.anim_set[k]); both words go to vcAddJointAnims (figatree its joint-animation description, matanim
 * HSD_JObjAddAnim's material-animation argument). */
/* figatree is a figatree (game/lbanim.h, Melee lb/lbanim.h FigaTree: type, flags, frames at 0x8, per-joint track counts
 * at 0xC ending in -1, 12-byte tracks at 0x10): lbAnim_GetFrames returns its frames (lbAnim_8001E8F8), vcAddJointAnims
 * hands it to lbAnim_AddTracks (lbAnim_8001E6D8: AObj flags from 0x4, end frame from 0x8). matanim goes to
 * HSD_JObjAddAnim's matanim argument. */
struct FigaTree;
struct HSD_MatAnimJoint;
typedef struct VcAnimDesc {
    struct FigaTree* figatree;          /* 0x0 */
    struct HSD_MatAnimJoint* matanim;   /* 0x4 */
} VcAnimDesc;
/* the slots of VcStarDesc.anim[] and VcStarWork.anim_set[]. Loop / Dash / Charge / Nora are the developers' words: the
 * star archives' unresolved externs VclStarFormula_TopN_ACTION_Loop_cmpatree / _Charge_cmpatree / _Nora_cmpatree sit at
 * desc +0x00 / +0x20 / +0x28 (anim[0] / [4] / [5].figatree) and VclStarDragoon_TopN_ACTION_Dash_matanim_joint at +0x14
 * (anim[2].matanim). Loop is the always-on anim, Dash the looped anim_phase 2 between the once-played START (phase 1,
 * start_sfx) and END (phase 3, end_sfx) anims, Charge follows charge_anim_level, Nora is the riderless machine's anim
 * ("nora": SFX_vehicle_nora_takeoff). */
typedef enum VcStarAnim {
    VCSTARANIM_LOOP = 0,
    VCSTARANIM_START = 1,
    VCSTARANIM_DASH = 2,
    VCSTARANIM_END = 3,
    VCSTARANIM_CHARGE = 4,
    VCSTARANIM_NORA = 5
} VcStarAnim;
/* VcData +0x18 of a star (kind 0): the anims, effect ids (-1 = none; vcstar.c
 * vcStarUpdateBodyEffects..vcStarUpdateBoostEffect) with their joint indexes effect_joint, and the vcPlaySFX ids
 * start_sfx / end_sfx (vcStarThink). */
typedef struct VcStarDesc {
    VcAnimDesc anim[6];                 /* 0x00: indexed by VcStarAnim */
    s32 effect1;                        /* 0x30: kept at the three effect_joint (vcStarUpdateBodyEffects) */
    s32 effect2;                        /* 0x34: kept at the three effect_joint (vcStarUpdateBodyEffects) */
    s32 emit_effect1;                   /* 0x38: spawned every emit_interval1 frames (vcStarEmitEffects) */
    s32 emit_effect2;                   /* 0x3C: spawned every emit_interval2 frames (vcStarEmitEffects) */
    s32 boost_effect[3];                /* 0x40: spawned at the three effect_joint into VcStarWork.boost_handle while a dash zone or the charge boost
                                         *  accelerates the star (vcStarUpdateBoostEffect: dash_applied ||
                                         *  boost_applied; vcStarStartBoostEffect); the twin of
                                         *  VcWheelDesc.boost_particle */
    s32 effect_joint[3];                /* 0x4C: VcWork.joints indexes */
    s32 effect_off;                     /* 0x58: flags: effect1 / effect2 off normally (1), while charging (2), with boost_effect_on (4)
                                         *  (vcStarUpdateBodyEffects) */
    f32 emit_interval1[3];              /* 0x5C: per case: normal, charging, boost_effect_on (vcStarEmitEffects) */
    f32 emit_interval2[3];              /* 0x68: per case, as emit_interval1 */
    SfxId start_sfx;                      /* 0x74: vcPlaySFX id at anim_phase 1 (vcStarThink) */
    SfxId end_sfx;                        /* 0x78: vcPlaySFX id at anim_phase 3 (vcStarThink) */
} VcStarDesc;
/* VcData +0x18 of a wheel (kind 1): the anims, effect ids cruise_particle / boost_particle (-1 = none) with the joint
 * indexes particle_bone and the frame thresholds emit_frame1..charge_emit_frame2 (vcwheel.c vcWheelStartBoostEffect /
 * vcWheelThink). */
typedef struct VcWheelDesc {
    VcAnimDesc anim[4];                 /* 0x00 */
    s32 cruise_particle;                /* 0x20: karchipelago vcAnimationWheel.cruise_particle (docs/particle-system.md:
                                         *  the cruise generator, emitted on a timer by vcWheelThink): spawned at
                                         *  particle_bone[0..1] at emit_frame1 and at [2..3] at emit_frame2 */
    s32 boost_particle;                 /* 0x24: the doc's boost generator, spawned at all four particle_bone by
                                         *  vcWheelStartBoostEffect (handles in VcWheelWork.boost_handle, polled by vcWheelThink) */
    s32 particle_bone[4];               /* 0x28: vcAnimationWheel.particle_bone: VcWork.joints indexes (-1 = none) */
    f32 emit_frame1;                    /* 0x38: VcWheelWork.emit_timer value of the first cruise emit (not charging) */
    f32 emit_frame2;                    /* 0x3C: the second emit; the timer restarts there (not charging) */
    f32 charge_emit_frame1;             /* 0x40: emit_frame1 while charging */
    f32 charge_emit_frame2;             /* 0x44: emit_frame2 while charging */
} VcWheelDesc;
/* VcData.attr: the machine's VcAttr part (VcKindStarAttr / VcKindWheelAttr are the kind's head before it). */
typedef struct VcDataStarAttr { u8 data[0xF8]; } VcDataStarAttr;    /* attr 0xAC..0x1A4 */
typedef struct VcDataWheelAttr { s32 data[66]; } VcDataWheelAttr;  /* attr 0x1C..0x124 */
/* VcWork.param (0x460..0x64F, 0x1F0 bytes): the machine params, vcGetParam(vp) in HAL's asserts; copied whole
 * from VcData.param by vcInitParam / vcUpdateParam / vcReloadParam. */
typedef struct VcParam {
    s32 rider_sit_bone_idx;             /* 0x0460: the VcWork.joints joint the rider sits on (MachineGObj_GetSitUp: its Y axis; hoshi vcData.attr) */
    s32 var_view_scale_joint;           /* 0x0464: the joint whose Y scale follows the view angle, -1 = none */
    f32 model_scale;                    /* 0x0468: the model scale (model_scale * param.model_scale to JObj_SetOrientationMtx; hoshi vcData.attr.scale, karchipelago docs model_scale) */
    f32 weight;               /* 0x046C: the machine's weight: times gravity it is the push on moving ground, it weighs
                                         * the two sides of a bump, scales the head-on / candy / boost hits and the
                                         * crash gravity, and is scaled by the Weight, Glide and Defense stats; the
                                         * radii are separate values */
    f32 cam_sphere_radius;              /* 0x0470: the in_view sphere radius (vcIsInView: lbcamera_IsSphereVisible(cobj,
                                         * &center, it); vcGetDisplayChannel's camera distance; the camera node's
                                         * cam_sphere_radius via MachineGObj_GetCamSphereRadius) =
                                         * RdWork.cam_sphere_radius twin */
    f32 shadow_size;                    /* 0x0474: the shadow volume's size (vcUpdateShadowSizeAndVis: the slope stretch
                                         * len / sin + len / tan, the extents without a model var_shadow_joint; =
                                         * RdWork.shadow_size) */
    f32 shadow_min_scale_z;             /* 0x0478: vcUpdateShadowSizeAndVis: floor of the volume's z scale (|dir . forward|) */
    f32 shadow_min_scale_x;             /* 0x047C: vcUpdateShadowSizeAndVis: floor of the volume's x scale */
    f32 var_shadow_tilt_scale;                           /* 0x0480: vcUpdateShadowSizeAndVis */
    Vec3 arrow_offset;                  /* 0x0484: the arrow child joint's translate (vcSetArrowParent: + local_center when add) */
    f32 channel1_size;                  /* 0x0490: vcGetDisplayChannel (the display channel): channel 0 while the cam
                                         * sphere's projected size is above it (= RdWork.channel1_size) */
    f32 channel2_size;                  /* 0x0494: ... channel 1 while above this, else channel 2 (= RdWork.channel2_size) */
    f32 knockback_scale;                /* 0x0498: knockback_vel = hit dir * amount * it (vcdamage.c) */
    f32 knockback_decay;                /* 0x049C: taken off |knockback_vel| each frame (vcDecayKnockbackVel) */
    f32 hit_speed_loss;                 /* 0x04A0: vcApplyHitSpeedLoss (the hit reaction vcEnterDamage): |vel| loses it * defense * VcWork.damage_brake_scale at once */
    f32 damage_brake;                   /* 0x04A4: vcApplyDamageBrake (the damage states' phys): brakes by it * defense * VcWork.damage_brake_scale (vcApplyBrake) */
    f32 slope_limit_pitch;              /* 0x04A8: the steepest ground (degrees) the machine stays on when the slope tilts along base_forward: the slope cone of
                                         *  vcmap.c (vcIsInSlopeCone, vcIsSlopeWithinLimits, vcGroundEnvColl
                                         *  ..) allows |forward . n| * (it - slope_limit_roll) + slope_limit_roll */
    f32 slope_limit_roll;               /* 0x04AC: ... and when it tilts sideways */
    s32 charge_full_duration;           /* 0x04B0 */
    s32 charge_cooldown_duration;       /* 0x04B4 */
    f32 trail_radius;                   /* 0x04B8: the airflow trail segment's radius (vcSpawnAirflowTrail) */
    f32 trail_back;                     /* 0x04BC: how far behind the machine a segment starts (vcSpawnAirflowTrail) */
    s32 trail_fade_time;                /* 0x04C0: a segment's lifetime in frames (AirflowData.fade_timer) */
    f32 trail_strength_scale;           /* 0x04C4: speed -> segment strength (vcSpawnAirflowTrail) */
    s32 trail_effect;                   /* 0x04C8: the effect spawned as trail_ef_accum passes common trail_ef_step (vcUpdateEffects) */
    f32 hp_max;                         /* 0x04CC: vcdevice.c:271 `damage <= vcGetParam(vp)->hp_max` reads it here (vcUpdateZoneContacts) */
    f32 headon_scale;                   /* 0x04D0: the head-on hitbox (coll slot 3, center_joint) HitInit.scale (vcInitHeadOnHitColl) */
    f32 headon_offset;                  /* 0x04D4: its HitInit.offset.z, the reach ahead of center along forward / the motion (vcUpdateHeadOnHitColl) */
    f32 headon_damage;                  /* 0x04D8: its init.damage = weight * it each frame (vcUpdateHeadOnHitColl) */
    f32 headon_damage_scale;            /* 0x04DC: its HitInit.damage_scale (* 24.685715, vcInitHeadOnHitColl) */
    f32 headon_amount;                  /* 0x04E0: its init.amount = weight * it each frame (vcUpdateHeadOnHitColl) */
    f32 headon_amount_scale;            /* 0x04E4: its HitInit.amount_scale (* 24.685715, vcInitHeadOnHitColl) */
    f32 offense;                        /* 0x04E8: the Offense stat: scaled only by patch stat 6 (vcApplyStarStatScaling
                                         * lv6; hoshi PATCHKIND_OFFENSE); HitObject.offense = K * it
                                         * (vcApplyOffenseDefense, vcGetOffense) */
    f32 defense;                        /* 0x04EC: the Defense stat: scaled by patch stats 0 / 5 / 7 (lv7 = hoshi
                                         * PATCHKIND_DEFENSE), capped at common defense_max (vcUpdateParam,
                                         * vcReloadParam); HitObject.defense (vcInitHurtData) */
    f32 top_speed_ground;               /* 0x04F0 */
    f32 slope_speed_up;                 /* 0x04F4: thrust bonus facing uphill (vcStarApplyGroundThrust); karchipelago docs vcAttributes.slope_speed_up */
    f32 slope_speed_down;               /* 0x04F8: (2 - it) facing downhill (vcStarApplyGroundThrust); vcAttributes.slope_speed_down */
    f32 charge_rate;                    /* 0x04FC: vcIncrementCharge lerps charge_rate .. charge_rate_turning by the slip angle / 180 deg; the push states without it add charge_rate */
    f32 charge_rate_turning;            /* 0x0500 */
    f32 charge_deplete_rate;            /* 0x0504: taken off the charge by vcDepleteCharge (vcApplyChargeBoost, vcUpdateBoostGain, vcReady_Phys) */
    f32 boost_gain[11];                 /* 0x0508: the charge-release boost per 0.1 of charge [karchipelago docs]; an 11-sample table over 0..1 (step 0.1: lbvector_LerpFloatTableSample in vcmove.c) */
    f32 boost_align;                    /* 0x0534: at a boost start the velocity turns onto forward by this share
                                         * (vcUpdateBoostGain: lerp of forward * |v| * it and v * (1 - it)) */
    f32 boost_gain_any;                 /* 0x0538: scales the boost_gain sample (vcApplyChargeBoost) */
    f32 boost_gain_sliding;             /* 0x053C: the boost scale when turned past the limit (boost_gain_any upright; vcApplyChargeBoost) */
    f32 ground_grip;                    /* 0x0540: -> VcWork.ground_grip */
    f32 push_grip;                      /* 0x0544: the side grip of the run-push states (vcApplyPushDrag =
                                         * vcApplyGroundDrag with it for ground_grip: vcStarRunPush_Phys,
                                         * vcStarRunPushForward_Phys and their wheel twins) */
    f32 pitch_rate;                     /* 0x0548: vcUpdatePitch: the share of (target - pitch) taken per frame */
    f32 pitch_speed;                    /* 0x054C: vcUpdatePitch: the max pitch step (degrees) per frame at rest */
    f32 pitch_speed_top;                /* 0x0550: vcUpdatePitch: pitch_speed multiplier at top speed (lerped by vcGetSpeedRatio) */
    f32 air_pitch_up;                   /* 0x0554: vcUpdatePitch off the ground: the pitch (degrees) at full stick back, less the nose-up angle */
    f32 air_pitch_down;                 /* 0x0558: vcUpdatePitch off the ground: the pitch (degrees) at full stick forward */
    f32 ground_pitch_up;                /* 0x055C: vcUpdatePitch with ground_contact: air_pitch_up's role */
    f32 ground_pitch_down;              /* 0x0560: vcUpdatePitch with ground_contact: air_pitch_down's role */
    f32 over_top_speed_scale;           /* 0x0564: below 1: the share of the forward air speed above top_speed_current
                                         * the forward drag counts (vcCalcForwardDrag, vcApplyAirDrag) */
    f32 candy_scale;                    /* 0x0568: the Candy hitbox (coll slot 2, center) HitInit.scale (vcInitCandyHitColl) */
    f32 candy_damage;                   /* 0x056C: its init.damage = weight * it while candy (vcUpdateCandyHitColl) */
    f32 candy_damage_scale;             /* 0x0570: its HitInit.damage_scale (* 24.685715, vcInitCandyHitColl) */
    f32 candy_amount;                   /* 0x0574: its init.amount = weight * it while candy (vcUpdateCandyHitColl) */
    f32 candy_amount_scale;             /* 0x0578: its HitInit.amount_scale (* 24.685715, vcInitCandyHitColl) */
    f32 boost_hit_scale;                /* 0x057C: the boost hitbox (coll slot 1, center_joint) HitInit.scale (vcInitBoostHitColl) */
    f32 boost_hit_offset;               /* 0x0580: its HitInit.offset.z (vcInitBoostHitColl) */
    f32 boost_hit_damage;               /* 0x0584: its init.damage = weight * it while boost_hit_frames (vcUpdateBoostHitColl) */
    f32 boost_hit_damage_scale;         /* 0x0588: its HitInit.damage_scale (* 24.685715, vcInitBoostHitColl) */
    f32 boost_hit_amount;               /* 0x058C: its init.amount = weight * it while boost_hit_frames (vcUpdateBoostHitColl) */
    f32 boost_hit_amount_scale;         /* 0x0590: its HitInit.amount_scale (* 24.685715, vcInitBoostHitColl) */
    f32 ef_scale;                       /* 0x0594: the machine's body effects' scale (efRequest &it: takeoff 0x27C2
                                         * vcTakeoff, quick spin 0x3A99A vcRequestSpinTurnEffect /
                                         * vcRequestSpinTurnEndEffect, 0x4E96 vcRequestLandingEffect) */
    f32 slope_turn_rate;                /* 0x0598: vcTurnDownhill: the heading turns toward the downhill direction by
                                         * angle * slope^2 * it (the ground normal's part across gravity; vcstarmove.c,
                                         * vcwheelmove.c) */
    f32 takeoff_speed;                  /* 0x059C: + speed * takeoff_speed_gain (vcTakeoff); karchipelago docs vcAttributes.takeoff_speed (+0x13C) */
    f32 takeoff_speed_gain;             /* 0x05A0: the takeoff kick adds ground speed ratio * it to takeoff_speed (vcTakeoff) */
    f32 var_takeoff_align_down;                           /* 0x05A4 */
    f32 var_takeoff_align_up;                           /* 0x05A8 */
    f32 top_speed_air;                  /* 0x05AC */
    f32 air_grip;                       /* 0x05B0: -> VcWork.air_grip */
    f32 upright_rate;                   /* 0x05B4: the share of the angle up turns toward gravity_up per frame (vcUpright, vcUprightKeepHeading) */
    f32 upright_speed;                  /* 0x05B8: the max turn (degrees) per frame of that (vcUpright, vcUprightKeepHeading) */
    f32 var_drag_ref_speed;             /* 0x05BC: the speed the start-up drag coefficient is taken for */
    f32 fly_charge_rate;                /* 0x05C0: vcStarFly_Phys adds it to the charge each frame (vcAddChargeInAir: no full timer, no charge loop) */
    f32 land_slope_scale;               /* 0x05C4: scales the slope limits for the landing test (vcIsLandableSlope(p, it): vcCheckLanding; vcUpdateLandSteep blends it) */
    f32 drop_speed1;                    /* 0x05C8: drop_level 1 from this impact speed (vcDrop_Enter) */
    f32 drop_speed2;                    /* 0x05CC: drop_level 2 from this impact speed (vcDrop_Enter) */
    f32 drop_bounce;                    /* 0x05D0: the drop state's bounce off the ground: vcBounceOffGround(p, (1 - frame / anim_len) * it) (vcDrop_BounceOffGround) */
    f32 glide_up_speed;                 /* 0x05D4: the max pitch step (degrees) per frame with the stick back
                                         * (vcUpdateGlidePitch) [karchipelago machine-attributes glide_up_speed] */
    f32 glide_up_amount;                /* 0x05D8: the pitch (degrees) at full stick back (vcSteerGlidePitch -> vcUpdateGlidePitch) [glide_up_amount] */
    f32 glide_down_speed;               /* 0x05DC: the max pitch step (degrees) per frame with the stick forward (vcUpdateGlidePitch) [glide_down_speed] */
    f32 glide_down_amount;              /* 0x05E0: the pitch (degrees) at full stick forward (vcSteerGlidePitch) [glide_down_amount] */
    f32 glide_pitch_rate;               /* 0x05E4: vcUpdateGlidePitch: the share of (target - pitch) taken per frame */
    f32 glide_return_speed;             /* 0x05E8: vcUpdateGlidePitch: the max pitch step (degrees) back toward 0 without stick */
    f32 roll_amount;                    /* 0x05EC: vcSteerRoll: the roll (degrees) at full stick (nml_stickY) */
    f32 roll_speed;                     /* 0x05F0: vcUpdateRoll: the max roll step (degrees) per frame with stick
                                         * (karchipelago lists x5F0..x5FC as descent_*; the code reads them as the roll
                                         * set) */
    f32 roll_rate;                      /* 0x05F4: vcUpdateRoll: the share of (target - roll) taken per frame */
    f32 roll_return_speed;              /* 0x05F8: vcUpdateRoll: the max roll step (degrees) back toward 0 without stick */
    f32 roll_turn;                      /* 0x05FC: vcUpdateRoll: forward / up turn about gravity_dir by roll * it per frame */
    f32 rail_speed_scale;               /* 0x0600: scales the rail's speed term on a rail (vcApplyRailThrust) */
    f32 rail_climb_scale;               /* 0x0604: off the ground on a rail: the speed term factor going up (lerped by tangent . gravity_up) */
    f32 rail_descent_scale;             /* 0x0608: the same going down (vcApplyRailThrust) */
    f32 knock_bounce;                   /* 0x060C: knocked away (shared state 2) on the ground: vcBounceOffGround(p, (1 - frame / anim_len) * it) (vcWaitCrash_Coll) */
    f32 knock_threshold;                /* 0x0610: an empty slotted machine is knocked away (shared state 2,
                                         * vcWaitCrash_Enter) by a push of at least common knock_weight_scale * weight *
                                         * it / (knock_weight_scale * weight + knock_offense_scale * offense of the
                                         * pusher) (vcCheckKnockAway) */
    f32 knock_gravity;                  /* 0x0614: state 2 phys: gravity_dir * it * common crash_gravity_scale * weight added to accel (vcWaitCrash_Phys) */
    f32 knock_speed_max;                /* 0x0618: state 2 phys: the speed cap, / (common crash_speed_max_div * weight) (vcWaitCrash_Phys) */
    f32 rough_speed_loss;               /* 0x061C: on rough ground (rough_ratio): the top speed drops by (1 -
                                         * rough_scale) * it (vcStarApplyRoughSpeedLoss,
                                         * vcWheelApplyRoughSpeedLoss) */
    f32 rough_turn_scale;               /* 0x0620: on rough ground the yaw is scaled by rough_scale * it (vcstarmove.c, vcwheelmove.c) */
    f32 wall_speed_loss;                /* 0x0624: taken off the speed by a wall response (vcReduceSpeed in vcUpdateWallTurn / vcBounceOffWallOnCourse)
                                         *  unless the face flag grIsNoSpeedLossFace is set */
    f32 wall_push_speed_loss;           /* 0x0628: the same for the wall_push response vcBounceOffWallInAir */
    f32 wall_turn_rate;                 /* 0x062C: vcApplyWallTurn: the share of VcWork.wall_turn turned per frame */
    f32 wall_turn_max;                  /* 0x0630: vcApplyWallTurn: the turn per frame is clamped to it */
    f32 bump_amplitude;                 /* 0x0634: vcUpdateBump: the ground bump height scale (vcUpdateBumpHeight scale) */
    f32 bump_step;                      /* 0x0638: vcUpdateBump: the max bump_height change per frame */
    f32 bump_rough_scale;               /* 0x063C: on rough ground the bump target is scaled by rough_ratio * it (vcUpdateBumpHeight) */
    f32 skid_angle;                     /* 0x0640: vcUpdateSkidLevel: skid_level starts at this slip angle (degrees; star air: attr star.air_skid_angle) */
    f32 skid_level;                     /* 0x0644: vcUpdateSkidLevel: skid_level at 90 degrees of slip (star.air_skid_level's role) */
    f32 skid_speed_scale;               /* 0x0648: vcUpdateSkidLevel: times the ground speed ratio (star.air_skid_speed_scale's role) */
    f32 patch_ef_scale;                 /* 0x064C: the patch pickup effect's scale at the center joint (efRequest kind 0xD5, Machine_OnTouchItem) */
} VcParam; /* size 0x1F0 */

typedef struct VcData {
    VcParam* param;                     /* 0x00: copied into VcWork.param */
    VcModelDesc* model;                 /* 0x04 */
    VcHurtTable* hurt;                  /* 0x08 */
    VcSphereDesc* sphere;               /* 0x0C */
    HitTriggerSrc* trigger_sphere;                 /* 0x10: the machine's trigger sphere (vcInitHitTrigger) */
    union {                             /* 0x14: the machine's part of VcWork.attr, copied in after the kind's head */
        VcDataStarAttr* star;           /* star: to attr + 0xAC (vcCopyCommonAttributes) */
        VcDataWheelAttr* wheel;         /* wheel: to attr + 0x1C (vcCopyCommonAttributesBike) */
    } attr;
    union {                             /* 0x18: the family description, per VcWork.kind like VcWork 0xC40.. */
        VcStarDesc* star;
        VcWheelDesc* wheel;
    };
} VcData;

/* the machine family's kind data: stc_vcDataKind[VcWork.kind] (0 star, 1 wheel), loaded once per
 * family by vcLoadVehicleArchive (vcDataKindArchives[kind]).  DOL census of every r13+0x770 user: param is read by both families, attr / sound / patch by the two attr inits (star vcCopyCommonAttributes,
 * wheel vcCopyCommonAttributesBike), var_city_slip_scale by the star one only. */
typedef struct VcKindAnim {
    struct FigaTree* desc;              /* 0x0: vcGetAnimFrames hands it to lbAnim_GetFrames; vcanim.c load() plays it */
    u32* cmds;                          /* 0x4: the motion's frame commands (vcSetFrameCommandStream -> VcMotion.script.cur) */
    u8 b80 : 1;                         /* 0x8 */
    u8 loop : 1;                        /* 0x40: the joint anims loop, as EmKindAnim.loop */
    u8 wrap_ofs : 1;                    /* 0x20: a wrapped frame adds the loop to VcMotion.wrap_frames, as EmKindAnim.wrap_ofs */
    u8 var_unscale_pos : 1;             /* 0x10: vcAdvanceMotion divides joint 4's translation by the model scale */
    u8 no_first_step : 1;               /* 0x08: vcSetMotion does not step the frame at the change, as RdMotionDesc.no_first_step */
    u8 : 3;
    u8 pad9[3];
} VcKindAnim; /* size 0xC: vcanim.c / vcGetAnimFrames index it by 12 */
/* a machine motion slot (0x40; VcWork.motion / motion2): vcSetMotion picks id (VcKindFuncs.get_motion_id may remap it),
 * points anim at the kind's VcKindAnim row, starts the joint anims and the frame-command script
 * (vcSetFrameCommandStream), runs it (vcRunFrameCommands: script.frame + wrap_frames); vcAdvanceMotion steps frame by
 * rate up to end (lbAnim_GetFrames(anim->desc), -1 = none), wrapping when anim->loop; vcInitMotion clears it (id
 * -1). */
typedef struct VcMotion {
    s32 id;                             /* 0x00: -1 = none */
    VcKindAnim* anim;                   /* 0x04: &stc_vcDataKind[kind]->anim[id] */
    Script script;                      /* 0x08 */
    u8 pad1C[0x2C - 0x1C];
    f32 frame;                          /* 0x2C */
    f32 wrap_frames;                    /* 0x30: the frames of the finished loops: vcAdvanceMotion adds frame + rate
                                         * at each wrap; vcRunFrameCommands runs the frame-command script at frame + it;
                                         * cleared with frame / rate */
    f32 rate;                           /* 0x34 (vcSetMotionRate) */
    f32 end;                            /* 0x38 */
    /* 0x3C (vcAdvanceMotion) */
    u8 anim_on : 1;                     /* 0x80: the joints play the motion; without it only the frame and the script run */
    u8 ended : 1;                       /* 0x40: a motion that does not loop reached end */
    u8 var_wrapped : 1;                 /* 0x20: a looping one wrapped this frame */
    u8 : 5;
    u8 pad3D[3];
} VcMotion;
typedef struct VcKindParam {
    s32 center_joint;                   /* 0x0000: the VcWork.joints index whose world position is VcWork.center (vcSetTransform / vcUpdateCenter) */
    s32 arrow_parent;                   /* 0x04: vcSetArrowParent's joints[] index (-> VcWork.arrow_parent) at the take-off (vcStarOnAirborne, vcWheelOnAirborne) */
    s32 shadow_joint;                             /* the joints[] index the simple shadow is cast from; 0x08: vcUpdateShadowSizeAndVis */
    s32 spin_effect_joint;              /* 0x0C: the joints[] index the spin-turn effects attach to
                                         * (vcRequestSpinTurnEffect, vcRequestSpinTurnEndEffect, vcactionspinturn.c:
                                         * efRequest EfKind_Spinturn / Panicspinturn) */
    s32 takeoff_frames;                 /* 0x0010: VcWork.takeoff_frames at the takeoff (vcTakeoff; 0 counts as 1) */
} VcKindParam;
typedef struct VcKindStarAttr { u8 data[0xAC]; } VcKindStarAttr;   /* the star VcAttr head (vcCopyCommonAttributes) */
typedef struct VcKindWheelAttr { s32 data[7]; } VcKindWheelAttr;   /* the wheel VcAttr head, 0x1C (vcCopyCommonAttributesBike) */
/* the patch stat tables (VcKindData.patch -> VcWork.patch, one per machine kind: star / wheel): per patch stat level
 * (vcGetPatchStatLevel(p, i)) a run of {f32, f32} pairs, each the input of vcStatScale / vcStatOffset for one stat; the
 * [n][2] members are per machine (indexed by VcWork.machine_kind: 19 stars, 7 wheels).  vcApplyStarStatScaling (star) / vcApplyBikeStatScaling (wheel)
 * read every pair in order; the groups tile the tables exactly (0x6E0 / 0x580).  Names are offsets inside a group, or
 * (star) the VcWork.param / VcWork.attr field vcApplyStarStatScaling applies the pair to (the same for the wheel,
 * vcApplyBikeStatScaling). */
typedef struct VcStarPatchLv1 {   /* 0x0: vcGetPatchStatLevel(p, 1) */
    f32 ground_accel[2];                /* 0x0000: applied to VcWork attr->star.ground_accel (vcApplyStarStatScaling) */
    f32 slip_accel_scale[2];            /* 0x0008: applied to VcWork attr->star.slip_accel_scale (vcApplyStarStatScaling) */
    f32 slope_speed_up[2];
    f32 top_speed_ground[2];
    f32 boost_gain_any[2];
    f32 boost_gain_sliding[2];
    f32 pitch_max_up[2];                /* 0x0030: applied to VcWork attr->star.pitch_max_up (vcApplyStarStatScaling) */
    f32 takeoff_speed[2];
    f32 air_accel[2];
    f32 rail_climb_scale[2];            /* 0x0048: applied to VcWork param / attr rail_climb_scale (vcApplyStarStatScaling) */
    f32 friction[2];                    /* 0x0050: applied to VcWork attr->star.friction (vcApplyStarStatScaling) */
    f32 friction_slip_scale[2];         /* 0x0058: applied to VcWork attr->star.friction_slip_scale (vcApplyStarStatScaling) */
} VcStarPatchLv1;
typedef struct VcStarPatchLv2 {   /* 0x60: vcGetPatchStatLevel(p, 2) */
    f32 ground_accel[2];                /* 0x0000: applied to VcWork attr->star.ground_accel (vcApplyStarStatScaling) */
    f32 top_speed_ground[19][2];
    f32 top_speed_air[19][2];
    f32 air_impulse[2];
    f32 air_accel[2];
    f32 rail_speed_scale[2];            /* 0x0148: applied to VcWork param / attr rail_speed_scale (vcApplyStarStatScaling) */
    f32 friction[2];                    /* 0x0150: applied to VcWork attr->star.friction (vcApplyStarStatScaling) */
    f32 friction_slip_scale[2];         /* 0x0158: applied to VcWork attr->star.friction_slip_scale (vcApplyStarStatScaling) */
} VcStarPatchLv2;
typedef struct VcStarPatchLv3 {   /* 0x1C0: vcGetPatchStatLevel(p, 3) */
    f32 air_turn_lo[2];                 /* 0x0000: applied to VcWork attr->star.air_turn_lo (vcApplyStarStatScaling) */
    f32 air_turn_hi[2];                 /* 0x0008: applied to VcWork attr->star.air_turn_hi (vcApplyStarStatScaling) */
    f32 ground_turn_slow[2];            /* 0x0010: applied to VcWork attr->star.ground_turn_slow (vcApplyStarStatScaling) */
    f32 ground_turn_lo[2];              /* 0x0018: applied to VcWork attr->star.ground_turn_lo (vcApplyStarStatScaling) */
    f32 ground_turn_hi[2];              /* 0x0020: applied to VcWork attr->star.ground_turn_hi (vcApplyStarStatScaling) */
    f32 roll_speed[2];                  /* 0x0028: applied to VcWork param / attr roll_speed (vcApplyStarStatScaling) */
    f32 roll_amount[2];                 /* 0x0030: applied to VcWork param / attr roll_amount (vcApplyStarStatScaling) */
    f32 roll_turn[2];                   /* 0x0038: applied to VcWork param / attr roll_turn (vcApplyStarStatScaling) */
    f32 glide_up_speed[2];              /* 0x0040: applied to VcWork param / attr glide_up_speed (vcApplyStarStatScaling) */
    f32 glide_down_speed[2];            /* 0x0048: applied to VcWork param / attr glide_down_speed (vcApplyStarStatScaling) */
    f32 contact_accel_slip[2];          /* 0x0050: applied to VcWork attr->star.contact_accel_slip (vcApplyStarStatScaling) */
    f32 friction_slip_scale[2];         /* 0x0058: applied to VcWork attr->star.friction_slip_scale (vcApplyStarStatScaling) */
    f32 x60[2];
} VcStarPatchLv3;
typedef struct VcStarPatchLv4 {   /* 0x228: vcGetPatchStatLevel(p, 4) */
    f32 charge_full_duration[2];
    f32 charge_cooldown_duration[2];
    f32 charge_rate[2];
    f32 charge_rate_turning[2];
    f32 friction[2];                    /* 0x0020: applied to VcWork attr->star.friction (vcApplyStarStatScaling) */
} VcStarPatchLv4;
typedef struct VcStarPatchLv0 {   /* 0x250: vcGetPatchStatLevel(p, 0) */
    f32 knockback_decay[2];
    f32 damage_brake[2];
    f32 headon_damage[2];               /* 0x0010: applied to VcWork param / attr headon_damage (vcApplyStarStatScaling) */
    f32 defense[2];                     /* 0x0018: applied to VcWork param.defense (vcApplyStarStatScaling) */
    f32 ground_accel[2];                /* 0x0020: applied to VcWork attr->star.ground_accel (vcApplyStarStatScaling) */
    f32 top_speed_ground[2];
    f32 air_turn_lo[2];                 /* 0x0030: applied to VcWork attr->star.air_turn_lo (vcApplyStarStatScaling) */
    f32 air_turn_hi[2];                 /* 0x0038: applied to VcWork attr->star.air_turn_hi (vcApplyStarStatScaling) */
    f32 ground_turn_slow[2];            /* 0x0040: applied to VcWork attr->star.ground_turn_slow (vcApplyStarStatScaling) */
    f32 slope_speed_up[2];
    f32 slope_speed_down[2];
    f32 air_side_brake[2];              /* 0x0058: applied to VcWork attr->star.air_side_brake (vcApplyStarStatScaling) */
    f32 ground_grip[2];
    f32 push_sink[2];                   /* 0x0068: applied to VcWork attr->star.push_sink (vcApplyStarStatScaling) */
    f32 lift_rise[2];                   /* 0x0070: applied to VcWork attr->star.lift_rise (vcApplyStarStatScaling) */
    f32 friction[2];                    /* 0x0078: applied to VcWork attr->star.friction (vcApplyStarStatScaling) */
    f32 friction_slip_scale[2];         /* 0x0080: applied to VcWork attr->star.friction_slip_scale (vcApplyStarStatScaling) */
    f32 roll_amount[2];                 /* 0x0088: applied to VcWork param / attr roll_amount (vcApplyStarStatScaling) */
    f32 roll_speed[2];                  /* 0x0090: applied to VcWork param / attr roll_speed (vcApplyStarStatScaling) */
    f32 roll_turn[2];                   /* 0x0098: applied to VcWork param / attr roll_turn (vcApplyStarStatScaling) */
    f32 roll_return_speed[2];           /* 0x00A0: applied to VcWork param / attr roll_return_speed (vcApplyStarStatScaling) */
    f32 glide_up_speed[2];              /* 0x00A8: applied to VcWork param / attr glide_up_speed (vcApplyStarStatScaling) */
    f32 glide_down_speed[2];            /* 0x00B0: applied to VcWork param / attr glide_down_speed (vcApplyStarStatScaling) */
    f32 air_accel[2];
    f32 air_accel_fwd[2];
    f32 air_accel_back[2];
    f32 air_grip[2];
    f32 air_impulse[19][2];
    f32 air_recover_len[19][2];
    f32 fly_push_sink[2];               /* 0x0208: applied to VcWork attr->star.fly_push_sink (vcApplyStarStatScaling) */
    f32 air_skid_angle[2];              /* 0x0210: applied to VcWork attr->star.air_skid_angle (vcApplyStarStatScaling) */
    f32 slope_turn_rate[2];
    f32 rail_climb_scale[2];            /* 0x0220: applied to VcWork param / attr rail_climb_scale (vcApplyStarStatScaling) */
    f32 rail_descent_scale[2];          /* 0x0228: applied to VcWork param / attr rail_descent_scale (vcApplyStarStatScaling) */
    f32 weight[2];
    f32 boost_gain_any[2];
} VcStarPatchLv0;
typedef struct VcStarPatchLv5 {   /* 0x490: vcGetPatchStatLevel(p, 5) */
    f32 weight[2];
    f32 knockback_decay[2];
    f32 damage_brake[2];
    f32 headon_damage[2];               /* 0x0018: applied to VcWork param / attr headon_damage (vcApplyStarStatScaling) */
    f32 defense[2];                     /* 0x0020: applied to VcWork param.defense (vcApplyStarStatScaling) */
    f32 slope_speed_up[2];
    f32 slope_speed_down[2];
    f32 ground_grip[2];
    f32 push_sink[2];                   /* 0x0040: applied to VcWork attr->star.push_sink (vcApplyStarStatScaling) */
    f32 lift_rise[2];                   /* 0x0048: applied to VcWork attr->star.lift_rise (vcApplyStarStatScaling) */
    f32 friction[2];                    /* 0x0050: applied to VcWork attr->star.friction (vcApplyStarStatScaling) */
    f32 ground_turn_lo[2];              /* 0x0058: applied to VcWork attr->star.ground_turn_lo (vcApplyStarStatScaling) */
    f32 ground_turn_hi[2];              /* 0x0060: applied to VcWork attr->star.ground_turn_hi (vcApplyStarStatScaling) */
    f32 takeoff_speed[2];               /* 0x0068: applied to VcWork param / attr takeoff_speed (vcApplyStarStatScaling) */
    f32 roll_speed[2];                  /* 0x0070: applied to VcWork param / attr roll_speed (vcApplyStarStatScaling) */
    f32 glide_up_speed[2];              /* 0x0078: applied to VcWork param / attr glide_up_speed (vcApplyStarStatScaling) */
    f32 glide_down_speed[2];            /* 0x0080: applied to VcWork param / attr glide_down_speed (vcApplyStarStatScaling) */
    f32 air_accel[2];
    f32 air_accel_fwd[2];
    f32 air_accel_back[2];
    f32 air_grip[2];
    f32 air_impulse[19][2];
    f32 air_recover_len[19][2];
    f32 fly_push_sink[2];               /* 0x01D8: applied to VcWork attr->star.fly_push_sink (vcApplyStarStatScaling) */
    f32 land_slope_scale[2];
    f32 drop_speed1[2];                 /* 0x01E8: applied to VcWork param / attr drop_speed1 (vcApplyStarStatScaling) */
    f32 drop_speed2[2];                 /* 0x01F0: applied to VcWork param / attr drop_speed2 (vcApplyStarStatScaling) */
    f32 drop_bounce[2];
    f32 slope_turn_rate[2];
    f32 rail_climb_scale[2];            /* 0x0208: applied to VcWork param / attr rail_climb_scale (vcApplyStarStatScaling) */
    f32 rail_descent_scale[2];          /* 0x0210: applied to VcWork param / attr rail_descent_scale (vcApplyStarStatScaling) */
    f32 lift_ceiling[2];
} VcStarPatchLv5;
typedef struct VcStarPatchLv6 {   /* 0x6B0: vcGetPatchStatLevel(p, 6) */
    f32 offense[2];                     /* 0x0000: applied to VcWork param.offense (vcApplyStarStatScaling) */
    f32 headon_scale[2];                /* 0x0008: applied to VcWork param / attr headon_scale (vcApplyStarStatScaling) */
} VcStarPatchLv6;
typedef struct VcStarPatchLv7 {   /* 0x6C0: vcGetPatchStatLevel(p, 7) */
    f32 weight[2];
    f32 knockback_decay[2];
    f32 damage_brake[2];
    f32 defense[2];                     /* 0x0018: applied to VcWork param.defense (vcApplyStarStatScaling) */
} VcStarPatchLv7;
typedef struct VcStarPatch {
    VcStarPatchLv1 lv1;       /* 0x000 */
    VcStarPatchLv2 lv2;       /* 0x060 */
    VcStarPatchLv3 lv3;       /* 0x1C0 */
    VcStarPatchLv4 lv4;       /* 0x228 */
    VcStarPatchLv0 lv0;       /* 0x250 */
    VcStarPatchLv5 lv5;       /* 0x490 */
    VcStarPatchLv6 lv6;       /* 0x6B0 */
    VcStarPatchLv7 lv7;       /* 0x6C0 */
} VcStarPatch;   /* 0x6E0 */

typedef struct VcWheelPatchLv1 {   /* 0x0: vcGetPatchStatLevel(p, 1) */
    f32 slope_speed_up[2];
    f32 top_speed_ground[2];
    f32 boost_gain_any[2];
    f32 boost_gain_sliding[2];
    f32 takeoff_speed[2];
    f32 rail_climb_scale[2];            /* 0x0028: applied to VcWork param / attr rail_climb_scale (vcApplyBikeStatScaling) */
    f32 accel_curve[2];                 /* 0x0030: applied to VcWork attr->wheel.accel_curve (vcApplyBikeStatScaling) */
    f32 brake[2];                       /* 0x0038: applied to VcWork attr->wheel.brake (vcApplyBikeStatScaling) */
    f32 grip[2];                        /* 0x0040: applied to VcWork attr->wheel.grip (vcApplyBikeStatScaling) */
    f32 slide_grip[2];                  /* 0x0048: applied to VcWork attr->wheel.slide_grip (vcApplyBikeStatScaling) */
    f32 grip_charge[2];                 /* 0x0050: applied to VcWork attr->wheel.grip_charge (vcApplyBikeStatScaling) */
    f32 var_skid_spin_scale[2];
} VcWheelPatchLv1;
typedef struct VcWheelPatchLv2 {   /* 0x60: vcGetPatchStatLevel(p, 2) */
    f32 top_speed_ground[7][2];
    f32 top_speed_air[7][2];
    f32 rail_speed_scale[2];            /* 0x0070: applied to VcWork param / attr rail_speed_scale (vcApplyBikeStatScaling) */
    f32 accel_curve[2];                 /* 0x0078: applied to VcWork attr->wheel.accel_curve (vcApplyBikeStatScaling) */
    f32 brake[2];                       /* 0x0080: applied to VcWork attr->wheel.brake (vcApplyBikeStatScaling) */
    f32 grip[2];                        /* 0x0088: applied to VcWork attr->wheel.grip (vcApplyBikeStatScaling) */
    f32 slide_grip[2];                  /* 0x0090: applied to VcWork attr->wheel.slide_grip (vcApplyBikeStatScaling) */
    f32 grip_charge[2];                 /* 0x0098: applied to VcWork attr->wheel.grip_charge (vcApplyBikeStatScaling) */
} VcWheelPatchLv2;
typedef struct VcWheelPatchLv3 {   /* 0x100: vcGetPatchStatLevel(p, 3) */
    f32 roll_speed[2];                  /* 0x0000: applied to VcWork param / attr roll_speed (vcApplyBikeStatScaling) */
    f32 roll_amount[2];                 /* 0x0008: applied to VcWork param / attr roll_amount (vcApplyBikeStatScaling) */
    f32 roll_turn[2];                   /* 0x0010: applied to VcWork param / attr roll_turn (vcApplyBikeStatScaling) */
    f32 glide_up_speed[2];              /* 0x0018: applied to VcWork param / attr glide_up_speed (vcApplyBikeStatScaling) */
    f32 glide_down_speed[2];            /* 0x0020: applied to VcWork param / attr glide_down_speed (vcApplyBikeStatScaling) */
    f32 steer_rate_lo[7][2];            /* 0x0028: applied to VcWork attr->wheel.steer_rate_lo (vcApplyBikeStatScaling) */
    f32 steer_rate_hi[7][2];            /* 0x0060: applied to VcWork attr->wheel.steer_rate_hi (vcApplyBikeStatScaling) */
    f32 steer_return_lo[7][2];          /* 0x0098: applied to VcWork attr->wheel.steer_return_lo (vcApplyBikeStatScaling) */
    f32 steer_return_hi[7][2];          /* 0x00D0: applied to VcWork attr->wheel.steer_return_hi (vcApplyBikeStatScaling) */
    f32 turn_scale_lo[7][2];            /* 0x0108: applied to VcWork attr->wheel.turn_scale_lo (vcApplyBikeStatScaling) */
    f32 turn_scale_hi[7][2];            /* 0x0140: applied to VcWork attr->wheel.turn_scale_hi (vcApplyBikeStatScaling) */
    f32 turn_scale_charge[7][2];        /* 0x0178: applied to VcWork attr->wheel.turn_scale_charge (vcApplyBikeStatScaling) */
    f32 turn_scale_slip[7][2];          /* 0x01B0: applied to VcWork attr->wheel.turn_scale_slip (vcApplyBikeStatScaling) */
    f32 turn_scale_slow[2];             /* 0x01E8: applied to VcWork attr->wheel.turn_scale_slow (vcApplyBikeStatScaling) */
    f32 side_grip[2];                   /* 0x01F0: applied to VcWork attr->wheel.side_grip (vcApplyBikeStatScaling) */
    f32 side_grip_lean[2];              /* 0x01F8: applied to VcWork attr->wheel.side_grip_lean (vcApplyBikeStatScaling) */
    f32 side_grip_charge[2];            /* 0x0200: applied to VcWork attr->wheel.side_grip_charge (vcApplyBikeStatScaling) */
    f32 brake[2];                       /* 0x0208: applied to VcWork attr->wheel.brake (vcApplyBikeStatScaling) */
    f32 grip[2];                        /* 0x0210: applied to VcWork attr->wheel.grip (vcApplyBikeStatScaling) */
    f32 slide_grip[2];                  /* 0x0218: applied to VcWork attr->wheel.slide_grip (vcApplyBikeStatScaling) */
    f32 grip_charge[2];                 /* 0x0220: applied to VcWork attr->wheel.grip_charge (vcApplyBikeStatScaling) */
} VcWheelPatchLv3;
typedef struct VcWheelPatchLv4 {   /* 0x328: vcGetPatchStatLevel(p, 4) */
    f32 charge_full_duration[2];
    f32 charge_cooldown_duration[2];
    f32 charge_rate[2];
    f32 charge_rate_turning[2];
    f32 brake[2];                       /* 0x0020: applied to VcWork attr->wheel.brake (vcApplyBikeStatScaling) */
    f32 grip[2];                        /* 0x0028: applied to VcWork attr->wheel.grip (vcApplyBikeStatScaling) */
    f32 slide_grip[2];                  /* 0x0030: applied to VcWork attr->wheel.slide_grip (vcApplyBikeStatScaling) */
    f32 grip_charge[2];                 /* 0x0038: applied to VcWork attr->wheel.grip_charge (vcApplyBikeStatScaling) */
} VcWheelPatchLv4;
typedef struct VcWheelPatchLv0 {   /* 0x368: vcGetPatchStatLevel(p, 0) */
    f32 knockback_decay[2];
    f32 damage_brake[2];
    f32 headon_damage[2];               /* 0x0010: applied to VcWork param / attr headon_damage (vcApplyBikeStatScaling) */
    f32 defense[2];                     /* 0x0018: applied to VcWork param.defense (vcApplyBikeStatScaling) */
    f32 top_speed_ground[2];
    f32 slope_speed_up[2];
    f32 slope_speed_down[2];
    f32 ground_grip[2];
    f32 roll_amount[2];                 /* 0x0040: applied to VcWork param / attr roll_amount (vcApplyBikeStatScaling) */
    f32 roll_speed[2];                  /* 0x0048: applied to VcWork param / attr roll_speed (vcApplyBikeStatScaling) */
    f32 roll_turn[2];                   /* 0x0050: applied to VcWork param / attr roll_turn (vcApplyBikeStatScaling) */
    f32 roll_return_speed[2];           /* 0x0058: applied to VcWork param / attr roll_return_speed (vcApplyBikeStatScaling) */
    f32 glide_up_speed[2];              /* 0x0060: applied to VcWork param / attr glide_up_speed (vcApplyBikeStatScaling) */
    f32 glide_down_speed[2];            /* 0x0068: applied to VcWork param / attr glide_down_speed (vcApplyBikeStatScaling) */
    f32 air_grip[2];
    f32 slope_turn_rate[2];
    f32 rail_climb_scale[2];            /* 0x0080: applied to VcWork param / attr rail_climb_scale (vcApplyBikeStatScaling) */
    f32 rail_descent_scale[2];          /* 0x0088: applied to VcWork param / attr rail_descent_scale (vcApplyBikeStatScaling) */
    f32 weight[2];
    f32 boost_gain_any[2];
    f32 accel_curve[2];                 /* 0x00A0: applied to VcWork attr->wheel.accel_curve (vcApplyBikeStatScaling) */
    f32 turn_scale_lo[2];               /* 0x00A8: applied to VcWork attr->wheel.turn_scale_lo (vcApplyBikeStatScaling) */
    f32 turn_scale_hi[2];               /* 0x00B0: applied to VcWork attr->wheel.turn_scale_hi (vcApplyBikeStatScaling) */
    f32 turn_scale_charge[2];           /* 0x00B8: applied to VcWork attr->wheel.turn_scale_charge (vcApplyBikeStatScaling) */
    f32 turn_scale_slip[2];             /* 0x00C0: applied to VcWork attr->wheel.turn_scale_slip (vcApplyBikeStatScaling) */
    f32 side_grip[2];                   /* 0x00C8: applied to VcWork attr->wheel.side_grip (vcApplyBikeStatScaling) */
    f32 side_grip_lean[2];              /* 0x00D0: applied to VcWork attr->wheel.side_grip_lean (vcApplyBikeStatScaling) */
    f32 padD8[2];
    f32 side_grip_charge[2];            /* 0x00E0: applied to VcWork attr->wheel.side_grip_charge (vcApplyBikeStatScaling) */
    f32 brake[2];                       /* 0x00E8: applied to VcWork attr->wheel.brake (vcApplyBikeStatScaling) */
    f32 grip[2];                        /* 0x00F0: applied to VcWork attr->wheel.grip (vcApplyBikeStatScaling) */
    f32 slide_grip[2];                  /* 0x00F8: applied to VcWork attr->wheel.slide_grip (vcApplyBikeStatScaling) */
    f32 grip_charge[2];                 /* 0x0100: applied to VcWork attr->wheel.grip_charge (vcApplyBikeStatScaling) */
    f32 jump_push_sink[2];              /* 0x0108: applied to VcWork attr->wheel.jump_push_sink (vcApplyBikeStatScaling) */
    f32 probe_dist[2];                  /* 0x0110: applied to VcWork attr->wheel.probe_dist (vcApplyBikeStatScaling) */
    f32 gravity_scale[2];               /* 0x0118: applied to VcWork attr->wheel.gravity_scale (vcApplyBikeStatScaling) */
} VcWheelPatchLv0;
typedef struct VcWheelPatchLv5 {   /* 0x488: vcGetPatchStatLevel(p, 5) */
    f32 air_grip[2];
    f32 weight[2];
    f32 knockback_decay[2];
    f32 damage_brake[2];
    f32 headon_damage[2];               /* 0x0020: applied to VcWork param / attr headon_damage (vcApplyBikeStatScaling) */
    f32 defense[2];                     /* 0x0028: applied to VcWork param.defense (vcApplyBikeStatScaling) */
    f32 slope_speed_up[2];
    f32 slope_speed_down[2];
    f32 ground_grip[2];
    f32 takeoff_speed[2];
    f32 roll_speed[2];                  /* 0x0050: applied to VcWork param / attr roll_speed (vcApplyBikeStatScaling) */
    f32 roll_turn[2];                   /* 0x0058: applied to VcWork param / attr roll_turn (vcApplyBikeStatScaling) */
    f32 glide_up_speed[2];              /* 0x0060: applied to VcWork param / attr glide_up_speed (vcApplyBikeStatScaling) */
    f32 glide_down_speed[2];            /* 0x0068: applied to VcWork param / attr glide_down_speed (vcApplyBikeStatScaling) */
    f32 land_slope_scale[2];
    f32 drop_speed1[2];                 /* 0x0078: applied to VcWork param / attr drop_speed1 (vcApplyBikeStatScaling) */
    f32 drop_speed2[2];                 /* 0x0080: applied to VcWork param / attr drop_speed2 (vcApplyBikeStatScaling) */
    f32 drop_bounce[2];
    f32 slope_turn_rate[2];
    f32 rail_climb_scale[2];            /* 0x0098: applied to VcWork param / attr rail_climb_scale (vcApplyBikeStatScaling) */
    f32 rail_descent_scale[2];          /* 0x00A0: applied to VcWork param / attr rail_descent_scale (vcApplyBikeStatScaling) */
    f32 jump_push_sink[2];              /* 0x00A8: applied to VcWork attr->wheel.jump_push_sink (vcApplyBikeStatScaling) */
    f32 probe_dist[2];                  /* 0x00B0: applied to VcWork attr->wheel.probe_dist (vcApplyBikeStatScaling) */
    f32 gravity_scale[2];               /* 0x00B8: applied to VcWork attr->wheel.gravity_scale (vcApplyBikeStatScaling) */
    f32 air_accel[2];                   /* 0x00C0: applied to VcWork attr->wheel.air_accel (vcApplyBikeStatScaling) */
} VcWheelPatchLv5;
typedef struct VcWheelPatchLv6 {   /* 0x550: vcGetPatchStatLevel(p, 6) */
    f32 offense[2];                     /* 0x0000: applied to VcWork param.offense (vcApplyBikeStatScaling) */
    f32 headon_scale[2];                /* 0x0008: applied to VcWork param / attr headon_scale (vcApplyBikeStatScaling) */
} VcWheelPatchLv6;
typedef struct VcWheelPatchLv7 {   /* 0x560: vcGetPatchStatLevel(p, 7) */
    f32 weight[2];
    f32 knockback_decay[2];
    f32 damage_brake[2];
    f32 defense[2];                     /* 0x0018: applied to VcWork param.defense (vcApplyBikeStatScaling) */
} VcWheelPatchLv7;
typedef struct VcWheelPatch {
    VcWheelPatchLv1 lv1;      /* 0x000 */
    VcWheelPatchLv2 lv2;      /* 0x060 */
    VcWheelPatchLv3 lv3;      /* 0x100 */
    VcWheelPatchLv4 lv4;      /* 0x328 */
    VcWheelPatchLv0 lv0;      /* 0x368 */
    VcWheelPatchLv5 lv5;      /* 0x488 */
    VcWheelPatchLv6 lv6;      /* 0x550 */
    VcWheelPatchLv7 lv7;      /* 0x560 */
} VcWheelPatch;   /* 0x580 */

typedef union VcPatch {
    VcStarPatch* star;
    VcWheelPatch* wheel;
} VcPatch;
typedef struct VcSoundCurve {           /* a loop's volume / pitch curve: volume = f * volume_scale, pitch = lerp(pitch_min, pitch_max, f * pitch_scale) (fn_vcUpdateSkidLoop, vcGroundSFXThink) */
    f32 start_speed;                             /* 0x00: the move_delta speed it starts at */
    f32 volume_scale;                   /* 0x04: volume = min(f * this, 1) */
    f32 pitch_scale;                    /* 0x08: pitch = min(f * this, 1) * (pitch_max - pitch_min) + pitch_min, <= 0x960 */
    f32 pitch_max;                      /* 0x0C */
    f32 pitch_min;                      /* 0x10 */
} VcSoundCurve;
/* VcKindData.sound (-> VcWork.sound), one layout per family (VcWork.kind: 0 star, 1 wheel); DOL census of every VcWork
 * 0x654 load (vcStarThink / vcStarAddBoostAccel / vcStarAddRailBoostAccel / vcStarUpdateAirNoise star, vcWheelThink
 * / vcWheelAddBoostAccel / vcWheelApplyRailChargeBoost / vcWheelStartChargeSFX / vcWheelUpdateChargeSFX /
 * vcWheelPlayLandingSFX wheel): the first word is f32 in the star and s32 in the wheel. */
typedef struct VcKindStarXC {
    f32 air_noise_scale;                /* 0x0000: vcStarUpdateAirNoise: air_noise_volume steps toward
                                         * star.air_noise_level * it (a volume, set with vcSetSFXVolume; not a pitch) */
    f32 air_noise_step;                 /* 0x0004: vcStarUpdateAirNoise: the air_noise_volume step limit per frame */
    /* 0x08..0x2C are vcStarThink's engine level (the engine sound): |vel| * engine_speed_scale, scaled by the slope
     * (gravity_dir . forward; in the air . base_forward) and rough ground, never below the charge floor */
    f32 engine_speed_scale;             /* 0x08: engine_level = |vel| * it * .. */
    f32 ground_scale;                   /* 0x0C: on the ground going uphill (gravity_dir . forward <= 0): the slope term blends toward it */
    f32 ground_downhill_scale;          /* 0x10: ... going downhill (gravity_dir . forward > 0) */
    f32 air_scale;                      /* 0x14: in the air, nose up (gravity_dir . base_forward <= 0) */
    f32 air_downhill_scale;             /* 0x18: ... nose down */
    f32 charge_floor_base;              /* 0x1C: while charging the level is at least charge_value * charge_floor_scale + it */
    f32 charge_floor_scale;             /* 0x20: */
    s32 engine_boost_frames;            /* 0x24: -> VcWork.engine_boost_frames (vcStarAddBoostAccel, vcStarAddRailBoostAccel) */
    f32 engine_boost_scale;             /* 0x28: engine_level += engine_boost_charge * it while engine_boost_frames runs (vcStarThink) */
    f32 rough_scale_min;                /* 0x2C: on rough ground (rough_ratio) the level is scaled by rough_scale * (1 - it) + it (vcStarThink) */
    SfxId air_noise_sfx[19];              /* 0x0030: the air-noise loop per star machine (VcWork.machine_kind;
                                         * vcStarUpdateAirNoise) [karchipelago custom-machines: SFX_airnoize_s/m/l_lp]
                                         * */
} VcKindStarXC;
typedef struct VcKindWheelSfx {
    s32 charge_loop;                             /* -> wheel.charge_sfx while charging; 0x0: vcWheelStartChargeSFX vcPlaySFX id */
    s32 landing;                             /* played on a landing (vcWheelLanding_Enter, a perfect landing in vcWheelJump_Coll); 0x4: vcWheelPlayLandingSFX vcPlaySFX id */
} VcKindWheelSfx;
typedef struct VcKindWheelXC {
    s32 engine_boost_frames;            /* 0x00: -> VcWork.engine_boost_frames (vcWheelAddBoostAccel, vcWheelApplyRailChargeBoost) */
    f32 engine_boost_scale;             /* 0x04: engine_level += engine_boost_charge * it while engine_boost_frames runs (vcWheelThink) */
    VcSoundCurve charge_loop;                    /* 0x08: the charge loop (vcWheelUpdateChargeSFX -> fn_vcUpdateSkidLoop) */
    VcKindWheelSfx machine_sfx[7];              /* 0x1C: per wheel machine (VcWork.machine_kind; VcWheelPatch's 7) */
} VcKindWheelXC;
typedef union VcKindXC {
    VcKindStarXC* star;
    VcKindWheelXC* wheel;
} VcKindXC;
typedef struct VcKindData {
    VcKindAnim* anim;                   /* 0x00: the family's VcKindAnim rows (VcMotion.anim = &anim[id]) */
    VcKindParam* param;                 /* 0x04: the family's VcKindParam (center_joint, arrow_parent, shadow_joint, spin_effect_joint, takeoff_frames) */
    union {                             /* 0x08: copied over VcWork.attr's start; VcData.attr follows it */
        VcKindStarAttr* star;
        VcKindWheelAttr* wheel;
    } attr;
    VcKindXC sound;                     /* 0x0C: -> VcWork.sound */
    VcPatch patch;                      /* 0x10: -> VcWork.patch (0x658; vcCopyCommonAttributes / vcCopyCommonAttributesBike) */
    void* var_city_slip_scale;                          /* 0x14: -> VcWork.var_city_slip_scale (star only) */
} VcKindData;
extern VcKindData* stc_vcDataKind[2];

/* one VcWork.joints entry, one per model joint (8 bytes; the table comes from the vc_joint_alloc_data pool, freed in
 * machine.c): joints[i].jobj is the joint handed to efRequest / JObj_GetWorldPosition / the collision slots;
 * anim_flags tells which anim set drives the joint. */
typedef struct VcJointAnimFlags {
    union {
        struct {
            u8 in_anim_set : 1;         /* 0x80: the family's anim sets animate the joint: the motion leaves it alone (vcanim.c) */
            u8 loop : 1;                /* 0x40: the loop set plays on it (both families) */
        };
        struct {                        /* vcstar.c, by VcStarAnim */
            u8 : 2;
            u8 dash : 1;                /* 0x20: the start / dash / end set */
            u8 charge : 1;              /* 0x10: the charge set */
            u8 : 1;
            u8 nora : 1;                /* 0x04: the riderless set */
        } star;
        struct {                        /* vcwheel.c, by VcWheelDesc.anim */
            u8 : 2;
            u8 spin : 1;                /* 0x20: set 1, the wheel spin */
            u8 : 1;
            u8 charge : 1;              /* 0x08: set 2, the charge */
            u8 pause : 1;               /* 0x04: set 3, the pause */
        } wheel;
    };
} VcJointAnimFlags;
typedef struct VcJoint {
    struct HSD_JObj* jobj;              /* 0x0 */
    union {                             /* 0x4: cleared as one halfword with x5 (vcAllocJoints; RdPart.x8 / x9's twin) */
        s16 x4_s16;
        struct {
            VcJointAnimFlags anim_flags; /* 0x4 */
            u8 x5;                      /* 0x5 */
        };
    };
    u8 pad6[2];
} VcJoint; /* size 0x8 */

/* one animation set of a machine family's work (0x24C bytes): vcAnimSet_Store fills it from the model (each joint's
 * aobj into jobj_aobj[joint], then every DObj's mobj with its aobj and every mobj's tobjs with theirs, clearing the
 * live pointers), vcAnimSet_Clear clears it, vcAnimSet_Anim / vcAnimSet_ReqAnim run / request it, vcAnimSet_Remove
 * removes it; the family code puts the saved aobjs back (vcwheel.c, vcstar.c). */
typedef struct VcAnimSet {
    s32 n_mobj;                         /* 0x000 */
    s32 n_tobj;                         /* 0x004 */
    struct HSD_AObj* jobj_aobj[25];     /* 0x008: per joint (VcWork.joints order) */
    struct HSD_MObj* mobj[30];          /* 0x06C */
    struct HSD_AObj* mobj_aobj[30];     /* 0x0E4 */
    struct HSD_TObj* tobj[30];          /* 0x15C */
    struct HSD_AObj* tobj_aobj[30];     /* 0x1D4 */
} VcAnimSet; /* size 0x24C */

/* VcWork 0x0C40..0x1B3F of a star (kind 0); members keep the VcWork offset. */
typedef struct VcStarWork {
    f32 var_thrust_sum;                           /* 0x0C40 */
    f32 air_noise_level;                /* 0x0C44: VcWork.drag_sum of the frame (vcstarmove.c); vcStarUpdateAirNoise
                                         * steps air_noise_volume toward it * VcKindStarXC.air_noise_scale
                                         * [karchipelago custom-machines: the volume the grip code leaves at +0xC44] */
    s32 sfx;                           /* 0x0C48: a sound handle (-1 = none) in vcStarUpdateAirNoise (vcPlaySFX) */
    f32 air_noise_volume;               /* 0x0C4C: the air-noise loop volume 0..1, stepped by at most
                                         * VcKindStarXC.air_noise_step (vcStarUpdateAirNoise; sfx plays
                                         * VcKindStarXC.air_noise_sfx while it is nonzero) */
    s32 frame;                           /* 0x0C50: a frame counter in vcStarApplyFriction / vcStarOnGrounded */
    f32 anim_rate;                           /* 0x0C54: the anim rate (vcStarStopChargeAnim) */
    f32 anim_frame;                           /* 0x0C58: the anim frame (vcStarStopChargeAnim) */
    f32 charge_anim_level;              /* 0x0C5C: steps toward charge_value (vcStarUpdateChargeAnim); 100x it is anim_set[4]'s frame */
    f32 charge_anim_frames;             /* 0x0C60: anim_set[4]'s frame count (lbAnim_GetFrames of anim[4], vcStarInitAnims) */
    f32 anim_phase_frame;               /* 0x0C64: the frame of the anim_phase animation (vcStarThink) */
    f32 start_anim_frames;              /* 0x0C68: anim_set[1]'s frame count (vcStarInitDashAnims): phase 1 ends after it */
    f32 end_anim_frames;                /* 0x0C6C: anim_set[3]'s frame count (vcStarInitDashAnims): phase 3 ends after it */
    f32 prev_charge;                    /* 0x0C70: charge_value of the last vcStarUpdateChargeAnim */
    VcAnimSet anim_set[6];                  /* 0x0C74: indexed by VcStarAnim; vcStarInitAnims clears all six, vcStarFree removes them */
    u8 charge_anim_on;                  /* 0x1A3C: anim_set[4] is applied (vcStarUpdateChargeAnim: set while charge_value != 0, vcStarStartChargeAnim applies
                                         *  it, vcStarStartLoopAnim takes it off) */
    u8 anim_phase;                      /* 0x1A3D: 0 none, 1 anim_set[1] once, 2 anim_set[2] looped, 3 anim_set[3] once (vcStarThink; VcStarDesc start_sfx /
                                         *  end_sfx at 1 / 3) */
    u8 anim_paused;                     /* 0x1A3E: vcStarUpdateAnimPause puts the Nora set at frame 0 once engine_off is set and
                                         *  sets it; once that clears it restarts the loop set at frame 0 and clears it */
    /* 0x1A3F */
    u8 rumble_on : 1;                   /* 0x80: the rider rumble kind 1 runs: vcStarUpdateRumble starts it (vcStartRumble(p, 1, 0)) at attr star.rumble_speed
                                         *  and sets it, vcStarStopRumble stops it while set and clears it, vcStarInit
                                         *  clears it; the wheel's twin is wheel.rumble_on */
    u8 engine_silent : 1;               /* 0x40: vcStarThink's engine level from speed is 0 while set: set by vcStarDrop_Enter, cleared at init and by
                                         *  vcStarOnStateChange */
    u8 var_remap_motion : 1;                   /* 0x20: vcStarGetMotionId moves the motion ids below 0x5A to the rider-body set
                                         *  (+0x5A, or +0xB from 0x55): set at init for Wing Kirby / Wing Meta Knight
                                         *  (vcStarInitAnims) */
    u8 ceiling_hit : 1;                 /* 0x10: set by a ceiling bounce (vcStarCheckCeiling = vcBounceOffCeiling true) and vcStarDrop_Enter, cleared at init
                                         *  and on every vcStarOnGrounded / vcStarOnAirborne change; while set the
                                         *  air_recover_len ramp is skipped (vcStarGetAirRecoverRatio, vcstarmove.c)
                                         *  */
    u8 no_charge_skid_effect : 1;         /* 0x08: vcStarUpdateDriftEffect spawns no skid effect while charging: set at init for Wing Kirby / Wing Meta Knight
                                         *  (vcStarInitAnims), cleared for every other star */
    u8 : 3;
    f32 emit_timer1;                    /* 0x1A40: frames toward VcStarDesc.emit_interval1 (vcStarEmitEffects) */
    f32 emit_timer2;                    /* 0x1A44: frames toward VcStarDesc.emit_interval2 (vcStarEmitEffects) */
    u64 body_effects[6];                   /* 0x1A48: efRequest effect handles: vcStarUpdateBodyEffects (VcStarDesc effect1 / effect2
                                         *  at the three effect_joint), cleared by vcStarInit */
    u64 boost_handle[3][3];             /* 0x1A78: efRequest effect handles: vcStarStartBoostEffect / vcStarUpdateBoostEffect (VcStarDesc.boost_effect[k]
                                         *  at the three effect_joint), cleared by vcStarInit; VcWheelWork.boost_handle's role */
    /* 0x1AC0..0x1B1B: two followed points per star (vcstarhydra.c / vcstarformula.c / vcstarturbo.c: base_pos / second_base_pos
     * from joints[8] / joints[10 or 11] .jobj, moved by offset[0] / [1], with their last world positions in prev_pos[0]
     * / [1]) and the last rotation */
    Vec3 base_pos;                      /* 0x1AC0: the first followed joint's rest translation (vcStarHydraInit /
                                         * vcStarFormulaInit / vcStarTurboInit: joint 8, vcStarWagonInit: joint 9); the
                                         * point is base_pos + offset[0] */
    union {                             /* 0x1ACC */
        Vec3 second_base_pos;                 /* Hydra / Formula / Turbo: the second followed joint's rest translation; its point is second_base_pos + offset[1] */
        Vec3 prev_base_pos;             /* Wagon: base_pos in the world last frame (vcStarWagonThink) */
    };
    /* 0x1AD8.. is per star machine (DOL census: the D-form offsets 0x1AC0..0x1B3F of every mp function).  vcstarhydra.c /
     * vcstarformula.c / vcstarturbo.c (init + update pairs vcStarHydraInit/vcStarHydraThink,
     * vcStarFormulaInit/vcStarFormulaThink, vcStarTurboInit/vcStarTurboThink) use Vec3s up to 0x1B1B; vcstarwagon.c
     * (vcStarWagonInit / vcStarWagonSwingJoints / vcStarWagonThink) keeps two joint rotations at 0x1AD8 / 0x1AE8
     * (HSD_JObjSetRotation on joints[8] / joints[13]) and the last joint rotation at 0x1B30, and touches nothing in
     * 0x1AF8..0x1B2F. */
    union {
        struct {
            Vec3 prev_pos[2];           /* 0x1AD8: the two points' world positions of the last frame (the updates
                                         * vcStarHydraThink / vcStarFormulaThink / vcStarTurboThink store
                                         * JObj_GetWorldPosition of base_pos / second_base_pos here and map them back
                                         * through the model matrix next frame) */
            Vec3 offset[2];             /* 0x1AF0: each point's lagging offset from base_pos / second_base_pos (the
                                         * follow helpers vcStarHydraCalcPartOffset / vcStarFormulaCalcPartOffset /
                                         * vcStarTurboCalcPartOffset step it toward the clamped motion, then the point
                                         * is base + offset) */
            union {                     /* 0x1B08: Quaternion (vcStarHydraThink, vcStarFormulaThink), f32 + Quaternion at 0x1B0C (vcStarTurboThink) */
                Quaternion prev_rot;    /* the model rotation of the last frame (HSD_MtxGetRotation, used for the inverse) */
                struct {
                    f32 var_joint_angle; /* degrees, eased towards 45 * nml_stickY: the Y rotation of joints 8 and 11 (vcStarTurboThink) */
                    Quaternion turbo_prev_rot;/* 0x1B0C: the Turbo star's prev_rot: the center joint's rotation of the last
                                         * frame (vcStarTurboThink stores HSD_MtxGetRotation, next frame inverts the SRT
                                         * with it) */
                };
            };
        };
        struct {
            Quaternion joint_rot[2];    /* 0x1AD8: vcStarWagonSwingJoints' eased rotations of joints[8] / joints[13]
                                         * (vcStarWagonSwingJoints steps them toward the turn from base_pos to the new
                                         * direction, HSD_JObjSetRotation; half of each goes to joints[9] /
                                         * joints[14]) */
            u8 pad1AF8[0x1B30 - 0x1AF8];
            Quaternion last_rot;        /* 0x1B30: the model rotation of the last frame (vcStarWagonThink: inverse
                                         * matrix for prev_base_pos, then HSD_MtxGetRotation stored); prev_rot's role */
        };
    };
} VcStarWork; /* 0x0C40..0x1B3F */

/* VcWork 0x0C40..0x15D3 of a wheel (kind 1); members keep the VcWork offset. */
typedef struct VcWheelWork {
    f32 spin_max;                       /* 0x0C40: spin at top_speed_ground (vcAdjustAttributesBike: top_speed_ground / (2 pi attr wheel_radius)) */
    f32 spin;                           /* 0x0C44: wheel turns per frame: |vel| / (2 pi attr wheel_radius) (vcWheelEnterFromSave default case);
                                         *  vcWheelUpdateSpinJoint adds 2 pi spin to the wheel joint's X rotation, rev =
                                         *  60 * 60 * spin */
    f32 steer;                          /* 0x0C48: steering angle (radians, limit deg->rad of attr wheel.steer_max): vcWheelUpdateSteer sets joint 1's Z
                                         *  rotation to it (vcSetJointRotZ), vcWheelApplySteerTurn turns forward about
                                         *  up by it */
    f32 charge_steer_max;               /* 0x0C4C: radians: attr wheel.steer_max * steer_charge_scale (vcWheelInit); the lean that counts as full for
                                         *  drive_lean_scale / side_grip_lean / land_grip_lean
                                         *  (vcWheelApplyGroundThrust, vcWheelApplySideGrip,
                                         *  vcWheelApplyPerfectLandThrust) */
    f32 ground_impact;                  /* 0x0C50: the speed lost into the ground: vcWheelAbsorbGroundImpact adds -(vel . ground_normal) when it projects vel
                                         *  onto the ground; while it is over 0.0405 vcWheelUpdateLandUpright turns
                                         *  up toward ground_normal (attr wheel.land_upright_*) and takes attr
                                         *  wheel.ground_impact_decay off it per frame; cleared by vcWheelInit /
                                         *  vcWheelOnGrounded */
    f32 skid_level;                     /* 0x0C54: the wheel's skid: the traction excess past the grip limit
                                         * (vcWheelCalcTireGrip, as VcWork.slip); added to VcWork.skid_level for the
                                         * skid colour anim and the rumble loop (vcSetSkidColAnim,
                                         * vcWheelUpdateChargeSFX), summed for the skid effect
                                         * (vcWheelUpdateSkidEffect), the rumble at attr rumble_skid_level (rumble_on),
                                         * bump steps while nonzero (vcWheelUpdateSkidBump) */
    VcAnimSet anim_set[4];                  /* 0x0C58: vcWheelInitAnims clears all four, vcWheelFree removes them */
    f32 anim_frame;                     /* 0x1588: anim_set[0]'s frame: +1 per frame (vcWheelAnimThink), requested by vcWheelStartLoopAnim /
                                         *  vcWheelStopChargeAnim */
    f32 spin_anim_frame;                /* 0x158C: anim_set[1]'s frame: += 60 * spin, not below 0 (vcWheelUpdateSpinAnim) */
    f32 pause_anim_frame;               /* 0x1590: anim_set[3]'s frame while the machine's anims are paused (engine_off): +1 and requested once as the pause
                                         *  starts (vcWheelAnimThink), 0 at vcWheelInitAnims */
    f32 skid_ef_accum;                  /* 0x1594: sums wheel.skid_level; at attr wheel.skid_ef_interval vcWheelUpdateSkidEffect spawns effect 0x4EAC and clears
                                         *  it (VcWork.skid_ef_accum's wheel twin) */
    s32 charge_sfx;                     /* 0x1598: the charge loop sound handle (-1 none): vcWheelUpdateChargeSFX keeps VcKindXC.wheel charge_loop going through
                                         *  fn_vcUpdateSkidLoop while charging (vcWheelStartChargeSFX starts it) and
                                         *  vcStopSFX otherwise */
    u8 bump_step;                       /* 0x159C: index 0..5 into the kind attr's six bump heights (attr + 4): vcWheelUpdateSkidBump adds one to bump_height
                                         *  and steps it each frame while skid_level is nonzero; 0 at vcWheelInit */
    u8 charge_anim_on;                  /* 0x159D: anim_set[2] is applied (vcWheelThink: vcWheelStartChargeAnim puts it on while charging, vcWheelStopChargeAnim
                                         *  takes it off); VcStarWork.charge_anim_on's role */
    u8 anim_paused;                     /* 0x159E: set as vcWheelAnimThink pauses the anims while engine_off is set (anim_set[3] at pause_anim_frame), cleared
                                         *  with vcWheelStartLoopAnim / vcWheelStartSpinAnim restarting them;
                                         *  VcStarWork.anim_paused's twin */
    u8 pad159F[0x15A0 - 0x159F];
    s32 emit_timer;                     /* 0x15A0: frames toward VcWheelDesc.emit_frame2 (vcWheelThink) */
    u8 pad15A4[0x15A8 - 0x15A4];
    union {                             /* 0x15A8: four efRequest effect handles (u64: vcWheelStartBoostEffect sets, vcWheelThink polls),
                                         *  cleared by vcWheelInit */
        u64 boost_handle[4];            /* VcWheelDesc.boost_particle at each particle_bone */
    };
    union {                             /* 0x15C8: an efRequest effect handle (effect 0x3A9A6 at joint 1 while boost_applied / dash_applied: vcWheelUpdateDashEffect) */
        u64 dash_effect;
    };
    /* 0x15D0 */
    u8 rumble_on : 1;                   /* 0x80: the rider rumble kind 1 runs (vcStartRumble(p, 1, 0) -> the rider's lbRumbleAdd): vcWheelThink starts it
                                         *  while wheel.skid_level reaches attr rumble_skid_level or the charge runs on the ground at
                                         *  attr wheel.rumble_speed or more, stops it (vcStopRumble) otherwise; vcWheelStopRumble /
                                         *  vcWheelInit clear it (the star's twin is star.rumble_on, vcStarUpdateRumble
                                         *  / vcStarStopRumble) */
    u8 : 7;
    u8 pad15D1[0x15D4 - 0x15D1];
} VcWheelWork; /* 0x0C40..0x15D3 */

/* one row of VcWork.airflow_trail (0x10): up to three external airflow GObjs (grairflow.h AirflowData user data),
 * n of them in use; vcAddAirflowTrailRow pushes, vcRemoveAirflowTrail removes and frees, vcFreeAirflowTrail frees all */
typedef struct VcAirflowRow {
    s32 n;
    struct HSD_GObj* gobj[3];
} VcAirflowRow;

typedef struct VcWork {
    struct HSD_GObj* gobj;              /* 0x0000: the owner GObj (vcInitWork) */
    struct HSD_GObj* rider_gobj;        /* 0x0004: the rider GObj on the machine, NULL when empty (RiderGObj_GetLod / RiderGObj_GetCObj / RiderGObj_GetEnvSphereRadius take it) */
    struct HSD_GObj* boarding_rider;    /* 0x0008: the rider GObj getting on: the rider's Rider_LinkBoardingMachine sets
                                         * it through MachineGObj_SetBoardingRider (with RdWork.boarding_machine),
                                         * MachineGObj_OnRiderBoard makes it rider_gobj; MachineGObj_GetBoardingRider
                                         * returns it (a machine is free when both are NULL:
                                         * vcGeneratorVanishSurplus, vcGetFreeFormationMachinePos) */
    struct HSD_GObj* last_rider;        /* 0x000C: the rider that last boarded (MachineGObj_OnRiderBoard at the boarding end: vcSetLastRider(p, rider_gobj));
                                         *  a different rider replacing it, and the KO (vcOnKO: vcClearLastRider), hand
                                         *  the old one to RiderGObj_ResetStartingMachine */
    s32 kind;                           /* 0x0010: vehicle kind: indexes the two-entry wheel/star tables (vcInitWork: desc->is_bike) */
    s32 exist_num;                      /* 0x0014: the spawn serial (vcInitWork: vcExistNum, ++ per machine; hoshi MachineData.exist_num) */
    u8 slot;                            /* 0x0018: the machine's vcSlots[] index, 0x17 = none (vcAllocSlot takes the first free slot, vcTickSlotTimer /
                                         *  vcFreeSlot index it; vcInitWork inits it to 0x17) */
    u8 formation_slot;                  /* 0x0019: the City Trial formation-star table index (vcFormationMachines[], 5 entries): vcJoinFormation takes the first
                                         *  free entry when vcFormationCreateMachine spawns the machine,
                                         *  vcLeaveFormation / vcLeaveFormationToWait free it when the machine leaves
                                         *  the formation; 5 = none (vcInitWork; MachineGObj_HasFormationSlot tests it)
                                         *  */
    u8 pad1A[0x1C - 0x1A];
    s32 gen_area;                       /* 0x001C: the vcgenerator area the machine was spawned at
                                         * (vcGeneratorCreateMachine -> vcAllocSlot; -1 none):
                                         * CityTrial_GetVehicleAreaPos(area, index) in vcgenerator.c
                                         * (vcGeneratorSpawnByKind passes 0) */
    s32 gen_index;                      /* 0x0020: the vcgenerator position index (vgp->position_exist[index]:
                                         * vcGeneratorAddExist / vcGeneratorRemoveExist count it); -1 none;
                                         * MachineGObj_GetGenIndex returns it to the Wheel / Bird abilities, which pass
                                         * it back to vcGeneratorAddExist */
    u8 machine_kind;                    /* 0x0024: VcDesc.machine_kind (PlayerData.machine_kind): second index of stc_vcDataLookup (hoshi MachineData.kind) */
    u8 pad25[0x28 - 0x25];
    struct HSD_Joint* joint_desc;              /* 0x0028: data->model->joint_desc, the joint tree the model JObj is
                                         * loaded from (Machine_Create); vcanim.c / vcEnableMotionAnim walk it from
                                         * joint 4 with lbNextJoint */
    VcData* data;                       /* 0x002C: the machine data, stc_vcDataLookup[kind][machine_kind] (vcInitWork) */
    s32 state;                          /* 0x0030: the machine state id (VcStarState / VcWheelState, vcstate.h) */
    VcStateRow* common_states;          /* 0x0034: the common state rows (vcCommon_StateTable):
                                         * Machine_ActionStateChange takes row [state] below 8 (vcInitWork sets it) */
    VcStateRow* kind_states;            /* 0x0038: the family's state rows (VcKindFuncs.states): Machine_ActionStateChange takes row [state - 8] */
    VcMotion motion;                       /* 0x003C: the machine's motion (vcSetMotion(p, &motion, ..); its id -> vcGetAnimFrames) */
    VcAction action;                    /* 0x007C: the vcSetAction action: row [action] of common_actions below 0xE, of kind_actions from
                                         * 0xE (the machine debug display names it from the same split,
                                         * dbMachineInfoPrint) */
    VcActionRow* common_actions;   /* 0x0080: the common action rows vcCommon_ActionTable (vcInitWork): vcSetAction takes row [action] below 0xE */
    VcActionRow* kind_actions;     /* 0x0084: the family's action rows (VcKindFuncs.actions, vcInitWork): vcSetAction takes row [action - 0xE] */
    VcMotion motion2;                       /* 0x0088: the second motion (vcSetMotion(p, &motion2, ..), machine.c) */
    LightCtx colanim;                   /* 0x00C8: the machine's colour-anim context (lbcolanim: vcApplyColAnim on s[0],
                                         * vcApplyStateColAnim / vcApplyActionColAnim on s[1] / s[2]; vcGetTopColAnimSlot = lbcolanim_GetTopSlot(&colanim)) */
    struct LbAreaLightUser* light_user;       /* 0x0300: the machine's area-light user (vcCreateLightUser =
                                         * lbarealight_CreateUser(), vcFreeLightUser lbarealight_FreeUser(light_user),
                                         * vcInitLightUserPos fn_lbarealightuser_Update(light_user, &center)) */
    VcModelDObjs dobjs;                 /* 0x0304: the model's DObj list (vcAllocJoints allocates, vcInitJointsAndDObjs fills) */
    f32 model_scale_default;            /* 0x030C: spawn VcDesc.model_scale; model_scale is reset to it (vcFreeSlot) [karchipelago docs machine-attributes] */
    f32 model_scale;                    /* 0x0310: the current model scale (x param.model_scale to JObj_SetOrientationMtx) */
    VcJoint* joints;                      /* 0x0314: the joint table (VcJoint per model joint; count data->model->joint_num) */
    Vec3 accel;                         /* 0x0318: added to vel every frame (vcPhysicsThink) */
    Vec3 vel;                           /* 0x0324: added to pos every frame (vcPhysicsThink) */
    Vec3 push_vel;                          /* 0x0330: added to pos each frame (machine.c); set by the state phys callbacks: up * lift (vcstarmove.c), gravity_dir (JumpPush / vcStarSetPushAlongGravity), stick push (RunPushForward); cleared by vcClearPush */
    Vec3 knockback_vel;                          /* 0x033C: the hit knockback (vcdamage.c: attack dir * amount * knockback_scale), added to pos each frame, shrunk by knockback_decay (vcDecayKnockbackVel) */
    Vec3 var_extra_vel;                          /* 0x0348: added to pos with push_vel / knockback_vel (vcPhysicsThink); only cleared in C (vcClearPush) */
    Vec3 pos_delta;                     /* 0x0354: pos - prev_pos (vcShadowThink) */
    Vec3 move_accel;                    /* 0x0360: move_delta - prev_move_delta (vcShadowThink): the frame's change of
                                         * displacement; vcGetForwardAccel returns its forward part */
    Vec3 move_delta;                          /* 0x036C: a per-frame displacement (pos - prev_pos, minus ground_push / conveyor_push: vcmap.c) */
    Vec3 prev_move_delta;                          /* 0x0378: last frame's move_delta (vcShadowThink) */
    f32 lift_accum;                     /* 0x0384: reset to lift_max (vcStarOnGrounded) [karchipelago docs: lift_accum] */
    f32 lift_max;                       /* 0x0388: the clamp of lift_accum (vcstarmove.c) [karchipelago docs: lift_max] */
    f32 fwd_accel_sum;                  /* 0x038C: this frame's forward acceleration total: vcStarAddAccel / vcStarApplyAirThrust / the wheel thrust add each
                                         *  amount they put into accel along the heading; vcThink moves it to
                                         *  prev_fwd_accel_sum and clears it */
    f32 prev_fwd_accel_sum;             /* 0x0390: last frame's fwd_accel_sum (machine.c); vcStarApplyStopBrake stops a slow machine when it is 0 */
    f32 var_low_speed_accel;                           /* 0x0394: always 0 (only cleared by vcInitWork; read as a speed-blend term, vcstarmove.c / vcwheelmove.c) */
    f32 top_speed_current;              /* 0x0398: param.top_speed_ground on the ground, top_speed_air in the air (vcSetGrounded / vcSetAirborne) */
    f32 var_top_speed_add;                           /* 0x039C: always 0 (only cleared, vcInitWork / vcstar.c; added to the thrust) */
    f32 var_top_speed_range;                           /* 0x03A0: always 0 (only cleared by vcInitWork; added to the top speed, vccommon.c) */
    f32 speed;                      /* 0x03A4: the length of vel, a star only (vcStarUpdateSpeed; a wheel leaves it at 0) */
    MpContactPush ground_push;                 /* 0x03A8: the moving-ground push (mpGetFaceMoveDelta, vcstarmove.c / vcwheelmove.c) */
    MpContactPush conveyor_push;                 /* 0x03C8: the conveyor push (mpGetConveyorSpeed, vcstarmove.c / vcwheelmove.c) */
    Vec3 pos;                           /* 0x03E8: desc->pos (vcInitWork); copied to prev_pos/center/prev_center; vcPhysicsThink integrates vel */
    Vec3 prev_pos;                      /* 0x03F4: pos of the last frame (vcShadowThink) */
    Vec3 center;                        /* 0x0400: the world position of the kind's center_joint (VcKindParam.center_joint;
                                         * vcSetTransform / vcUpdateCenter): the camera visibility sphere centre
                                         * (vcIsInView), the area light, the hit-collision reset point
                                         * (vcResetCollisionHandle), the airflow trail and head-on hitbox base */
    Vec3 prev_center;                   /* 0x040C: center of the last frame (vcShadowThink); the airflow trail runs from it to center (vcSpawnAirflowTrail) */
    Vec3 forward;                       /* 0x0418: the model Z axis (vcFollowSuperJumpPath -> vcSetOrientation: (up x dir) x up) */
    Vec3 up;                            /* 0x0424: the model Y axis, normalized first (vcSetOrientation) */
    Vec3 side;                          /* 0x0430: the model X axis: up x forward (vcSetOrientation / vcSetTransform), or base_side (vcResetToBaseOrientation) */
    Vec3 base_forward;                  /* 0x043C: the frame the model axes reset to (vcResetToBaseOrientation: forward = base_forward, up = base_up, side = base_side); the env_sphere segment frame (vcCheckInitialGround / vcInitEnvSpheres) */
    Vec3 base_up;                       /* 0x0448: see base_forward (vcgx.c's drawModel: |eye . base_up| scales the var_view_scale_joint) */
    Vec3 base_side;                     /* 0x0454: see base_forward */
    VcParam param;                      /* 0x0460: the machine param block (vcGetParam(vp): vcdevice.c:271 `damage <=
                                         * vcGetParam(vp)->hp_max`), copied whole from *data->param (vcInitParam) */
    VcAttr* attr;                       /* 0x0650: the machine attribute block (VcAttr) */
    VcKindXC sound;                     /* 0x0654: the kind's sound block (VcKindData.sound: the engine level / air noise / charge loop and their SFX ids) */
    VcPatch patch;                       /* 0x0658: the kind's patch stat table (VcKindData.patch) */
    void* var_city_slip_scale;          /* 0x065C: in the City the friction slip scale is multiplied by it */
    struct HitObject* coll;             /* 0x0660: the machine hit/hurt object (clobject_AllocHandle; = ItWork/EmWork.coll; hoshi hurt_data) */
    f32 nml_stickX;                     /* 0x0664: the rider's stick (MachineGObj_SetInput) */
    f32 nml_stickY;                     /* 0x0668 */
    s32 charge_held;                    /* 0x066C: the charge input is held (MachineGObj_SetInput; read by the CheckEnter tests and the wheel steering and grip code) */
    u8 stick_down_frames;               /* 0x0670: frames nml_stickY has stayed below -stc_vcCommonParam+0xC (vcInputThink counts it up to 0xFE, resets it
                                         *  otherwise; vcClearInput clears both; vcCalcWallTurnDir compares them
                                         *  with the common param wall_turn_hold_frames) */
    u8 stick_up_frames;                 /* 0x0671: frames nml_stickY has stayed above stc_vcCommonParam->stick_tilt_y */
    u8 pad672[0x674 - 0x672];
    struct HSD_GObj* shadow_gobj;       /* 0x0674: the shadow volume (vcCreateShadow: SimpleShadow_CreateGObj) */
    VcDispGroups model_groups;          /* 0x0678: the model's display-group block (vcInitDisplayGroups inits it from
                                         * data->model->disp_groups, vcSetDisplayChannelVisible / vcParts_ShowChannel
                                         * / vcParts_ClearChannel switch its channels; = RdWork.model_groups) */
    VcDispGroupState disp_group[(0x69C - 0x684) / 2]; /* 0x0684: per display group */
    s32 ef_group[3];                    /* 0x069C: effect groups (vcAllocEfGroups: efAllocGroup each; efRequest's group argument;
                                         * vcFreeEfGroups kills them with efKillGroup; vcRequestScriptEffect picks one by `which`) */
    s32 view_ef_group;                  /* 0x06A8: an effect group drawn only in the rider's camera
                                         * (efAllocGroupWithLink, efSetGroupOnlyCObj(it, RiderGObj_GetCObj) =
                                         * efGlobal.tbl[it].only): the charge sparks 0x27C4 / 0x27C5
                                         * (vcUpdateEffects), 0x5A5B8 (fn_vcStartFinishEffect); -1 none
                                         * (vcAllocEfGroups), freed by vcFreeViewEffectGroup */
    f32 dmg_accumulator;                /* 0x06AC: += damage, clamped at 9999 (vcdamage.c) [karchipelago docs] */
    f32 heal_pending;                   /* 0x06B0: HP still to restore: vcStartHeal / vcStartFullHeal add to it,
                                         * vcUpdateHeal moves up to 1 per frame into hp (less dmg_accumulator) and
                                         * clears it at hp_max; vcUpdateZoneContacts counts it as restored */
    struct HSD_JObj* hitlag_shake_jobj;              /* 0x06B4: as RdWork.hitlag_shake_jobj (vcLoadHitlagShakeJObj / vcRemoveHitlagShakeJObj(&hitlag_shake_jobj); vcUpdateHitlagShake(&hitlag_shake_jobj, &hitlag_shake_offset)) */
    Vec3 hitlag_shake_offset;           /* 0x06B8: the shake joint's translation of the frame, added to the model when it is drawn */
    Vec3 wall_push;                     /* 0x06C4: the push a wall hit leaves on the model (vcBounceOffWallInAir: vel minus its wall-plane part, clamped to
                                         *  stc_vcCommonParam wall_push_max); vcUpdateWallPush shrinks it to zero over
                                         *  wall_push_frames, vcApplyModelOffset adds it to the model offset */
    Vec3 wall_normal;                   /* 0x06D0: that wall's normal (vcBounceOffWallInAir); when the push ends with var_wall_push_stop_vel set, vcUpdateWallPush removes vel's
                                         *  part along it */
    s32 wall_push_frames;               /* 0x06DC: frames left of wall_push (stc_vcCommonParam wall_push_frames at the hit; vcUpdateWallPush counts down) */
    s32 extra_hitlag_frames;            /* 0x06E0: hitlag frames not tied to a hit: vcSetExtraHitlag raises it (spin
                                         * panel common panel_hitlag, patch pickup powerup_hitlag) and enters hitlag;
                                         * vcUpdateHitlagTimer counts it down; while nonzero MachineGObj_IsHitlag /
                                         * IsHitlagVictim are true and vcUpdateHitlag keeps in_hitlag */
    s32 hitlag_frames;                  /* 0x06E4: hitlag frames left (vcSetHitlag from vcDmgApply, the rider's formula and cap, RdWork.hitlag_frames);
                                         *  vcUpdateHitlagTimer counts it down */
    f32 thrust;                         /* 0x06E8: vcCalcDragCoef(p, top speed, ..) (vcStarSetThrust, vcWheelSetGroundThrust); on a rail rail_thrust (vcSetRailThrust), a wheel in the air: its air_accel (vcWheelSetAirThrust) [karchipelago docs] */
    f32 ground_grip;                    /* 0x06EC: = param.ground_grip (vcstar.c / vcwheel.c) */
    f32 air_grip;                       /* 0x06F0: = param.air_grip (vcstar.c) */
    f32 var_drag_coef;                  /* 0x06F4: the drag coefficient for a force of 0.025 at param.var_drag_ref_speed, taken at the start; no reader */
    struct MpColl* env_sphere;          /* 0x06F8: the environment-collision sphere (game/mpcoll.h): mpAllocSphereHandle (vcAllocEnvSpheres), mpUpdateSweptSphereSegment(env_sphere, &pos, ..) */
    f32 lift_offset;                    /* 0x06FC: -lift_accum (vcApplyLiftPush / vcStarApplyLiftRise); env_sphere2 is swept from pos + up * it (vcProbeRideHeight) */
    struct MpColl* env_sphere2;                /* 0x0700: a second sphere, allocated with env_sphere by vcAllocEnvSpheres when the kind has one (vcInitEnvSpheres inits it, vcFreeEnvSpheres frees it) */
    Vec3 env_vel;                       /* 0x0704: env_sphere's vel (mpCollGetVel in vcWheelCollideGround); vcCheckNewWallHit picks the first
                                         *  wall face whose normal points against it */
    s32 wall_idx;                       /* 0x0710: the env_sphere wall face being handled, an index into its report's Wall faces (vcGetWallContactNum /
                                         *  vcBounceOffWallInAir reset it, vcCheckNewWallHit picks it; the mplib.h wall
                                         *  getters read face[wall_idx]) */
    s32 cur_ground_tri;                 /* 0x0714: the ground face id (vcSetGroundContact: the env_sphere's Under hit id; as RdWork.cur_ground_tri) */
    Vec3 ground_pos;                    /* 0x0718: the Under hit's position (vcSetGroundContact) */
    Vec3 prev_ground_normal;            /* 0x0724: last frame's ground_normal (vcShadowThink) */
    s32 prev_ground_material;           /* 0x0730: ground_material of the previous frame (copied each frame with the other prev values, machine.c; hoshi ground_type_prev) */
    s32 ground_material;                /* 0x0734: the ground face's material: grGetCollisionFaceMaterialId, on a rail grGetRailGroundType (0x2F at reset; hoshi ground_type_cur) */
    Vec3 ground_normal;                 /* 0x0738: grGetFaceNormal(cur_ground_tri) (vcSetGroundContact) */
    f32 ground_traction;                /* 0x0744: the ground face material's traction (grGetCollisionFaceTraction; hoshi ground_traction_cur); lerps the grip tables (vcwheelmove.c, vcstarmove.c) */
    f32 ground_reflect;                 /* 0x0748: grGetCollisionFaceReflectFactor(cur_ground_tri) (vcSetGroundContact) */
    f32 ground_friction;                /* 0x074C: the ground's material friction (GrCommonMaterial.friction:
                                         * grGetCollisionFaceFriction(face) in vcSetGroundContact,
                                         * grGetRailFriction on a rail); vcWheelApplyGroundFriction brakes the wheel by
                                         * it * attr wheel.ground_friction_scale */
    s32 adhere_face;                    /* 0x0750: the face the machine adhered to (the adhere entry vcStartAdhere);
                                         * vcStarAdhere_Coll KOs it once the face's collidable clears
                                         * (grIsFaceCollidable); -1 at init */
    s32 ground_or_air;                  /* 0x0754: 0 on the ground, 1 in the air (vcSetGrounded / vcForceGrounded, vcSetAirborne / vcForceAirborne) */
    f32 rough_ratio;                    /* 0x0758: the share of the env sphere's 3 rough-check points that hit (vcUpdateRough: hits / 3) */
    f32 rough_scale;                    /* 0x075C: the rough-check faces' mean factor (vcUpdateRough: grGetRoughScaleGround grounded / grGetRoughScaleAir
                                         *  airborne per hit, 1.0 per miss, / 3); scales thrust and yaw while
                                         *  rough_ratio != 0 */
    s32 rough_material;                 /* 0x0760: the rough zone's material (grGetRoughGroundType of the last rough
                                         * entry, vcUpdateRough) handed to vcAddSurfaceEffectDist as the surface
                                         * effect material */
    f32 gravity;                        /* 0x0764: the gravity strength at pos (grGetGravity(&pos, &gravity_dir); vcUpdateGravity / vcSetTransform) */
    Vec3 gravity_dir;                   /* 0x0768: the stage gravity direction (that call's out vector) */
    Vec3 gravity_up;                    /* 0x0774: -gravity_dir */
    Vec3 airflow_vel;                   /* 0x0780: the airflow velocity at the machine (vcUpdateAirflow:
                                         * mpComputeAirflowVector); vcGetRelativeAirflow returns airflow_vel - vel,
                                         * the air the drag terms work on */
    f32 charge_value;                   /* 0x078C: the charge meter: vcIncrementCharge adds, clamps at 1.0 [karchipelago docs machine-charge-system] */
    s32 charge_full_timer;              /* 0x0790: = param.charge_full_duration when the meter fills; at 0 the meter empties (vcChargeUpdate) */
    s32 charge_cooldown_timer;          /* 0x0794: = param.charge_cooldown_duration after the auto-discharge; no charging while nonzero */
    f32 charge_display_value;           /* 0x0798: the copy of charge_value vcApplyChargeBoost samples param.boost_gain with */
    Vec3 charge_boost;                  /* 0x079C: the charge-release boost added to accel this frame, forward * boost_gain sample (vcUpdateBoostGain; the rail dir in vcApplyChargeBoost); getter MachineGObj_GetChargeBoost */
    s32 takeoff_frames;                 /* 0x07A8: frames left of the takeoff kick: vcTakeoff sets
                                         * VcKindParam.takeoff_frames, vcThink counts down, vcApplyTakeoffAccel adds
                                         * takeoff_accel to accel while nonzero */
    Vec3 takeoff_accel;                 /* 0x07AC: the takeoff kick per frame: vcTakeoff slerps forward toward
                                         * base_forward and scales by (ground speed ratio * takeoff_speed_gain +
                                         * takeoff_speed) / takeoff_frames; added to vel at once and to accel while
                                         * takeoff_frames runs (vcApplyTakeoffAccel) */
    s32 dash_zone_id;                   /* 0x07B8: the dash zone / gate the machine is in, -1 outside (vcUpdateDashZone; hoshi boost_zone_idx) */
    f32 dash_amount;                    /* 0x07BC: the dash zone push per frame, GrCommonDash.amount scaled
                                         * (grGetDashZoneParam / grQueryDashZone with dash_dir and dash_frame):
                                         * dash_accel = dash_dir * it (vcApplyDash), the rail speed gains it
                                         * (vcmove.c), the thrust code passes it on (vcStarAddAccel,
                                         * vcWheelAddAccelAndSpin) */
    Vec3 dash_dir;                      /* 0x07C0: the zone's direction from grGetDashZoneParam / grQueryDashZone (grlib.c); zero = along forward */
    s32 dash_frame;                     /* 0x07CC: GrCommonDash.frame (scaled) from the same grlib.c getters; dash_amount is added along dash_dir while nonzero (vcApplyDash) */
    Vec3 dash_accel;                    /* 0x07D0: dash_dir * dash_amount, added to accel this frame (vcApplyDash); getter MachineGObj_GetDashAccel */
    s32 spin_panel_zone;                /* 0x07DC: the spin-panel ground zone the machine last entered, -1 off one
                                         * (vcCheckSpinPanel: a new id starts vcStartSpin and
                                         * plIncrementSpinPanelNum) */
    s32 floor_switch_zone;              /* 0x07E0: the kind-12 switch zone (grswitch.c) under the machine, -1 none (vcUpdateFloorSwitchZone: only with
                                         *  ground_contact; a new id triggers it, fn_grTriggerFloorSwitch ->
                                         *  grSwitchTrigger, with a short extra hitlag vcSetPanelHitlag) */
    s32 switch_zone;                    /* 0x07E4: the kind-13 switch zone the env sphere touches, -1 none (vcUpdateSwitchZone: a new id triggers it,
                                         *  fn_grTriggerSwitch -> grSwitchTrigger) */
    s32 copy_wheel_zone;                /* 0x07E8: the copy-wheel zone the machine is in, -1 none (vcUpdateZoneContacts: a new id gives the rider a random
                                         *  ability and plIncrementCopyWheelZoneNum; MachineGObj_GetCopyWheelZone /
                                         *  MachineGObj_SetCopyWheelZone carry it to the next star in
                                         *  Rider_ReplaceMachine) */
    s32 downforce_zone;                 /* 0x07EC: the downforce zone the machine is in, -1 none (vcUpdateZoneContacts: its push is added to vel every frame,
                                         *  a new id counts plIncrementDownforceZoneNum) */
    struct HSD_JObj* bump_jobj;         /* 0x07F0: the ground bump joint (vcCreateBumpSkidJObjs loads it):
                                         * vcRequestBumpAnim gives it a random anim of the ground material's
                                         * VcCommonData row; its translate.y is the bump (vcUpdateBumpHeight /
                                         * vcUpdateBump) */
    f32 bump_scale;                     /* 0x07F4: the picked bump amplitude: speed / common bump_ref_speed * the row bump_scale (vcRequestBumpAnim); scales translate.y */
    s32 bump_interval;                  /* 0x07F8: the distance to the next bump: the row bump_interval (vcRequestBumpAnim) */
    f32 bump_dist;                      /* 0x07FC: distance moved since the last bump (+= |move_delta| while bump_jobj is idle; vcUpdateBumpHeight) */
    f32 bump_height;                    /* 0x0800: the bump height, stepped toward bump_scale * translate.y (rough_ratio
                                         * scaled) by at most the caller max (vcUpdateBumpHeight / vcUpdateBump) */
    Vec3 bump_offset;                   /* 0x0804: bump_height along the ground normal (vcSetBumpOffset);
                                         * MachineGObj_GetBumpOffset returns it, vcApplyModelOffset adds skid_offset
                                         * and moves the model by it */
    struct HSD_JObj* skid_jobj;         /* 0x0810: the skid shake joint (vcCreateBumpSkidJObjs): vcUpdateSkidAnim gives
                                         * it VcCommonAnims.skid_anim[0 / 1] (moving to the side + / -) while skid_level
                                         * is nonzero */
    Vec3 skid_offset;                   /* 0x0814: skid_jobj's translation * skid_level (vcUpdateSkidAnim); added to bump_offset (vcApplyModelOffset) */
    struct HSD_JObj* arrow_jobj;        /* 0x0820: the arrow model: vcCreateArrow loads it from VcCommonData arrow_joint, vcSetArrowColor colours it,
                                         *  vcRenderArrow copies joints[arrow_parent]'s matrix into it and draws it */
    s32 arrow_parent;                   /* 0x0824: the joints[] index the arrow follows (vcRenderArrow);
                                         *  vcSetArrowParent sets it (VcKindParam.arrow_parent, vcStarOnAirborne) with
                                         *  the arrow child's offset */
    Vec3 local_sit_pos;                 /* 0x0828: vcGetRiderSitPos at init in the root joint's frame (Machine_Create);
                                         * MachineGObj_GetSitPos returns it through the root matrix (the rider's jump-on
                                         * / item attach target) */
    Vec3 local_center;                  /* 0x0834: center at init in the root joint's frame (Machine_Create); vcSetArrowParent adds it to param.arrow_offset */
    f32 drag_sum;                       /* 0x0840: this frame's sum of the drag / grip decelerations (vcCalcForwardDrag
                                         * and the other velocity-drag terms of vcmove.c add |force|; vcApplyRailDrag
                                         * adds the squared speed; cleared by vcThink); the star copies it to
                                         * star.air_noise_level, the air-noise level (vcstarmove.c) */
    s32 emitter;                        /* 0x0844: the emitter handle (vcInitAudio: lbaudio_AllocPlayerEmitter(5)) */
    s32 track;                          /* 0x0848: the sound track (vcInitAudio: lbaudio_AllocMachineMultiTrack; hoshi audio.track) */
    s32 track0;                           /* 0x084C: a sound track handle (vcInitAudio, vcFreeAudio) */
    s32 landing_track;                  /* 0x0850: the landing sound track (vcInitAudio allocs, vcFreeAudio stops); the nice landing (vcLand) and the drop
                                         *  (vcDrop_Enter) play their sfx on it [hoshi track3: nice landings] */
    s32 patch_track;                    /* 0x0854: the patch pickup sound track (Machine_OnTouchItem plays on it) [hoshi track4: collecting a patch] */
    s32 track1;                           /* 0x0858: a sound track handle (vcInitAudio, vcFreeAudio) */
    f32 radius;                         /* 0x085C: the emitter radius (vcInitAudio: vcGetSoundRadius(); lbaudio_SetEmitterPosition(emitter, &pos, radius); hoshi audio.radius) */
    s32 loop_fgm_instance;              /* 0x0860: the movement loop sound, VcSoundRow.rail_loop on a rail else VcSoundKind.offrail_loop (vcPlaySpawnSound, vcUpdateSurfaceLoop; hoshi audio.x860) */
    f32 loop_pitch;                     /* 0x0864: its pitch, stepped toward speed * loop_pitch_scale + loop_pitch_base (vcUpdateSurfaceLoop -> lbaudio_SetVoicePitch) */
    f32 loop_volume;                    /* 0x0868: its volume 0..1 (vcUpdateSurfaceLoop -> vcSetSFXVolume) */
    SfxId loop_fgm_kind;                  /* 0x086C: its sfx id (vcUpdateSurfaceLoop restarts the loop when the id changes) */
    f32 engine_level;                   /* 0x0870: the engine sound level, |vel|-based plus the boost term (vcStarThink / vcWheelThink); scales the engine
                                         *  loop's pitch and volume (vcaudio.c) */
    s32 engine_boost_frames;            /* 0x0874: frames left of the boost term, set from VcKindStarXC / VcKindWheelXC engine_boost_frames when a charge boost
                                         *  fires (vcStarAddBoostAccel, vcStarAddRailBoostAccel, vcwheelmove.c),
                                         *  counted down by vcStarThink / vcWheelThink */
    s32 engine_boost_charge;            /* 0x0878: charge_value at that boost; engine_level += it * engine_boost_scale while frames run */
    s32 engine_fgm_instance;            /* 0x087C: the engine loop, VcSoundKind.engine_loop (vcUpdateEngineLoop; hoshi audio.x87c_fgm_instance) */
    s32 engine_pitch;                   /* 0x0880: its pitch, <= 0x960 (vcUpdateEngineLoop -> lbaudio_SetVoicePitch) */
    f32 engine_volume;                  /* 0x0884: its volume 0..1 (vcUpdateEngineLoop -> vcSetSFXVolume) */
    s32 charge_fgm_instance;            /* 0x0888: the charge loop sound (vcUpdateAudioEmitter: played while charge_applied && charge_loop_on; hoshi audio.charge_fgm_instance) */
    SfxId charge_fgm_kind;                /* 0x088C: its sfx id, picked by charge_value against the kind table (vcUpdateAudioEmitter; hoshi charge_fgm_kind) */
    s32 ground_rumble_fgm_instance;     /* 0x0890: the ground rumble loop, VcSoundRow.ground_rumble_loop, while rough_ratio != 0 above the
                                         *  VcSoundCommon speed range (vcUpdateAudioEmitter; karchipelago machine-sound-system.md) */
    SfxId ground_rumble_fgm_kind;         /* 0x0894: its sfx id */
    s32 wind_fgm_instance;              /* 0x0898: the wind loop, VcSoundCommon.wind_loop (vcUpdateAudioEmitter) */
    f32 wind_level;                     /* 0x089C: the wind loop's level, following trail_force (sets its volume and pitch) */
    s32 rumble_fgm_instance;            /* 0x08A0: the rumble loop, VcSoundKind.rumble_loop (vcSetRumbleLoopLevel; vcInitRumbleLoop sets -1) */
    s32 skid_fgm_instance;              /* 0x08A4: hoshi audio.skid_fgm_instance (fn_vcUpdateSkidLoop) */
    CoursePos course_pos;                     /* 0x08A8 current course position (vcUpdateCoursePos: grFindCoursePosition result) */
    CoursePos prev_course_pos;          /* 0x08B4 last frame's course_pos */
    CoursePos last_course_pos;          /* 0x08C0 prev_course_pos saved when the lookup first fails (off_course set; vcUpdateCoursePos / vcInitCoursePos) */
    s32 wrong_way_frames;               /* 0x08CC: consecutive frames facing away from the course spline while moving
                                         * back (vcUpdateWrongWay); wrong_way is set at VcCommonParam
                                         * wrong_way_on_frames */
    s32 right_way_frames;               /* 0x08D0: consecutive frames not facing the wrong way while wrong_way is set
                                         * (vcUpdateWrongWay); it is cleared at wrong_way_off_frames */
    f32 slip;                           /* 0x08D4: the db machine info page 2 column "Slip" (DbCommon.dat): a star's
                                         * slip angle in degrees (57.29578 * vcGetSlipAngle, vcstar.c), a wheel's
                                         * wheel.skid_level (vcWheelCalcTireGrip) */
    f32 rev;                            /* 0x08D8: the same page's "Rev": a wheel's revolutions per minute, 60 * 60 *
                                         * wheel.spin (vcWheelUpdateSpinJoint); dummy its four "Dummy" columns */
    f32 dummy[4];                       /* 0x08DC: the page's "Dummy" columns; cleared at init, nothing else writes them */
    s32 rail_exit_timer;                /* 0x08EC: frames after leaving a rail (0x3C, vcLeaveRailAtEnd; vcThink
                                         * counts down): while nonzero vcCheckRail does not attach to a rail with the
                                         * same grGetRailGroup value as var_exit_rail_group */
    s32 var_exit_rail_group;                           /* 0x08F0 */
    VcAirflowRow airflow_trail[5];      /* 0x08F4: the airflow GObjs the machine leaves behind (vcSpawnAirflowTrail creates one per
                                         * moving frame into row 0; full rows cascade down by merging, vcAddAirflowTrailRow) */
    f32 trail_force;                    /* 0x0944: the airflow-trail (slipstream) push this frame (vcUpdateTrailForce:
                                         * common trail_force_scale * the best linked airflow force * how well the
                                         * motion follows it; colanim 0x19 while nonzero); the thrust code adds it to
                                         * the top speed (vcstarmove.c / vcwheelmove.c), wind_level follows it */
    f32 trail_ef_accum;                 /* 0x0948: trail_force summed (vcUpdateEffects): each time it passes
                                         * common trail_ef_step, param trail_effect is spawned at center_joint */
    PlBlk24 stats;                       /* 0x094C: the machine's stat block (PlayerData.stats copied whole, vcInitWork;
                                         * MachineGObj_GetStats reads it, vcDropPatches passes it on) */
    s32 temp_effect_stats[3][9];        /* 0x0970: the three temporary effects' 9 stat-level deltas:
                                         * MachineGObj_RestoreTempEffects copies the rider's
                                         * RdWork.temp_effect_stats[i] in (RiderGObj_GetTempEffect); cleared with the
                                         * slot (vcClearTempEffects) */
    s32 temp_effect_colanim[3];         /* 0x09DC: each slot's colour anim by item kind 21..26 (vcSetTempEffectColAnim;
                                         * vcApplyColAnim), ended with the slot (vcClearTempEffects) */
    PlBlk24 stats2;                       /* 0x09E8: the second stat block (PlayerData.stats2, vcInitWork) */
    s32 plus_patch_timer;               /* 0x0A0C: frames since the last plus patch, counted up to 20
                                         * (vcUpdatePatchTimers; 20 at vcInitWork): Machine_OnTouchItem plays
                                         * cpCheerPatchGet(pl, 1) for a second plus patch within 20 frames (sets 20),
                                         * else resets it to 0 */
    s32 minus_patch_timer;              /* 0x0A10: the minus-patch twin of plus_patch_timer (cpCheerPatchGet(pl, 0)) */
    s32 oneshot_cooldown;               /* 0x0A14: frames before vcPlayImpactSFX plays its one-shot again (it sets VcSoundCommon.oneshot_cooldown; counted down each frame in machine.c) */
    f32 hp;                             /* 0x0A18: set to hp_max at spawn when 0 (vcSetMaxHP); vcIsHPLow: hp < low_hp_ratio * hp_max */
    f32 desc_hp_max;                    /* 0x0A1C: VcDesc.hp_max at spawn (vcInitWork): when nonzero it replaces
                                         * param.hp_max at every param rebuild and seeds a zero hp (vcInitParam,
                                         * vcUpdateParam, vcReloadParam) */
    HitTrigger hit_trigger;             /* 0x0A20: the machine's trigger volume (Trigger_Init in vcInitHitTrigger, Trigger_ActivateAndUpdate / Trigger_UpdateMotion / Trigger_SetRadiusAndResponseScale) */
    struct HSD_GObj* yaku_gobj;              /* 0x0AF8: the gondola / cannon yaku GObj the machine rides (fn_grFindCatchYaku, grGetYakuReferencePositionAndVectors) */
    Vec3 cam_front;                     /* 0x0AFC: the front the camera follows: a star: forward on the ground, blended
                                         * toward base_forward as up tilts in the air (vcStarUpdateCamDir); a wheel:
                                         * forward projected onto the ground plane, forward itself in the air
                                         * (vcWheelUpdateCamDir); MachineGObj_GetCamFront returns it to CmCam_SetFront
                                         * (Rider_UpdateCamFromMachine) */
    Vec3 cam_up;                        /* 0x0B08: a star: up on the ground, base_up in the air; a wheel: cam_front x side on the ground, up in the air; MachineGObj_GetCamUp -> CmCam_SetUp */
    struct HSD_AnimJoint* cannon_anim;  /* 0x0B14: the cannon yaku's camera anim (grGetCannonAnimJoint(yaku_gobj,
                                         * &it) in the cannon enter vcStartCannon); MachineGObj_GetCannonAnim returns it
                                         * to CmCam_SetCannonAnim */
    s32 boost_flash_frames;             /* 0x0B18: kinds 4 / 5 (vcMakeKind): colour anim 0x1E on a charge / dash boost,
                                         * not again while nonzero (common boost_min_frames; vcUpdateEffects sets,
                                         * vcTickEffectTimers counts down); keeps the star boost anim going
                                         * (vcstar.c) */
    s32 boost_frames;                   /* 0x0B1C: frames of the boost presentation: vcExtendBoostFrames raises it (dash
                                         * zones and big charge boosts common boost_min_frames,
                                         * MachineGObj_StartAccelBonus accel_bonus_boost_frames); vcUpdateEffects spawns
                                         * 0x27BD at joint 0 while moving fast and counts down; the star boost anim
                                         * phases run while it (or boost_flash_frames) is set */
    s32 land_slope_dir;                 /* 0x0B20: vcStarLanding_Enter / the wheel landing (vcSetLandSlopeDir): where
                                         * the landing face's normal leans: 0 / 1 side + / -, 2 forward, 3 back;
                                         * the row of vcLanding_MotionTable */
    s32 land_steep;                     /* 0x0B24: the same enters (vcUpdateLandSteep): 1 when the face is outside the
                                         * slope limits scaled toward param land_slope_scale (vcIsLandableSlope == 0);
                                         * the column of vcLanding_MotionTable */
    s32 drop_level;                     /* 0x0B28: the drop enter vcDrop_Enter: the impact speed into the ground
                                         * (-ground_normal . vel) against param drop_speed1 / drop_speed2 -> 0 / 1 / 2
                                         * (sfx 0x20024 at 2); vcDropMotions is indexed by it */
    RdMash mash;                        /* 0x0B2C: the rider's mash counter type (vcStartMash starts it, vcUpdateMash
                                         * hands it to RdMash_Update, vcClearMashCount / vcClearMashChanged clear it) */
    s32 boost_hit_frames;               /* 0x0B38: frames the boost hit capsule (coll slot 1, weight) stays on after a
                                         * charge boost starts (common boost_hit_frames on the boost_applied edge,
                                         * vcUpdateBoostHitColl) */
    f32 damage_brake_scale;             /* 0x0B3C: scales the hit speed loss and the damage brake
                                         * (vcApplyHitSpeedLoss, vcApplyDamageBrake); VcWorkSave copy (vcSaveWork /
                                         * vcRestoreWork) */
    s32 wall_stuck_timer;               /* 0x0B40: hoshi machine.h name; vcTakeoff loads it from common param wall_stuck_frames, vcCheckWallStuck counts it down and only tests for wall stuck at 0 */
    f32 surface_ef_dist;                /* 0x0B44: distance left to the next surface effect: vcAddSurfaceEffectDist /
                                         * vcUpdateGroundSurfaceEffectScaled take |move_delta| * scale off it,
                                         * vcUpdateSurfaceEffect spawns the material effect at <= 0 and resets it to
                                         * common surface_ef_interval */
    s32 surface_ef_material;            /* 0x0B48: the ground material for that effect (vcSurfaceEffectTable[kind][grGetMaterialEffectColumn(it)], vcUpdateSurfaceEffect) */
    Vec3 surface_ef_normal;             /* 0x0B4C: the ground normal for that effect (vcAddSurfaceEffectDist) */
    s32 probe_tri;                      /* 0x0B58: the face id of the last ground probe (vcUpdateProbeHit / vcProbeGround sphere sweep, -1 on a miss;
                                         *  vcResetProbe copies cur_ground_tri); vcGetProbeNormal returns its normal
                                         *  */
    Vec3 probe_pos;                     /* 0x0B5C: that probe's hit position (vcResetProbe copies ground_pos) */
    Vec3 probe_center;                          /* the probe sphere's centre where it hit (grCastSphereGround's last output: start + direction * hit time; vcResetProbe copies pos); 0x0B68 */
    f32 pitch;                          /* 0x0B74: the stick pitch angle (radians), joint 2 X rotation (vcSetJointRotX):
                                         * stepped toward nml_stickX * glide_up_amount / glide_down_amount by
                                         * vcUpdateGlidePitch (vcUpdatePitch on the ground / air params); its sign picks
                                         * the takeoff slerp (vcTakeoff) */
    f32 roll;                           /* 0x0B78: the stick roll angle (radians), joint 2 Z rotation (vcUpdateRoll /
                                         * vcSteerRoll): stepped toward nml_stickY * param roll_amount; joint 1 turns by
                                         * -roll about Y and the heading yaws by roll * param roll_turn about
                                         * gravity_dir */
    f32 wall_turn;                      /* 0x0B7C: the yaw a wall hit still has to turn the machine by (vcUpdateWallTurn / vcCalcWallTurnDir: the signed
                                         *  angle from forward to the wall's tangent); vcApplyWallTurn turns forward by
                                         *  param wall_turn_rate of it per frame */
    f32 wall_reflect;                   /* 0x0B80: the wall bounce passed to vcHitWall / vcBounceOffWallInAir, added to
                                         *  the face's grGetCollisionFaceForcedReflectFactor (stc_vcCommonParam
                                         *  spin_wall_reflect on state entry: vcactionquickspinturn.c, vcactionspinturn.c) */
    f32 skid_level;                     /* 0x0B84: this frame's skid: the slip angle (vcGetSlipAngle) between lo and hi
                                         * mapped to 0..s, times t * ground speed ratio (vcSetSkidLevel; cleared by
                                         * vcThink); drives skid_jobj, the rumble loop and skid_ef_accum (the wheel adds
                                         * wheel.skid_level) */
    u32 ground_frames;                  /* 0x0B88: frames on the ground (vcThink: ++ while ground_or_air == 0) */
    u32 air_frames;                     /* 0x0B8C: frames in the air; both reset when ground_or_air changes */
    s32 accel_bonus_timer;              /* 0x0B90: frames left of the accel bonus: MachineGObj_StartAccelBonus (plStartAccelBonus, per player) loads
                                         *  accel_bonus_frames (+1 when called from a late GObj proc), vcThink counts it
                                         *  down; while nonzero vcApplyAccelBonus adds forward * accel_bonus to accel,
                                         *  vcApplyRailAccelBonus accel_bonus to the rail speed */
    s32 accel_bonus_frames;             /* 0x0B94: its length, set with accel_bonus by MachineGObj_SetAccelBonus from the GmGameParams tables (gmhandicap.c);
                                         *  saved / restored with the machine (VcWorkSave) */
    f32 accel_bonus;                    /* 0x0B98: the accel added per frame while accel_bonus_timer runs */
    f32 skid_ef_accum;                  /* 0x0B9C: skid_level summed while charging (vcStarUpdateDriftEffect /
                                         * vcwheelenvcoll.c): effect 0x4EA8 at center_joint each time it passes common
                                         * skid_ef_step */
    s32 last_patch_stat;                /* 0x0BA0: the stat of the last patch picked up (Machine_OnTouchItem:
                                         * Machine_GivePatch(kind)), -1 = none (MachineGObj_ResetStats); it wins a tie
                                         * for the machine colour (vcRefreshStatColAnim) */
    u16 charge_ef_timer;                /* 0x0BA4: the charge sparks: 0x27C5 again only at 0, then common
                                         * charge_ef_interval (vcUpdateEffects; vcTickEffectTimers counts
                                         * down) */
    u16 water_ef_timer;                 /* 0x0BA6: the water spray 240039 / 240040 while over_water again only at 0,
                                         * then common water_ef_interval (vcUpdateEffects; vcTickEffectTimers
                                         * counts down) */
    s32 heal_frames;                    /* 0x0BA8: frames of the heal colour anim (5): vcStartHeal / vcStartFullHeal
                                         * raise it (at least common heal_frames_min), vcUpdateHeal counts it down and
                                         * ends colanim 5 / sfx 0x1A at 0 */
    HitAtkRec atk_rec;                     /* 0x0BAC: the action state's attack record (game/hitcoll.h; vcClearAtkRec clears it,
                                         * vcUpdateAttackId merges the bytes of state_atk_id / action_atk_id into its id) */
    HitAtkId state_atk_id;              /* 0x0BCC: VcStateRow.atk_id of the state (Machine_ActionStateChange);
                                         * vcUpdateAttackId merges it under action_atk_id into atk_rec.id (kind / lo:
                                         * the action's when nonzero, push / rail / b40 or'd) */
    HitAtkId action_atk_id;             /* 0x0BD0: VcActionRow.atk_id of the action (vcSetAction); both cleared by vcClearAtkRec */
    VcStateCallbacks cb;                /* 0x0BD4: the state's Anim/Input/Phys/Coll callbacks */
    /* 0xBE4..0xC14 are hooks run with the work (lwz r12 / bctrl, r3 = the VcWork); every one is cleared by
     * Machine_ActionStateChange (the state change) except anim_pre_cb .. phys_pre_cb (stored by vcSetAction) and
     * var_on_interrupt (vcResetWork). */
    VcWorkFn postcoll_cb;               /* 0x0BE4: the state's proc-6 hook: vcPostCollThink (the PostColl slot, as
                                         * WnWork.postcoll / GroundYaku.postcoll_cb) runs it first; cleared by every
                                         * state change, no C writer sets it */
    VcWorkFn trigger_cb;                /* 0x0BE8: the state's proc-7 hook: vcTriggerThink (the TriggerThink slot) runs
                                         * it first, as RdWork / WnWork / GroundYaku.trigger_cb; cleared by every state
                                         * change, no C writer sets it */
    VcWorkFn anim_pre_cb;                      /* 0x0BEC: run by vcAnimThink before cb.anim; vcSetAction stores its entry's +0x8 */
    VcWorkFn input_pre_cb;                      /* 0x0BF0: run by vcInputThink before cb.input (entry +0xC) */
    VcWorkFn phys_pre_cb;                      /* 0x0BF4: run by vcPhysicsThink before cb.phys (entry +0x10) */
    VcWorkFn think;                     /* 0x0BF8: run by the proc-0 think vcThink; after the per-frame timers and vcUpdateHitlagTimer, as RdWork / WnWork.think
                                         *  */
    void (*damage_cb)(struct VcWork* p, struct HitDamage* damage); /* 0x0BFC: run by vcDmgApply with &coll->damage; after Machine_GiveDamage when the hit did damage, as EmWork / ItWork / WnWork.damage_cb */
    void (*deal_dmg_cb)(struct VcWork* p, struct HitDealt* dealt); /* 0x0C00: run by vcDmgApply with the HitDealt; the
                                         *  machine dealt damage (max_dealt; Melee Fighter::deal_dmg_cb; = RdWork.deal_dmg_cb) */
    void (*hurtbox_detect_cb)(struct VcWork* p, struct HSD_GObj** owner); /* 0x0C04: run by vcDmgApply with
                                         *  &coll->detect_owner; the chain's last branch (Melee
                                         *  Fighter::hurtbox_detect_cb; = RdWork / WnWork.hurtbox_detect_cb) */
    VcWorkFn state_on_interrupt;        /* 0x0C08: run first by vcRunInterruptCallbacks (from vcUserDataDtor and the
                                         * damage path vcInterruptByDamage), the machine's
                                         * Rider_RunInterruptCallbacks (RdWork.state_on_interrupt then
                                         * ability_on_interrupt); cleared by every state change; the super jump installs
                                         * vcSuperJumpRemovePath (vcSuperJump_Init / vcSuperJump_InitFromSave) */
    VcWorkFn var_on_interrupt;                      /* 0x0C0C: run by vcRunInterruptCallbacks after state_on_interrupt; dead (only cleared, vcInitWork) */
    VcWorkFn pre_hitlag_cb;             /* 0x0C10: run by vcEnterHitlag when it sets in_hitlag (= RdWork pre_hitlag_cb / Rider_EnterHitlag) */
    VcWorkFn post_hitlag_cb;            /* 0x0C14: run by vcExitHitlag when it clears in_hitlag (= RdWork post_hitlag_cb / Rider_ExitHitlag) */
    u8 padC18[0xC28 - 0xC18];
    ScriptSignals script_signals;       /* 0x0C28: set by the script commands MachineScript_SetFireSignal / MachineScript_SetSignal */
    f32 script_timer;                   /* 0x0C2C: the script timer when the frame command MachineScript_SetSignal ran with arg 0 (it sets frame_signal with
                                         *  it), as ItWork.script_timer / RdWork.script_timer */
    /* 0x0C30 */
    u8 prev_ground_contact : 1;         /* 0x80: ground_contact of the last frame: vcShadowThink copies it with prev_ground_normal / prev_ground_material;
                                         *  vcGroundSFXThink restarts the skid sound on a material change only while it
                                         *  is set, vcWheelJump_CheckEnter tests the slope against prev_ground_normal */
    u8 ground_contact : 1;              /* 0x40: set by vcSetGroundContact with cur_ground_tri / ground_pos /
                                         *  ground_normal, cleared by vcClearGroundContact and the contact-loss paths of
                                         *  vcmap.c (hoshi charge_is_grounded) */
    u8 floor_contact : 1;               /* 0x20: the ground under the sphere is within the slope limits (set when
                                         *  vcmap.c's check against param slope_limit_pitch / slope_limit_roll
                                         *  passes: vcGroundEnvColl / vcWheelGroundEnvCollBase / vcAirEnvColl; the rail
                                         *  states set it, vcWheelRailEnvColl / vcWheelEnterRail); cleared with
                                         *  ground_contact; ground_contact without it -> vcDrop_Enter
                                         *  (vcDrop_CheckEnter) */
    u8 : 3;
    u8 in_view : 1;                     /* 0x02: the GX pass 3 camera test (vcIsInView: the rider's own cobj, else lbcamera_IsSphereVisible); vcGX's draw passes
                                         *  and the shadow skip the machine while clear (= RdWork.in_view) */
    u8 model_dirty : 1;                 /* 0x01: the axes changed (vcSetOrientation, vcSetOrientationByForward, vcSetTransform): vcUpdateBaseVectors /
                                         *  vcUpdateModelTransform rebuild joint 0's matrix from forward / up / pos and
                                         *  clear it */
    /* 0x0C31 */
    u8 no_hit_coll : 1;         /* 0x80: vcUpdateHitColl does nothing while set, other machines' and riders' bumps skip it (vcCheckMachineBump,
                                     *  Rider_CheckMachineBump): set by vcDisableColl (fall death, KO, vanish) and
                                     *  the super jump / gondola / cannon / rebirth / state-0 enters, cleared by
                                     *  Machine_ActionStateChange (= RdWork.no_hit_coll) */
    u8 no_bump : 1;             /* 0x40: the trigger is left out of the machine / machine (vcCheckMachineBump) and rider
                                     *  / machine bumps (rdhittrigger.c) and vcGX does not draw it; cleared when the
                                     *  trigger is built (vcInitHitTrigger); no setter in C (= RdWork.no_bump, the same
                                     *  draw_switch.trigger test) */
    u8 no_machine_bump : 2;     /* 0x30: vcCheckMachineBump skips the machine / machine bump for this machine while
                                     *  nonzero: |= 2 by the damage reaction (vcdamage.c) and the quick-spin enters
                                     *  (vcActionQuickSpinTurn_Enter, vcActionSpinTurn_Enter); like no_trail,
                                     *  Machine_ActionStateChange keeps bit 2 and vcSetAction bit 1 */
    u8 no_bump_push : 1;        /* 0x08: machine and item bumps add no velocity to it (vcCheckMachineBump,
                                     *  vcCheckItemBump skip vcAddVel): set by the adhere entry vcStartAdhere, cleared
                                     *  by Machine_ActionStateChange */
    u8 no_item_pickup : 1;      /* 0x04: vcCheckItemPickup takes no power-ups while set: set by the state-7 enter vcBlueImpulseMove_Enter, cleared by
                                     *  Machine_ActionStateChange */
    u8 in_formation : 1;        /* 0x02: the machine holds a vcFormationMachines[] entry (formation_slot): set by vcJoinFormation, cleared by
                                     *  vcLeaveFormation / vcLeaveFormationToWait / vcBlueImpulseMove_Enter;
                                     *  MachineGObj_IsInFormation returns it */
    u8 replaced : 1;                    /* 0x01: a machine swapped in for another one (VcDesc.replaced: Rider_ReplaceMachine) */
    /* 0x0C32 */
    u8 is_demo : 1;                     /* 0x80: the machine of a demo player (VcDesc.is_demo, vcInitWork): always display channel 0 (vcIsFullDetail), no
                                         *  idle state (vcUpdateStopped) and no trailing-part simulation
                                         *  (vcStarWagonThink, vcStarHydraThink ..) */
    u8 charge_applied : 1;              /* 0x40: charge was added this frame (vcAddCharge / vcIncrementCharge, the fly charge vcAddChargeInAir,
                                         *  vcFillCharge); cleared each frame by vcChargeUpdate; no boost release
                                         *  while set (vcUpdateBoostGain, vcApplyChargeBoost) */
    u8 charge_loop_on : 1;              /* 0x20: the charge loop sound plays (vcUpdateAudioEmitter, only with charge_applied): set by vcAddCharge, cleared
                                         *  by vcChargeUpdate, the charge resets and the silent fly charge
                                         *  vcAddChargeInAir */
    u8 boosting : 1;                    /* 0x10: the charge is being released: set on the first boost frame by vcApplyChargeBoost / vcUpdateBoostGain (with
                                         *  vcPlayBoostSFX) and vcReady_Phys, cleared when charge_display_value runs out
                                         *  (vcDepleteCharge) or charge is gained again (vcAddCharge) */
    u8 charge_rising : 1;               /* 0x08: this frame's charge raised a meter below full (vcAddCharge / vcIncrementCharge); cleared each frame by
                                         *  vcTickEffectTimers; vcUpdateEffects spawns the charge effect
                                         *  0x27C4 while it and charge_applied are set */
    u8 disp_group_dirty : 1;            /* 0x04: a display group changed or was requested: set by vcRequestDisplayGroup (req) and vcSetDisplayGroupState (cur),
                                         *  cleared by vcApplyDirtyDisplayGroups / vcResetDisplayGroupStates;
                                         *  Machine_ActionStateChange re-applies while set (RdWork.disp_group_dirty,
                                         *  Rider_ApplyDirtyDisplayGroups) */
    u8 wrong_way : 1;                   /* 0x02: driving against the course (vcUpdateWrongWay: set after VcCommonParam
                                         *  wrong_way_on_frames facing away from the course spline while the course rate
                                         *  falls, cleared after wrong_way_off_frames; vcGetCourseDir / vcGetCourseDirAndPos flip the
                                         *  course direction while set; the clear checker counts its frames, MachineGObj_IsWrongWay) */
    u8 jumping : 1;                     /* 0x01: set only by the Wheel Jump/JumpPush enters, cleared by Machine_ActionStateChange */
    /* 0x0C33 (the named bits are cleared by Machine_ActionStateChange) */
    u8 flying : 1;                      /* 0x80: set by the Star Fly/FlyPush enters (vcStarFly_EnterFromPush, vcStarFly_Enter, ..) */
    u8 landing : 1;                     /* 0x40: set by vcStarLanding_Enter / vcWheelLanding_Enter */
    u8 perfect_landing : 1;             /* 0x20: set by vcLand on a landing within the slope limit after at least
                                         *  vcCommonParam perfect_landing_air_frames air frames (own landing effect in
                                         *  vcRequestLandingEffect, landing_track sfx); hoshi is_perfect_land */
    u8 bad_landing : 1;                 /* 0x10: set by the drop enter vcDrop_Enter (ground contact outside the slope limit), cleared by
                                         *  Machine_ActionStateChange (own landing effect in vcRequestLandingEffect);
                                         *  hoshi is_bad_land */
    u8 super_jump : 1;                  /* 0x08: set by vcSuperJump_Init / vcSuperJump_InitFromSave, run only by the Star/Wheel SuperJump enters;
                                         *  vcSaveWork then reads mv.superjump */
    u8 jump_cam : 1;                    /* 0x04: the super jump asks for the jump camera (camera kind 5, camJumpThink) while it lasts: vcSuperJump_Init's
                                         *  argument, read by MachineGObj_IsInJumpCam with jump_cam_zone */
    u8 on_rail : 1;                     /* 0x02: set by the RailRun* enters and the rail attach vcStartRailChange */
    u8 charging : 1;                    /* 0x01: set by every *Push (charge) enter, vcStarRunPush_Enter */
    /* 0x0C34 (the named bits are cleared by Machine_ActionStateChange) */
    u8 run_push_forward : 1;            /* 0x80: set only by vcStarRunPushForward_Enter / vcWheelRunPushForward_Enter, read by MachineGObj_IsRunPushForward,
                                         *  cleared by Machine_ActionStateChange */
    u8 damaged : 1;                     /* 0x40: in a damage reaction: set by vcEnterDamage (VcWork.damage), cleared with sleeping / quick_spin by each
                                         *  vcSetAction action change; no charge boost while set (vcUpdateBoostGain,
                                         *  vcApplyChargeBoost); MachineGObj_IsDamaged returns it */
    u8 sleeping : 1;                    /* 0x20: in the sleep reaction: set by vcActionSleep_Enter and vcActionDamageSleep_Enter, cleared with damaged /
                                         *  quick_spin by each vcSetAction action change; while set no quick spin starts
                                         *  (vcStartQuickSpin, vcStartSpin) and leaving the ground
                                         *  gives no takeoff boost (vcStarFly_CheckEnter, vcWheelJump_CheckEnter) (= RdWork.sleeping) */
    u8 quick_spin : 1;                  /* 0x10: in the quick spin: set by its enters vcActionQuickSpinTurn_Enter / vcActionSpinTurn_Enter (VcWork.spin);
                                         *  MachineGObj_IsQuickSpin returns it */
    u8 in_cannon : 1;                   /* 0x08: set by vcStartCannon, run only by vcStarCannon_Enter / vcWheelCannon_Enter */
    u8 in_gondola : 1;                  /* 0x04: set by vcStartGondola / vcStartGondolaFromSave, run only by the Star/Wheel GONDOLA enters
                                         *  (vcSaveWork then reads mv.co) */
    u8 boost_applied : 1;               /* 0x02: the charge boost was added this frame (vcApplyChargeBoost, vcUpdateBoostGain); cleared every frame by
                                         *  vcThink; getter MachineGObj_IsBoostApplied */
    u8 dash_applied : 1;                /* 0x01: a dash zone's dash_accel was added this frame (vcApplyDash, vcApplyRailDash, while dash_frame); cleared every
                                         *  frame by vcThink; getter MachineGObj_IsDashApplied */
    /* 0x0C35 (both cleared by Machine_ActionStateChange) */
    u8 fall_death : 1;                  /* 0x80: set by Machine_SetFallDead (Machine_CheckFallDeath: off the course) */
    u8 rebirth : 1;                     /* 0x40: set only by the rebirth vcRebirth_Enter (vcRebirth_CheckEnter on plGetRebirthReq: respawn point,
                                         *  plSetRebirthReq(0), the kind's rebirth_enter), cleared by
                                         *  Machine_ActionStateChange; the riders' *FallDeath_Anim then run their
                                         *  rebirth (Rider_IsMachineRebirth -> rdRebirth_Enter, RdWork.rebirth) */
    u8 ko : 1;                          /* 0x20: set by vcOnKO (vcCheckKO: hp reached 0) */
    u8 has_slot : 1;                    /* 0x10: the machine holds a vcSlots[] entry: set by vcAllocSlot when it takes slot, cleared by vcFreeSlot when it frees
                                         *  it; vcCheckKnockAway knocks only a slotted machine away */
    u8 adhered : 1;                     /* 0x08: set only by the adhere entry vcStartAdhere (runs the kind's adhere_enter, the stadium target / goal hooks),
                                         *  cleared by Machine_ActionStateChange; read by MachineGObj_IsAdhered (camera,
                                         *  cpu) */
    u8 knocked_away : 1;                /* 0x04: an empty machine was knocked away by a bump (vcCheckKnockAway -> vcWaitCrash_Enter: state 2 with the launch
                                         *  velocity), cleared by Machine_ActionStateChange; meanwhile it is not knocked
                                         *  again and its slot timer does not run (vcWaitVanish_CheckEnter);
                                         *  MachineGObj_IsKnockedAway returns it (the rider's boarding checks
                                         *  Rider_CanBoardMachine / vcGeneratorVanishSurplus skip such a machine) */
    u8 vanishing : 1;                   /* 0x02: set by the vanish enter vcWaitVanish_Enter (state 3, timed_vanish's slot timer ran out), cleared by
                                         *  Machine_ActionStateChange; MachineGObj_IsVanishing returns it (same boarding
                                         *  checks) */
    u8 charge_max : 1;                  /* 0x01: the ChargeMax item (kind 0x19, itChargeUpT) is active: set with a full meter by vcSetChargeItemFlags(0x19),
                                         *  cleared when its power-up slot 2 ends (vcClearTempEffect); while
                                         *  set the charge neither fills nor drains (vcAddCharge, vcDepleteCharge);
                                         *  getter MachineGObj_IsChargeMax */
    /* 0x0C36 */
    u8 charge_none : 1;                 /* 0x80: the ChargeNone item (kind 0x1A, itChargeDownT) is active: set with the meter emptied by
                                         *  vcSetChargeItemFlags(0x1A), cleared with charge_max when power-up slot 2
                                         *  ends; while set no charge is gained (vcAddCharge); getter
                                         *  MachineGObj_IsChargeNone */
    u8 candy : 1;                       /* 0x40: the Candy item (kind 0x1B, itCandy) is active: set by vcStartCandy / vcStartTempEffect(0x1B) with the
                                         *  rider's candy_timer (RiderGObj_StartCandy) and colanim 6, cleared by
                                         *  vcEndCandy when Rider_TickCandyTimer runs out (MachineGObj_EndCandy); arms
                                         *  the hit capsule (vcUpdateCandyHitColl) */
    u8 no_takeoff : 1;                  /* 0x20: vcTakeoff starts no takeoff boost (takeoff_accel) while set: set by vcUpdateZoneContacts in a
                                         *  face kind 27 zone (mpGetNoTakeoffZone) or a downforce zone
                                         *  (mpGetDownforceZone), cleared there each frame */
    u8 jump_cam_zone : 1;               /* 0x10: in a ground zone that asks for the jump camera (mpGetJumpCamZone; MachineGObj_IsInJumpCam reads it
                                         *  with jump_cam) */
    u8 cannon_cam_zone : 1;             /* 0x08: in a ground zone that asks for the cannon camera (camera kind 8, camCannonThink) before in_cannon is set
                                         *  (mpGetCannonCamZone; read by MachineGObj_IsInCannonCamZone) */
    u8 gondola_exit : 1;                /* 0x04: set by vcUpdateZoneContacts while in_gondola and the sphere touches a map face of kind 23
                                         *  (mpGetGondolaExitZone), cleared each frame there;
                                         *  MachineGObj_IsGondolaExit feeds it to the camera node (CmCam gondola_exit:
                                         *  the gondola camera exits) */
    u8 b02 : 1;                         /* 0x02: the sphere touches a zone or map face of kind 21 (vcUpdateZoneContacts); no reader */
    u8 b01 : 1;                         /* 0x01: the same for kind 28 */
    /* 0x0C37 */
    u8 coll_desc_dirty : 1;             /* 0x80: Machine_ActionStateChange re-points the hurt object's segments at the joints (vcRefreshCollisionSegments, which
                                         *  clears it) while set; cleared at spawn (vcResetWork, vcInitHurtData); no
                                         *  setter in C (= RdWork.coll_desc_dirty) */
    u8 off_course : 1;                  /* 0x40: set when grFindCoursePosition finds no course position (vcUpdateCoursePos / vcInitCoursePos save
                                         *  last_course_pos then), cleared when it finds one again */
    u8 riding_yaku : 1;                 /* 0x20: set by the gondola / cannon enters (vcStartGondola, vcStartGondolaFromSave, vcStartCannon) with yaku_gobj,
                                         *  cleared by Machine_ActionStateChange; meanwhile vcUpdateZoneContacts
                                         *  keeps yaku_gobj (no new yaku contact) and skips the cannon_cam_zone test,
                                         *  vcCheckYakuEnter skips the yaku contact */
    u8 model_hidden : 1;                /* 0x10: vcGX does not draw the model while set: set by the state 6 / cannon enters (vcBlueImpulseWait_Enter,
                                         *  vcStartCannon) and vcWaitVanish_Anim, cleared by Machine_ActionStateChange
                                         *  and vcBlueImpulseMove_Enter (as ItWork / WnWork model_hidden) */
    u8 no_shadow : 1;                   /* 0x08: vcUpdateShadowActive keeps shadow_active clear while set: set by the state 1 / 6 / cannon enters
                                         *  (vcBreakDownWait_Enter, vcBlueImpulseWait_Enter, vcStartCannon), cleared by
                                         *  Machine_ActionStateChange */
    u8 shadow_active : 1;               /* 0x04: the simple-shadow volume has a floor under it this frame (vcUpdateShadowActive / vcUpdateShadowSizeAndVis,
                                         *  cleared by vcCreateShadow at create); vcUpdateSimpleShadowRender shows it
                                         *  while set and in_view (= RdWork / EmWork / ItWork shadow_active) */
    u8 rider_hidden : 1;                /* 0x02: set only by the cannon enter vcStartCannon, cleared by Machine_ActionStateChange; the rider copies it each
                                         *  frame (Rider_UpdateHiddenByMachine -> RdWork.hidden_by_machine) and is not
                                         *  drawn */
    u8 hit_stun : 1;                    /* 0x01: damage.frames are running: set by vcSetDamage, cleared at 0 by vcActionDamage_UpdateHitStun, which leaves
                                         *  the reaction (vcResetAction) only after it and the motion end */
    /* 0x0C38 */
    u8 in_hitlag : 1;                   /* 0x80: frozen in hitlag: set by vcEnterHitlag (pre_hitlag_cb), cleared with the set by vcExitHitlag (post_hitlag_cb);
                                         *  vcAnimThink skips the anim while set (= RdWork.in_hitlag) */
    u8 rider_hitlag : 1;                /* 0x40: the rider's hitlag (vcUpdateHitlag: vcIsRiderHitlag -> RiderGObj_IsHitlagWithAbility) */
    u8 rider_hitlag_victim : 1;         /* 0x20: the rider's hitlag_victim (vcIsRiderHitlagVictim -> RiderGObj_IsHitlagVictimWithAbility) */
    u8 hitlag : 1;                      /* 0x10: own hitlag timer running (vcSetHitlag with hitlag_frames, cleared at 0 by vcUpdateHitlagTimer);
                                         *  MachineGObj_IsHitlag */
    u8 hitlag_victim : 1;               /* 0x08: set with hitlag when the hit was taken (vcDmgApply's flag); MachineGObj_IsHitlagVictim */
    u8 no_hitlag : 1;                   /* 0x04: blocks new hitlag (vcSetHitlag, vcUpdateHitlag): set by MachineGObj_DisableHitlag, cleared by
                                         *  MachineGObj_EnableHitlag (the rider's Rider_DisableHitlag /
                                         *  Rider_EnableHitlag) */
    u8 axes_reset_pending : 1;          /* 0x02: the landing / takeoff setters (vcSetGrounded, vcForceGrounded, vcSetAirborne, vcForceAirborne) defer the axes
                                         *  reset to the base frame (vcResetToBaseOrientation) when they run in a
                                         *  late GObj proc; vcThink does it next frame and clears it */
    u8 arrow_visible : 1;               /* 0x01: vcRenderArrow decides it in pass 0 (rider aboard, vcIsOwnCObj for that cobj) and draws the arrow joint
                                         *  arrow_jobj in every pass while set */
    /* 0x0C39: the state enters set these; Machine_ActionStateChange clears the one-bit flags and keeps bit 2 of the
                                         *  2-bit fields (the damage reaction's, vcdamage.c) */
    u8 no_trail : 2;                    /* 0xC0: vcAirflowTrailThink creates no slipstream trail
                                         *  (grairflow_CreateExternalGobj) while nonzero: |= 1 by the super jump /
                                         *  gondola / cannon / rebirth / fall death / KO / vanish / select / free move
                                         *  enters and vcWait_DisableFeatures, |= 2 by the damage reaction
                                         *  (vcdamage.c) */
    u8 no_body_attack : 2;              /* 0x30: no head-on / boost body attack while nonzero (vcUpdateHeadOnHitColl, vcUpdateBoostHitColl build their
                                         *  gmGetBodyattack hit slots only at 0): |= 1 by the charge / push enters
                                         *  (vcStarRunPush_Enter, the *Push_Enter / *PushStart_Enter rows) and the wait
                                         *  / KO enters, |= 2 by the damage reaction (vcEnterDamage); like no_trail,
                                         *  Machine_ActionStateChange keeps bit 2 and vcSetAction bit 1 */
    u8 no_zones : 1;                    /* 0x08: vcUpdateZoneContacts skips every env_sphere zone / face query (catch zones, downforce, heal, copy wheel,
                                         *  gondola exit, yaku contact) and vcCheckYakuEnter the yaku contact while set: set
                                         *  by the wait / KO states (vcWait_DisableFeatures, vcWaitRun_Enter,
                                         *  vcWait_EnterAir, vcDisableColl, vcBlueImpulseMove_Enter) */
    u8 no_rail_attach : 1;              /* 0x04: vcCheckRail does not attach to a rail from the response face (vcStartRail) while set; set with no_zones */
    u8 boost_hit_started : 1;           /* 0x02: the boost hit of the running boost was started: vcUpdateBoostHitColl loads boost_hit_frames when boost_applied
                                         *  begins and re-arms it when the boost is over */
    u8 engine_off : 1;                  /* 0x01: the machine is switched off: vcUpdateEngineLoop / vcUpdateSurfaceLoop stop their sound loops, the anims pause
                                         *  (vcStarUpdateAnimPause, vcWheelEngineOff sets it itself), the cruise / boost
                                         *  effects are not started and vcSelectDisplayChannel hides the running model
                                         *  part; set with no_zones by the wait states (vcWait_DisableFeatures /
                                         *  vcWaitRun_Enter / vcWait_EnterAir), cleared
                                         *  by Machine_ActionStateChange */
    /* 0x0C3A */
    u8 stopped : 1;                     /* 0x80: the machine stands still (or quick-spins): set by the kind's on_stop (vcStarOnStop) while |pos_delta| is
                                         *  below VcCommonParam.stopped_speed, cleared by vcUpdateStopped once it moves;
                                         *  the star's engine anim counts as off meanwhile (vcStarUpdateBodyEffects)
                                         *  */
    u8 no_airflow : 1;                  /* 0x40: the machine leaves no slipstream trail (vcAirflowTrailThink creates no grairflow_CreateExternalGobj) and
                                         *  linked airflow does not move it (vcUpdateTrailForce); vcStarThink keeps star.var_thrust_sum
                                         *  at 0: set at init for the rider-body kinds (rider_body:
                                         *  vcStarInitAnims Wing Kirby / Wing Meta Knight, vcWheelInitAnims Wheel
                                         *  Kirby) */
    u8 no_input : 1;                    /* 0x20: vcInputThink clears the input (vcClearInput) instead of reading it while set: set by the damage reaction
                                         *  actions 0xA / 0xB / 0xC (vcActionDamageIce_Enter, vcActionDamageSleep_Enter,
                                         *  vcActionDamageSleepEnd_Enter), cleared by each vcSetAction action change */
    u8 no_action_change : 1;            /* 0x10: vcSetAction changes no action while set: Machine_ActionStateChange sets it for a state entered with flag 0x20
                                         *  (the vanish vcWaitVanish_Enter, state 1 vcBreakDownWait_Enter) and clears it
                                         *  for every other */
    u8 colanim_on_rider : 1;            /* 0x08: vcResolveTopColAnim resolved the colour anim on the rider (Rider_ResolveColAnim) instead of the machine;
                                         *  vcClearResolvedColAnim then clears the rider's current light context and
                                         *  this flag (= RdWork.colanim_on_machine, the other way round) */
    u8 var_wall_push_stop_vel : 1;          /* 0x04: when wall_push ends vcUpdateWallPush also takes the velocity part along wall_normal away; set with a new push
                                         *  by vcBounceOffWallInAir, cleared when the face gives none */
    u8 wait_stop : 1;                   /* 0x02: set only by vcWaitStop_Enter (vcStarWaitStop_Enter / vcWheelWaitStop_Enter),
                                         *  cleared by Machine_ActionStateChange; while set the model is not moved
                                         *  (vcUpdateModelTransform) and the map collision / face response are skipped (vcUpdateZoneContacts,
                                         *  vcCheckRail) */
    u8 no_arrow : 1;                    /* 0x01: vcRenderArrow draws no arrow while set: set by the state-0 enter vcBoard_Enter, Machine_SetFallDead and the
                                         *  rebirth vcRebirth_Enter, cleared by Machine_ActionStateChange */
    /* 0x0C3B */
    u8 kirby_body : 1;                  /* 0x80: the machine is Kirby himself (Wing Kirby, star kind 0x11 in vcStarInitAnims; Wheel Kirby, wheel kind 1 in
                                         *  vcWheelInitAnims): the HP patch does not raise hp_max
                                         *  (vcAdjustAttributesStar / vcAdjustAttributesBike) and stat pickups do not
                                         *  refresh the top ground speed (Machine_GivePatch, vcGiveAllUp) */
    u8 rider_body : 1;                  /* 0x40: the machine is the rider's own body (Wing Kirby, Wing Meta Knight, Wheel Kirby, set with kirby_body /
                                         *  meta_knight_body and no_airflow): vcBreakDownWait_CheckEnter enters state 1
                                         *  (vcBreakDownWait_Enter) for it */
    u8 var_no_rail_sfx : 1;         /* 0x20: the wheels: no rail surface loop */
    u8 timed_vanish : 1;                /* 0x10: VcDesc.timed_vanish (vcInitWork): spawned past the vcgenerator's count (vcGeneratorCreateMachine's flag); vcAllocSlot
                                         *  then gives the empty machine a random slot timer (common vanish_frames_min..vanish_frames_max) and at
                                         *  0 vcWaitVanish_CheckEnter starts the vanish (vcWaitVanish_Enter); passed to
                                         *  vcGeneratorRemoveExist at free so it is not taken off the count */
    u8 snap_to_ground : 1;              /* 0x08: VcDesc.snap_to_ground (vcInitWork): vcStarInit / vcWheelInit probe 5 units down and put the machine on the
                                         *  ground found (not in the map debug mode), else it starts airborne */
    u8 over_water : 1;                  /* 0x04: on (or probing down onto) a water face, material 0x1D (vcUpdateGroundSurfaceEffectScaled /
                                         *  vcUpdateGroundSurfaceEffect; 0x14 sets it with the 0x02 bit):
                                         *  vcUpdateEffects sprays 240039 (240040 with 0x02) every
                                         *  water_ef_timer; vcTickEffectTimers clears it each frame */
    u8 over_oil : 1;                    /* 0x02: the ground face is material 0x14 (vcUpdateGroundSurfaceEffectScaled / vcUpdateGroundSurfaceEffect set it
                                         *  with over_water): vcUpdateEffects sprays EfKind_Oilripple instead of
                                         *  EfKind_Waterripple; vcTickEffectTimers clears it each frame */
    u8 meta_knight_body : 1;            /* 0x01: the machine is Wing Meta Knight (star kind 0x12, vcStarInitAnims): the damage reaction holds the charge
                                         *  (vcActionDamageSleep_Input / vcActionDamageSleepEnd_Input charge_held) and
                                         *  its mash ends in vcActionDamageSleepEnd_Enter instead of vcResetAction */
    /* 0x0C3C */
    u8 skid_colanim_on : 1;             /* 0x80: vcSetSkidColAnim runs colanim 0x18 while skid_level is nonzero and sets it; when the skid ends it restores the
                                         *  colour anim (if 0x18 is still on) and clears it */
    u8 bye_sfx_played : 1;              /* 0x40: this formation star played SFX_event_teamfly_bye (vcBlueImpulse move): vcFormationIsByeSfxPlayed asks all
                                         *  five so that only the first one does */
    u8 boost_effect_on : 1;             /* 0x20: the boost effects are alive: set after spawning them (star vcStarStartBoostEffect / vcStarUpdateBoostEffect,
                                         *  wheel vcWheelStartBoostEffect), cleared when they are killed or every handle
                                         *  has ended (vcWheelThink, vcStarThink); the cruise / emit effects pick their
                                         *  own case meanwhile */
    u8 wall_hit : 1;                    /* 0x10: a wall response ran this frame (the MpCollKind_Wall paths of
                                         *  vcmap.c: vcUpdateWallTurn / vcBounceOffWallOnCourse /
                                         *  vcBounceOffWallInAir / vcBounceOffCeiling), cleared by vcEnvCollThink before
                                         *  cb.coll */
    u8 prev_wall_hit : 1;               /* 0x08: wall_hit of the previous frame (vcThink copies it); the wall paths play the impact colanim / rumble / sfx only
                                         *  while it is clear (the first frame of a contact) */
    u8 var_wall_launched : 1;         /* 0x04: this frame's wall face threw the machine off */
    u8 full_detail : 1;                 /* 0x02: always display channel 0 (vcIsFullDetail): set for wheel machine kind 6 by vcWheelInitAnims; as
                                         *  RdWork.full_detail */
    u8 : 1;
    u8 padC3D[0xC40 - 0xC3D];
    /* 0x0C40..0x1B3F is per family (kind 0 star, 1 wheel): census of the D-form displacements in the DOL finds this
     * range only in the star code (vcStarStartLoopAnim..vcStarWagonThink: the star kind table vcStar_KindDesc hooks)
     * and the wheel code (vcWheelStartLoopAnim.. vcWheelUpdateSkidBump: the wheel table's), each with its own
     * layout: the star init vcStarInitAnims clears six VcAnimSets at 0xC74, the wheel init vcWheelInitAnims four
     * at 0xC58. */
    union {
        VcStarWork star;                /* 0x0C40: kind 0 */
        VcWheelWork wheel;              /* 0x0C40: kind 1 */
    };
    s32 fly_frames;                     /* 0x1B40: frames in the star Fly state (vcStarFly_Anim ++; the fly enters set
                                         * 0, vcStarFly_EnterFromPush attr fly_ramp_frames): vcStarFly_Phys ramps the
                                         * air impulse over attr fly_ramp_frames */
    u8 pad1B44[0x1B48 - 0x1B44];
    VcMoveVars mv;                      /* 0x1B48: per-state state (VcMoveVars) */
    union {                             /* 0x1BA0..0x1BBB, read per state family */
        VcDamageVars damage;            /* damaged (and the sleeping states' anim) */
        VcQuickSpinVars spin;           /* quick_spin */
    };
    union {                             /* 0x1BBC: the debug draw flags, as RdWork 0xA9C (dbWeaponSetDrawFlags(gobj, dbg_draw_flags); dbMachineDrawCycleA
                                         *  / dbMachineDrawCycleB set them from the debug display modes) */
        u16 dbg_draw_flags;
        struct {
    /* the last bit skips vcGX's vcIsFullDetail test */
            u8 : 7;
            u8 var_force_full_detail : 1;        /* 0x01: display channel 0 whatever the distance */
            DrawSwitch draw_switch;     /* vcGX's draw switches (no_shadow: vcUpdateShadowActive) */
        };
    };
    u8 pad1BBE[0x1BC0 - 0x1BBE];
} VcWork; /* size 0x1BC0 */

/* the machine state carried across a machine re-create (Rider_ReplaceMachine: vcSaveWork saves it from the old
 * VcWork, vcRestoreWork restores it into the new one, then the kind table's +0x58 hook gets it too).  kind: 0 none,
 * 1 gondola (in_gondola), 2 super jump, 3 cannon, 4 rail; mv holds that state's VcWork.mv words. */
typedef struct VcWorkSave {
    Vec3 vel;                           /* 0x00 */
    struct HSD_GObj* gobj;              /* 0x0C: the old machine GObj (grYakuReplaceUser re-attaches yaku_gobj from it) */
    s32 kind;                           /* 0x10 */
    s32 ground_or_air;                  /* 0x14: saved as 1 */
    struct HSD_GObj* yaku_gobj;         /* 0x0018: VcWork.yaku_gobj (gondola / cannon); vcRestoreWork restores it and re-attaches it (grYakuReplaceUser) */
    Vec3 env_sphere_pos;                /* 0x001C: vcGetEnvSpherePos out, fn_vcSnapEnvSphere in (kind 0 only) */
    s32 accel_bonus_frames;             /* 0x28: VcWork.accel_bonus_frames */
    f32 accel_bonus;                    /* 0x2C: VcWork.accel_bonus */
    f32 damage_brake_scale;             /* 0x30: VcWork.damage_brake_scale (vcSaveWork saves, vcRestoreWork restores) */
    PlBlk24 stats2;                     /* 0x0034: VcWork.stats2 */
    f32 hp;                             /* 0x58 */
    f32 heal_pending;                   /* 0x005C: VcWork.heal_pending; nonzero restarts the heal (vcStartHeal(p, 0)) in the new work */
    union {                             /* 0x60 */
        struct {                        /* VcMoveGondola, saved by vcSaveWork, restored by vcStartGondolaFromSave */
            s32 slide_frames;
            Vec3 ofs;
        } gondola;
        struct {                        /* VcMoveSuperJump's, saved by vcSaveWork, restored by vcSuperJump_InitFromSave */
            struct HSD_AnimJoint* path_anim;
            Vec3 path_pos;
            s32 blend_frames;
            f32 anim_frame;             /* path_jobj's aobj curr_frame (the restore re-requests the anim from it) */
            s32 jump_cam; /* VcWork.jump_cam */
            s32 var_strong;
        } superjump;
        struct {                        /* VcMoveRail's members, saved by vcSaveWork, restored in vcrail.c */
            s32 rail_id;                /* 0x60: VcMoveRail.rail_id */
            f32 param;                  /* 0x64: VcMoveRail.param */
            f32 speed;                  /* 0x68 */
            Vec3 pos;                   /* 0x6C */
            Vec3 lift_pos;              /* 0x78 */
            Vec3 tangent;               /* 0x84 */
            Vec3 normal;                /* 0x90 */
            Vec3 blend_offset;          /* 0x9C */
            s32 blend_frames;           /* 0xA8 */
        } rail;
    } mv;
} VcWorkSave; /* size 0xAC */

/* the machine family's callbacks: vcKindDescTable[VcWork.kind] ->
 * vcStar_KindDesc / vcWheel_KindDesc (0x98 each; the DOL
 * contents name the state entries).  Slot types are the callers' call shapes; a NULL
 * slot is skipped by every caller.  Offset names except the state entries (vcStar* / vcWheel*_Enter in both tables). */
typedef struct VcKindFuncs {
    VcStateRow* states;                     /* 0x00: the family's state table (vcStar_StateTable / _Wheel) -> VcWork.kind_states */
    VcActionRow* actions;          /* 0x04: -> VcWork.kind_actions (NULL in both) */
    void (*var_setup)(void);                 /* 0x08: run once by vcInit (NULL in both), as EmKindDesc.setup */
    VcWorkFn create;                        /* 0x0C: run by Machine_Create (vcStarInitAnims / vcWheelInitAnims) */
    VcWorkFn init;                      /* 0x10: vcStarInit / vcWheelInit (DOL table 804B1658 / 804B1C40): run by Machine_Create after `create` */
    VcWorkFn clear_vel;                       /* 0x14: run by vcClearAllVel */
    VcWorkFn var_postcreate; /* 0x18: run at the end of Machine_Create, as EmKindDesc.postcreate */
    VcWorkFn attr;                       /* 0x1C: the VcAttr copy (vcCopyCommonAttributes / vcCopyCommonAttributesBike) */
    VcWorkFn patch_stats;                       /* 0x20: the patch stats (vcAdjustAttributesStar / vcAdjustAttributesBike) */
    VcWorkFn free;                      /* 0x24: run by the machine's user-data destructor vcUserDataDtor before the pools are freed, as RdKindDesc /
                                         *  WnKindDesc.free */
    VcWorkFn on_state_change;                       /* run by Machine_ActionStateChange on every change; the star's vcStarOnStateChange clears engine_silent; as RdKindDesc.on_state_change; 0x28 */
    VcWorkFn var_post_think;            /* 0x2C: run at the end of the frame setup, after the state's think */
    VcWorkFn anim_think;                /* 0x30: vcStarAnimThink / vcWheelAnimThink: run by the machine's anim proc (machine.c) */
    VcWorkFn env_coll_think;            /* 0x34: vcStarEnvCollThink (wheel NULL): run by the env-coll proc (machine.c) */
    VcWorkFn think;                     /* 0x38: vcStarThink / vcWheelThink: run by the think proc (machine.c) */
    void (*on_grounded)(struct VcWork* p, s32 changed); /* 0x3C: landing (vcSetGrounded / vcForceGrounded; changed = it was airborne):
                                         *  the ground thrust, and on a change the landing (vcStarOnGrounded / vcWheelOnGrounded) */
    void (*on_airborne)(struct VcWork* p, s32 changed); /* 0x40: taking off (vcSetAirborne / vcForceAirborne): the air thrust, and on a
                                         *  change the take-off (vcStarOnAirborne / vcWheelOnAirborne) */
    VcWorkFn wait_enter;                       /* the riderless wait: engine off, then WaitFly / WaitRun (star) or WaitJump / WaitRun (wheel) (vcCallWaitEnter, vcEnterWait); 0x44 */
    VcWorkFn ready_enter;               /* 0x48: vcStarReady_Enter / vcWheelReady_Enter */
    VcWorkFn race_start;                       /* the countdown's GO (MachineGObj_StartRace, called with the rider's RdKindDesc.race_start): the ready states go on to run / push; 0x4C */
    VcWorkFn run_enter;                 /* 0x50: vcStarRun_Enter / vcWheelRun_Enter */
    VcWorkFn var_resume_enter;                       /* the state that fits the moment (ground or air, ridden, charging): vcEnterDefaultState after rail, zone and get-off states; as RdKindDesc.var_resume_enter; 0x54 */
    void (*restore_work)(struct VcWork* p, struct VcWorkSave* save); /* vcRestoreWork: re-enters the saved state from VcWorkSave; 0x58: vcRestoreWork */
    void (*superjump_enter)(struct VcWork* p, struct HSD_AnimJoint* a, s32 b, s32 c, s32 d, f32 f); /* 0x5C: vc*SuperJump_Enter */
    void (*rail_enter)(struct VcWork* p, f32 f); /* the rail attach (vcrail.c): RailRun or, charging, RailRunPush; 0x60 */
    VcWorkFn gondola_enter;             /* 0x64: vc*Gondola_Enter (on yaku kind 0x2E, vcCheckYakuEnter;
                                         * the VcWorkSave restore uses vc*Gondola_EnterFromSave instead) */
    VcWorkFn cannon_enter;              /* 0x68: vc*Cannon_Enter (on yaku kind 0x30) */
    VcWorkFn falldeath_enter;           /* 0x6C: vc*FallDeath_Enter */
    VcWorkFn rebirth_enter;             /* 0x70: vc*Rebirth_Enter */
    VcWorkFn breakdown_enter;           /* 0x74: vc*BreakDown_Enter */
    VcWorkFn adhere_enter;              /* 0x78: vc*Adhere_Enter */
    void (*drop_enter)(struct VcWork* p, s32 anim); /* 0x7C: vc*Drop_Enter */
    VcWorkFn on_stop;                       /* vcUpdateStopped when the machine comes to rest (VcWork.stopped); 0x80 */
    VcWorkFn restore_colanim;           /* 0x84: run at the end of every colour-anim refresh (vcUpdateColAnim, vcEndColAnim, vcColAnimThink, vcSetSkidColAnim,
                                         *  vcRefreshStatColAnim): the kind re-applies its standing glow (star
                                         *  vcStarRestoreColAnim / wheel vcWheelRestoreColAnim: colanim 0x18 while
                                         *  skidding); as RdKindDesc.restore_colanim */
    VcWorkFn start_boost_effect;        /* 0x88: vcStarStartBoostEffect / vcWheelStartBoostEffect */
    f32 (*calc_ground_accel)(struct VcWork* p, f32 speed); /* 0x8C: thrust - drag at that speed, a frame's speed gain; the machine stat page sums it into a speed curve; MachineGObj_CalcGroundAccel */
    s32 (*get_motion_id)(struct VcWork* p, s32 a); /* maps the state's motion id to the played one (star vcStarGetMotionId: the remapped sets), as RdKindDesc.get_motion_id; 0x90: vcanim.c */
    void* x94;                          /* 0x94: NULL in both */
} VcKindFuncs; /* size 0x98 */
extern VcStateRow vcStar_StateTable[];
extern VcKindFuncs* vcKindDescTable[2];

/* the machine slot table: 0x17 entries allocated by vcAllocSlots (NULL when gmGetVehicleReq() is 0); vcAllocSlot gives
 * a machine the first free slot (VcWork.slot; 0x17 = none) and, with timed_vanish, a countdown of vanish_frames_min +
 * rand(vanish_frames_max - vanish_frames_min) frames (stc_vcCommonParam); vcTickSlotTimer counts it down, vcFreeSlot
 * frees the slot, vcGetSlotGObj returns a slot's GObj. */
typedef struct VcSlotEntry {
    struct HSD_GObj* gobj;
    s32 timer;                          /* -1 = none */
} VcSlotEntry;
extern VcSlotEntry* vcSlots;

struct HSD_ObjAllocData;
extern struct HSD_ObjAllocData vc_joint_alloc_data;
extern struct HSD_ObjAllocData vc_dobj_alloc_data;
extern struct HSD_ObjAllocData vc_attr_alloc_data; /* VcWork.attr */

#endif
