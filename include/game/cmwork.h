#ifndef GAME_CMWORK_H
#define GAME_CMWORK_H

/*
 * Camera objects (camera.c / cmlib.c).  A camera is a GObj (CmGlobal.gobj[number], number < Cm_Camera_Max)
 * whose user data is a CmCamera ("cp", 0x118 bytes from CmGlobal.alloc0, created by camCreate).  cp->maindata
 * is the camera's CmMainData (0x488 bytes from CmGlobal.alloc3, camAllocData; `kind` indexes the per-kind
 * function table cmKindDescTable); maindata->next chains a queued
 * CmMainData (HAL "data0", camStopBlend).  CmCam is the 0xE8-byte node of CmGlobal.list (alloc2, CmCam_Alloc);
 * CmMainData.node/x98 point at nodes and a node's `cameras` has bit `number` set for each camera using it.
 * HAL names where an assert string gives one (cp->maindata, param->up, Cm_Camera_Max), the rest keep their
 * offset (xNNN).
 */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/flagbits.h"
#include "game/cmglobal.h"
#include "game/grcoursespline.h"
#include "game/rdstate.h"
#include "game/lbcamera.h"
#include "sysdolphin/baselib/cobj.h"

#define Cm_Camera_Max 32
/* cmreplay.c asserts */
#define Cm_Player_Max 5
#define Cm_ReplayData_Max 0x100
#define CmNumber_None -1
#define Cm_Replay_Type_None -1

/* CObj eye/interest/up/fov set ("param->up", camValidateParam) */
typedef struct CmCameraParam {
    Vec3 interest;                      /* 0x00: HSD_CObjGetInterest (camCreate) */
    Vec3 eye;                           /* 0x0C: HSD_CObjGetEyePosition */
    Vec3 up;                            /* 0x18 */
    f32 fov;                            /* 0x24 */
} CmCameraParam; /* size 0x28 */

/* 0x84..0x93: the view offset camApplyOffset applies around the attached node (kind_param -> adj_param); saved and
 * restored as one block (camCreateAnimCamera, cmanimation.c).  dist is also kept per player for kinds 1 and 9 and restored
 * from there (camGetSavedOffsetDist). */
typedef struct CmViewOffset {
    u8 var_apply : 1;                   /* 0x84: camApplyOffset applies it */
    u8 pad85[3];
    f32 yaw;                            /* 0x88: eye and interest rotated by it about up */
    f32 dist;                           /* 0x8C: added to the eye's distance from the node */
    f32 height;                         /* 0x90: interest moved along up by it */
} CmViewOffset;

typedef struct CmCam {
    struct CmCam* next;                 /* 0x00: CmGlobal.list chain */
    s32 x4;
    Vec3 base_pos;                      /* 0x8: the target object position (CmCam_SetBasePos: MachineGObj_GetPos /
                                         * RdWork pos), vs pos (the joint-offset point the cameras follow);
                                         * camCollideEye checks walls from it (0,0,0 = use pos) */
    Vec3 pos;
    Vec3 front;
    Vec3 up;
    Vec3 pos_delta;                     /* 0x38: the target's movement this frame (CmCam_SetPosDelta: RdWork pos_delta, or MachineGObj_GetPosDelta + vel) */
    Vec3 hist[6];                       /* 0x44: ring buffer, hist[cur] (CmCam_AddMoveDelta) */
    f32 var_machine_roll;               /* 0x8C: the machine joint 1's Z rotation (fed by the machine feeder) */
    f32 x90;
    f32 cam_sphere_radius;              /* 0x94: the target's in_view sphere radius (CmCam_SetCamSphereRadius: VcParam
                                         * cam_sphere_radius / RdWork cam_sphere_radius; 1.0 at init); the eye pulls
                                         * back by (it - 1.7) * param sphere_pullback_gain (getBoost2) */
    f32 x98;
    s32 x9C;
    u32 cameras;                        /* 0xA0: bit `number` per camera that uses this node */
    s8 cur;                             /* 0xA4 */
    s8 tail;                            /* 0xA5 */
    s16 player;                         /* 0xA6: player number, 5 = none (camGetPlayer, camGetByPlayer) */
    /* the target-state flags fed each frame by the two node feeders only, Rider_UpdateCamFromMachine (the machine:
     * VcWork via MachineGObj_*) and Rider_UpdateCamFromRider (a rider on foot: RdWork; 0 for every machine-only flag).
     * */
    /* 0x00A8 */
    u8 var_updated : 1;         /* 0x80: set by every feeder */
    u8 charging : 1;                    /* 0x40: MachineGObj_IsCharging (CmCam_SetCharging) */
    u8 grounded : 1;                    /* 0x20: ground_or_air == 0 (CmCam_SetGrounded) */
    u8 jumping : 1;                     /* 0x10: the camera debug line shows it as "J" (dbCameraPrintData); the rider's
                                         *  jumping ("JP", CmCam_SetJumping from Rider_UpdateCamFromRider; the machine
                                         *  feeder sets 0) */
    u8 airborne : 1;                    /* 0x08: MachineGObj_IsFlying || IsInSuperJump || IsJumping / the rider's flying
                                         * (CmCam_SetAirborne) */
    u8 landing : 1;                     /* 0x04: MachineGObj_IsLanding / the rider's landing (CmCam_SetLanding) */
    u8 jump_cam_zone : 1;               /* 0x02, 0x01: the machine is in the jump camera zone "1" / "2" (dbCameraPrintData; the feeders pass MachineGObj_IsInJumpCam); either one enters */
    u8 second_jump_cam_zone : 1;        /* camera kind 5 (camPushSituationKind) */
    /* 0x00A9 */
    u8 on_rail : 1;                     /* 0x80: MachineGObj_IsOnRail (CmCam_SetOnRail; rail_id / rail_t = its rail data) */
    u8 on_rough : 1;                    /* 0x40: MachineGObj_IsOnRough (CmCam_SetOnRough; rider 0, cleared at alloc); shown as "R" (dbCameraPrintData); no
                                         *  camera kind reads it */
    u8 in_gondola : 1;                  /* 0x20: MachineGObj_IsInGondola (CmCam_SetInGondola) */
    u8 gondola_exit : 1;                /* 0x10: VcWork gondola_exit (CmCam_SetGondolaExit; rider 0): the gondola camera (kind 7) is left (camGondolaThink) and
                                         *  not entered (camPushSituationKind) while set */
    u8 cannon_cam_zone : 1;             /* 0x08: VcWork.cannon_cam_zone (MachineGObj_IsInCannonCamZone -> CmCam_SetCannonCamZone; rider 0): the cannon camera (kind 8) is
                                         *  entered (camPushSituationKind) and kept (camCannonThink) while it or in_cannon is set */
    u8 in_cannon : 1;                   /* 0x04: MachineGObj_IsInCannon (CmCam_SetInCannon) */
    u8 on_foot : 1;                     /* 0x02: the rider is walking (CmCam_SetOnFoot from Rider_SetCameraOnFoot): camPushSituationKind pushes the walk camera
                                         *  (kind 6) while set; cmonfoot.c leaves it when clear */
    u8 falling : 1;                     /* 0x01: Rider_IsFalling (CmCam_SetFalling) */
    /* 0x00AA */
    u8 fall_death : 1;                  /* 0x80: MachineGObj_IsFallDeath / RiderGObj_IsFallDeath (CmCam_SetFallDeath) */
    u8 adhered : 1;                     /* 0x40: MachineGObj_IsAdhered (CmCam_SetAdhered; rider 0): kind 1 counts it as
                                         *  airborne and camObjectiveThink takes the other C-stick yaw limit (param
                                         *  ctrl_yaw_max_adhered) */
    u8 var_no_roll : 1;         /* 0x20: the roll goal is not updated */
    u8 : 5;
    u8 padAB;
    Vec3 bump_offset;                   /* 0xAC: MachineGObj_GetBumpOffset (CmCam_SetBumpOffset; rider 0, cleared at init) */
    Vec3 dash_accel;                    /* 0xB8: MachineGObj_GetDashAccel (CmCam_SetDashAccel; rider 0); the debug line's "da" */
    Vec3 charge_boost;                  /* 0xC4: MachineGObj_GetChargeBoost (CmCam_SetChargeBoost; rider 0); "ca" */
    CopyKind copy_kind;  /* 0x00D0: the target's copy_kind (CmCam_SetCopyKind; both feeders) */
    f32 wheel_steer;                    /* 0xD4: MachineGObj_GetWheelSteer (CmCam_SetWheelSteer; rider 0) */
    f32 charge;                         /* 0xD8: MachineGObj_GetCharge (CmCam_SetCharge; rider 0) */
    s32 rail_id;                        /* 0xDC: MachineGObj_GetRailId while on_rail (CmCam_SetRail; -1 none) */
    f32 rail_t;                         /* 0xE0: MachineGObj_GetRailParam while on_rail (CmCam_SetRail) */
    struct HSD_AnimJoint* cannon_anim;  /* 0xE4: MachineGObj_GetCannonAnim's anim (CmCam_SetCannonAnim; rider 0): the cannon camera's joint anim (camCannonUpdateGoal) */
} CmCam; /* size 0xE8 */

/*
 * CmMainData 0x180..0x487 is HAL's per-kind union `u` (cmreplay.c asserts
 * "data->u.replay.now.type!=Cm_Replay_Type_None||data->u.replay.next.type!=Cm_Replay_Type_None").
 * One member per camera kind (CmMainData.kind indexes the kind function table
 * cmKindDescTable: {unused, init, control, update_goal, update_view, destroy} x 12). Members still called
 * xNNN keep their CmMainData offset.  Only `replay` (cmreplay.c) and `anim`
 * (cmanimation.c, camAnimInit asserts "cobj") have HAL names; the other kinds are named by their index.
 */

/* kind 1: 0x800BCBA4..0x800C2BF0 (init camObjectiveInit, camObjectiveThink, camObjectiveUpdateGoal, camObjectiveUpdateView) */
typedef struct CmKind1Ray {
    Vec3 dir;
    Vec3 pos;
} CmKind1Ray; /* camObjectiveProbeCourse's three probes */

typedef struct CmMainKind1 {
    Vec3 eye;                           /* 0x180: eased toward goal_param's eye, copied to kind_param.eye (camObjectiveUpdateView) */
    Vec3 interest;                      /* 0x18C: eased toward goal_param's interest, copied to kind_param.interest */
    f32 x198;
    f32 roll;                           /* 0x19C */
    f32 dist_ratio;                     /* 0x1A0: the eye distance as a fraction of param eye_dist_min..eye_dist_max
                                         * (init from eye_dist); camObjectiveCalcEyeDist returns dist_ratio * (max -
                                         * min) + min + pullback as the eye distance */
    f32 x1A4;
    f32 x1A8;
    f32 prev_speed;                     /* 0x1AC: last frame's speed (|node pos_delta| made perpendicular to node up,
                                         * stored at the end of camObjectiveUpdateGoal); the speed change feeds
                                         * camObjectiveUpdateTilt (tilt) and camObjectiveCalcEyeDist (charge look pitch)
                                         * */
    Vec3 prev_move_dir;                 /* 0x1B0: move_dir at the end of the last frame (camObjectiveUpdateGoal) */
    Vec3 move_dir;                      /* 0x1BC: the node pos_delta direction in the plane perpendicular to up, turned toward at most 3 deg per frame (camObjectiveUpdateMoveDir) */
    Vec3 dir;                           /* 0x1C8 */
    Vec3 eye_base;                      /* 0x1D4: the eye before its height lift: base + eye_dir * eye distance
                                         * (camObjectiveUpdateGoal; eye = eye_base + up * height);
                                         * camObjectiveApplyPitch pitches about a pivot on the target -> eye_base line
                                         * */
    Vec3 eye_dir;                       /* 0x1E0: the eye direction from the base point, turned toward dir by param eye_dir_rate of the angle per frame, further when it would stay more than var_eye_dir_max_lag deg behind */
    f32 x1EC;
    s16 charging_timer;                 /* 0x1F0: param charging_hold_frames while the node charges or has the Wheel copy, counted down after; the debug line's "P" */
    u8 pad1F2[2];
    Vec3 x1F4;                          /* dead (only cleared, cmobjective.c) */
    f32 x200;
    f32 x204;
    f32 x208;
    f32 interest_dist;                  /* 0x20C: the interest lead along front (interest = base - dir * interest_dist + up * interest_height); set on reset */
    f32 pullback_vel;                   /* 0x210: pullback's velocity: += the dash / charge-boost impulse, cmCalcApproachVel back toward 0 (camObjectiveCalcEyeDist) */
    f32 pullback;                       /* 0x214: extra eye distance while dash_accel / charge_boost act (at most param
                                         * pullback_max); also widens the fov by pullback * pullback_fov
                                         * (camObjectiveCalcEyeDist) */
    f32 x218;
    f32 x21C;
    f32 pitch;                          /* 0x220: the rig pitch: eye, interest and up turn by it about the side axis
                                         * around a pivot param pitch_pivot_dist_pos / _neg from pos along the eye_base
                                         * line (camObjectiveApplyPitch); eased toward the course slope
                                         * (camObjectiveGetSlopePitch) + the event tilt (camObjectiveGetEventPitch),
                                         * clamped by param pitch_max / pitch_min; the debug line's "cr" (degrees) */
    f32 pitch_vel;                      /* 0x224: pitch's per-frame step (cmCalcApproachVel with param pitch_speed / pitch_accel) */
    f32 ground_dist;                    /* 0x228: the distance to the ground below pos (probe along -node up, param
                                         * ground_probe long), eased by at most ground_dist_step per frame
                                         * (camObjectiveUpdateGoal) */
    Vec3 front;                         /* 0x22C: the heading: node front made perpendicular to up, turned toward per frame; dir = -front (camObjectiveUpdateGoal) */
    s32 airborne;                       /* 0x238: ground_dist > param air_height or the node is airborne / jumping / adhered (camObjectiveUpdateGoal); the debug line's "F" */
    s32 var_looping;                    /* 0x23C: set while the machine's up and front both have a dot product below 0.17 with the camera's; the debug line shows it as "L" */
    f32 x240;
    Vec3 pos;                           /* 0x244 */
    Vec3 prev;                          /* 0x250 */
    Vec3 x25C;                          /* dead (only cleared, cmobjective.c) */
    CoursePos course;                   /* 0x268: the camera position on the course splines (grFindCoursePosition from pos;
                                         * id -1 = none; t is the splArcLengthPoint parameter) */
    s32 course_far_timer;               /* 0x274: frames the course point (course) was more than 30 from pos; over 30 drops the course (camObjectiveUpdateGoal) */
    u8 pad278[4];
    Vec3 up;                            /* 0x27C: the rig up axis: eased toward node up, blended to -gravity by air_blend (camObjectiveCalcUp, camObjectiveUpdateGoal) */
    f32 prev_slip_angle;            /* 0x288: the last frame's slip angle (stored beside prev_move_dir / prev_speed) */
    f32 down_dist;                      /* 0x28C: the base point is pos + down * down_dist; eased toward ground distance * param down_ratio (camObjectiveUpdateGoal) */
    Vec3 down;                          /* 0x290: unit vector eased toward -node up (gravity while airborne) (camObjectiveUpdateGoal) */
    f32 up_ofs;                         /* 0x29C: eye and interest lift along up (camObjectiveUpdateView): accumulates
                                         * the lag of lag_dir (the movement direction followed at most 1.5 deg per frame)
                                         * behind the movement, decays; the debug line's "uo" (camObjectiveUpdateUpOfs)
                                         * */
    f32 x2A0;
    f32 x2A4;
    f32 x2A8;
    f32 look_pitch;                     /* 0x2AC: the interest turned about the eye by it (side axis); eased toward the
                                         * dash / charge-boost or the charge deceleration target
                                         * (camObjectiveCalcEyeDist out1) */
    s32 x2B0;
    s32 x2B4;
    u32 quake;                          /* 0x2B8: lbquake source id (lbQuakeCreateOffsetSrc under cp->quake_listener; lbQuakeFreeSrc frees it) */
    f32 quake_phase;                    /* 0x2BC: the shake's phase: += its speed each frame; sin -> lbquake offset, cos -> quake_dist (camObjectiveUpdateQuake) */
    s32 quake_timer;                    /* 0x2C0: the shake's frame counter: hold until param quake_hold, then fade over quake_fade_len (camObjectiveUpdateQuake) */
    s32 quake_fade_len;                 /* 0x2C4: the shake's fade length in frames: param quake_fade_min at start, +1 per held frame up to param quake_fade_max */
    f32 quake_dist;                     /* 0x2C8: the shake added to the eye distance (camObjectiveUpdateView); camObjectiveUpdateQuake cos part * param quake_dist_scale */
    f32 quake_level;                    /* 0x2CC: the shake strength: raised to the impulse, decays by param quake_decay per frame (camObjectiveUpdateQuake) */
    Vec3 x2D0;                          /* dead (only cleared, cmobjective.c) */
    Vec3 course_dir;                    /* 0x2DC: the course spline tangent at course.t, turned toward by 0.1 of the angle per frame (camObjectiveProbeCourse) */
    Vec3 x2E8;
    CmKind1Ray ray[3];                  /* 0x2F4 */
    s16 x33C;
    s16 x33E;
    s16 x340;
    s16 x342;
    f32 x344;
    u8 pad348[0x3E4 - 0x348];
    s16 x3E4;
    s16 x3E6;
    s16 x3E8;
    u8 pad3EA[2];
    f32 tilt;                           /* 0x3EC: the eye tilt (0..1 of param tilt_angle): eye turned about the side
                                         * axis around a point below it, interest and up by half
                                         * (camObjectiveUpdateGoal); driven by camObjectiveUpdateTilt (charge /
                                         * acceleration); the debug line's "tp" */
    f32 x3F0;
    f32 x3F4;
    f32 x3F8;
    f32 x3FC;
    Vec3 lag_dir;                       /* 0x400: the movement direction (pos - prev, kept within 60 deg of node front),
                                         * followed at most 1.5 deg per frame; k * sin(the angle it lags behind)
                                         * accumulates into up_ofs (camObjectiveUpdateUpOfs) */
    s32 x40C;
    s32 tilt_state;                     /* 0x410: tilt's phase (camObjectiveUpdateTilt): 0 rise / settle, 1 drop to param tilt_drop_min, 2 return to 0 */
    f32 var_jump_blend;                 /* 0x414: 0 at a jump, rises to 1 in the air */
    f32 air_blend;                      /* 0x418: 0..1, +0.01 per frame while airborne, -0.01 otherwise: blends up
                                         * toward -gravity (camObjectiveCalcUp) and fades the course pitch out
                                         * (camObjectiveUpdateGoal) */
    f32 interest_lift;                  /* 0x41C: the interest raised along node up (made perpendicular to the view) by it (camObjectiveApplyLift), at most interest_lift_max */
    f32 eye_drop;                       /* 0x420: the eye lowered along node up (made perpendicular to the view) by it (camObjectiveApplyLift), at most eye_drop_max */
    f32 interest_lift_max;              /* 0x424: interest_lift's cap: +0.01 per frame up to param interest_lift_max, shrinks while airborne (camObjectiveApplyLift) */
    f32 eye_drop_max;                   /* 0x428: eye_drop's cap: +0.01 per frame up to param eye_drop_max, shrinks while airborne (camObjectiveApplyLift) */
    f32 side_shift;                     /* 0x42C: eye and interest moved along the side axis by it (* param
                                         * side_shift_eye / side_shift_interest); eased toward the angle between the
                                         * view and node front (camObjectiveGetAirSideShift, airborne) or the course
                                         * (camObjectiveGetCourseSideShift) */
    f32 roll_goal;                      /* 0x430: roll's target: accumulates the change of the sideways movement, wrapped / clamped (camObjectiveUpdateRollGoal) */
    Vec3 prev_eye;                  /* 0x434: goal_param.eye of the last frame (beside prev_side_move) */
    f32 prev_side_move;                 /* 0x440: last frame's sideways movement (node move history . side axis) (camObjectiveUpdateRollGoal) */
    f32 slip_angle;                     /* 0x444: angle between the movement (node pos_delta made perpendicular to up)
                                         * and node front (camObjectiveUpdateGoal); the debug line's "sl" (degrees) */
    f32 x448;                           /* the debug line's "ar" (dbCameraPrintData) */
} CmMainKind1; /* 0x180..0x44B */

/* kind 2: 0x800BC430..0x800BCBA0 */
typedef struct CmMainKind2 {
    f32 zoom;                           /* 0x180: the debug display's " zoom" row (dbCameraPrintData kind 2, "subjective") */
    f32 pan;                            /* 0x184: its " pan" row; stepped toward pan_target by at most param subjective_pan_step a frame, wrapped to -1..1 (camSubjectiveUpdateGoal) */
    f32 pan_target;                     /* 0x188: pan's target from the stick angle: 0.5 - atan2(y, x) / pi (cmsubjective.c), 0 when released */
    Vec3 front;                          /* eased toward the node's front (camSubjectiveUpdateGoal) */
    Vec3 up;                          /* eased toward the node's up; copied to goal_param.up (camSubjectiveUpdateGoal) */
} CmMainKind2;

/* replay (kind 3, cmreplay.c 0x800C2BF4..0x800C9294) */
typedef struct CmReplaySel {
    s32 type;                           /* Cm_Replay_Type_None .. */
    s32 a;
    union {
        s32 b;
        struct CmRegion* region;        /* type 6: the region shot */
    };
} CmReplaySel;

typedef struct CmMainReplay {
    CmReplaySel now;                    /* 0x180: "data->u.replay.now.type" */
    CmReplaySel next;                   /* 0x18C: "data->u.replay.next.type" */
    /* 0x198..0x1C1 are named after the debug display's labels (dbcamera.c dbCameraPrintData kind 3: "be2"/"be1"/"pl
     * f%d p%d"/"fr %d/%d"/"sh %d/%d") and their use in camReplayUpdateShot / camReplayThink. */
    CmReplaySel prev1;                  /* 0x198: "be1": the shot before `now` (camReplayUpdateShot shifts now -> prev1 -> prev2) */
    CmReplaySel prev2;                  /* 0x1A4: "be2": the shot before prev1 */
    s32 frame;                          /* 0x1B0: "fr": frames since `now` became current (0 when a blend completes, vs the type's limit) */
    s32 total_frame;                    /* 0x1B4: "fr": frames since the replay camera started (camReplayUpdateGoal; % 600 forces a pick in stadium/trial) */
    s32 blend;                          /* 0x1B8: "sh": frame of the now -> next blend (camReplayBlend: t = blend / blend_len) */
    s32 blend_len;                      /* 0x1BC: "sh": blend length in frames (0x78, or 0 = cut) */
    u8 player;                          /* 0x1C0: "p": the followed player (node = plGetRiderCam(player)) */
    u8 fixed_player;                    /* 0x1C1: "f": a fixed player from the start arg (5 = none); camReplayGetPlayer returns it when set */
    u8 next_player;                     /* 0x1C2: the player to switch to (5 = none): copied to `player` on a change (camReplayThink) */
    u8 pad1C3;
    s32 lost_timer;                     /* 0x1C4: frames the followed player was not pickable (> 300 switches, camReplayThink) */
    u16 shot_mask;                      /* 0x1C8: the start arg's allowed shots: the front / orbit / pan / group / drag
                                         * picks give type -1 while (mask & 3) == 0, camReplayRegionPick while (mask &
                                         * 0xB) == 0 */
    u8 var_shot_done : 1;               /* 0x1CA: the shot ended (camReplayUpdateShot's result): the next is picked */
    u8 var_cut_request : 1;             /* the drag shot asks for a new pick (a jump camera zone) */
    u8 auto_player : 1;                 /* the replay picks the player itself (camReplayGetPlayer, camReplayThink) */
    u8 var_show_player_cam : 1;         /* the player's own camera is shown instead of a shot */
    u8 var_auto_return : 1;             /* it goes back to the shots by itself */
    u8 mode : 2;                        /* camReplayGetZoomStick: 0/1 pad, 2 none */
    u8 b01 : 1;
    u8 pad1CB;
    f32 zoom;                           /* 0x1CC: the C-stick Y zoom, 0.5 .. 1.5 (camReplayThink), copied to every CmCamera.fov_scale of the same viewport; 0 at start */
    s32 list[10];                       /* 0x1D0 (count < Cm_ReplayData_Max) */
    struct CmRegion* region;            /* 0x1F8: type 6: the region shot (camReplayRegionApply from the pick, camReplayRegionUpdate) */
    f32 t;                              /* 0x1FC: type 6, region mode 2: the camA .. camB blend, 0 at apply, += 0.001 x region->speed per frame, at most 1 (camReplayRegionUpdate) */
    u8 pad200[0x20C - 0x200];
    /* per-type state (var_cmReplayTypeDescs's apply/update pairs). */
    Vec3 front;                         /* 0x20C: type 3: eased toward node->front, at most a fixed angle per frame (camReplayGroupUpdate) */
    Vec3 center_ofs;                    /* 0x218: type 3: eased offset from the player to the nearby players' centre, added to the interest */
    Vec3 eye;                           /* 0x224: type 5: the eye, pulled to a fixed distance from the player each frame (camReplayDragUpdate) */
    Vec3 var_up;                        /* 0x230: the node's up */
    f32 progress;                       /* 0x23C: type 2: 0 .. 1 side pan, done at 1 (camReplayPanUpdate) */
    f32 angle;                          /* 0x240: type 1: the eye's orbit angle about up, 0 at apply (camReplayOrbitUpdate) */
} CmMainReplay;

/* anim (kind 4, cmanimation.c 0x800C92A0..0x800C9A48) */
typedef struct CmAnimDesc {
    union HSD_CObjDesc* cobjdesc;       /* HSD_CObjLoadDesc (camAnimInit) */
    struct HSD_CameraAnim** anims;      /* HSD_CObjAddAnim(cobj, anims[n]) (camAnimInit) */
} CmAnimDesc;

typedef struct CmAnimData {
    s32 base_kind;                      /* 0x180: the kind switched back to at the end (camAnimThink); camAnimInit from
                                         * its argument, which cmlib.c fills with the camera's base_kind */
    CmAnimDesc* desc;                   /* 0x184 */
    s32 frame;                          /* 0x188: 0 at start, +1 per step (camAnimUpdateGoal); the debug menu's " frame%d" */
    f32 mtx[3][4];                      /* 0x18C */
    Vec3 rotation;                      /* 0x1BC: HSD_MtxGetRotation(mtx); turns the CObj's up vector (camAnimUpdateGoal) */
    struct HSD_CObj* cobj;              /* 0x1C8 */
    s32 blend_len;                      /* 0x1CC: camAnimThink ends the anim this many frames before its end frame and
                                         * blends out over them (camStartFrameBlend; 0 = cut); camAnimInit from its
                                         * argument (cmlib.c: 0x28 / 0x1E / the kind-4 blend getter camGetAnimBlendFrames) */
    s32 restore_len;                    /* 0x1D0: with `restore`: the frames of the viewport restore at the end
                                         * (camStartViewportRestore; camCreateAnimCamera's last argument) */
    CmCameraParam restore_param;        /* 0x1D4: with `restore`: the player's camera's kind_param at the start; never read (camAnimThink takes restore_camera's kind_param of that frame) */
    s32 restore_camera;                 /* 0x1FC: with `restore`: the camera whose view the anim camera was started from
                                         * (camCreateAnimCamera: the player's camera) and copies back at the end
                                         * (camAnimThink) */
    /* 0x200 */
    u8 restore : 1;                     /* 0x80: set only by camCreateAnimCamera (a temporary anim camera over a player's camera), cleared by camAnimInit: at
                                         *  the end camAnimThink takes restore_camera's view and offset and restores the
                                         *  viewport instead of switching to base_kind; camCObjIsAnimRestoring tests
                                         *  it */
    u8 : 7;
} CmAnimData;

/* kind 5 (entered by camPushSituationKind while the node's second_jump_cam_zone / jump_cam_zone is set; camJumpThink leaves it when both clear) */
typedef struct CmMainKind5 {
    s32 base_kind;                      /* 0x180: the base kind passed in by camPush (CmMainData.base_kind), switched back to on leaving (camJumpThink) */
} CmMainKind5;

/* kind 7 (entered by camPushSituationKind while the node is in_gondola and not gondola_exit; camGondolaThink leaves it on gondola_exit) */
typedef struct CmMainKind7 {
    s32 base_kind;                      /* 0x180: the base kind passed in by camPush (CmMainData.base_kind), switched back to on leaving (camGondolaThink) */
    s32 exited;                         /* 0x184: set to 1 by camGondolaThink as it switches back */
} CmMainKind7;

/* kind 6: 0x800CB3B4..0x800CC1F4 */
typedef struct CmMainKind6 {
    s32 base_kind;                      /* 0x180: the base kind passed in by camPush (CmMainData.base_kind), switched back to on leaving (camOnFootThink; camOnFootInit from its arg) */
    Vec3 eye_target;                    /* 0x184: the eye camOnFootUpdateGoal aims at (anchor + up * walk_eye_height +
                                         * horizontal dir * distance); the goal eye moves eye_target_rate of the way to
                                         * it */
    Vec3 anchor_ofs;                    /* 0x190: anchor - node pos, made perpendicular to up: added to the followed
                                         * point; shrinks to 0 when the anchor is released (var_anchor_state); |anchor_ofs| is
                                         * the debug line's "mg" */
    f32 anchor_v_ofs;                   /* 0x19C: the same along up: (anchor_v - node pos) . up; the debug line's "vm" */
    Vec3 anchor;                        /* 0x1A0: the held follow point (node pos made perpendicular to up when the node stops; camOnFootUpdateGoal) */
    Vec3 anchor_v;                      /* 0x1AC: node pos along up (up * (pos . up)) when the vertical hold starts (var_anchor_v_state) */
    f32 eye_target_rate;                /* 0x1B8: the share of the way the goal eye moves to eye_target: raised when the
                                         * distance leaves walk_eye_dist_min .. walk_eye_dist_max, else eased back to
                                         * 0.4 */
    f32 x1BC;
    f32 orbit;                          /* 0x1C0: the C-stick X yaw still to apply (camOnFootThink adds to it);
                                         * camOnFootUpdateGoal turns the eye about up by a quarter of it per frame
                                         * [karchipelago onfoot-zoom.md "orbit budget"] */
    f32 eye_rate;                       /* 0x1C4: the share kind_param.eye moves to the goal eye per frame
                                         * (camOnFootUpdateView), stepped toward walk_eye_rate / walk_eye_rate_fall */
    u8 pad1C8[2];
    u8 var_anchor_state : 2; /* 0x1CA: the walk anchor: 1 = the camera holds anchor, 0 / 2 = anchor_ofs eases back to 0 (camOnFootUpdateGoal) */
    u8 var_anchor_v_state : 2; /* the same along up: 0 = follows, 1 = holds anchor_v in a jump, 2 = anchor_v_ofs eases back to 0 */
    u8 x1CA_lo : 4;
} CmMainKind6;

/* kind 8: 0x800CA16C..0x800CB2E0 */
typedef struct CmMainKind8 {
    s32 base_kind;                      /* 0x180: the base kind passed in by camPush (CmMainData.base_kind), switched back to on leaving (camCannonThink) */
    s32 phase;                          /* 0x184: 0 waiting for in_cannon, 1 in the cannon (anim_jobj), 2 launch (2 frames), 3 flight (flight_frames), 4 done */
    Vec3 start_pos;                     /* 0x188: node pos at the start; phase 1 lerps from it (camCannonUpdateGoalAim) */
    Vec3 start_front;                   /* 0x194: node front at the start; phase 1 slerps from it */
    struct HSD_JObj* anim_jobj;         /* 0x1A0: the cannon camera joint: HSD_JObjLoadJoint + the node's cannon_anim (camCannonUpdateGoal); freed by the kind's destroy */
    f32 anim_end;                       /* 0x1A4: anim_jobj's end frame (camCannonUpdateGoal) */
    s32 frame;                          /* 0x1A8: frames in the current phase (camCannonUpdateGoal: ++ each frame, 0 at each phase change) */
    s32 flight_frames;                  /* 0x1AC: phase 3 length: 0.9 * anim_end - 2 */
    s32 exited;                         /* 0x1B0: set as camCannonThink switches back to base_kind */
} CmMainKind8;

/* kind 9: 0x800CC20C..0x800CD5E0 */
typedef struct CmMainKind9 {
    s32 base_kind;                      /* 0x180: the base kind passed in by camPush (CmMainData.base_kind), switched back to on leaving (camRailThink) */
    s32 id;                             /* 0x184: the rail spline id (grGetRailPoint / grGetRailLength); the debug display's
                                         * "id  %d" row (dbCameraPrintData kind 9, "rail") */
    f32 rail_t;                         /* 0x188: the node's rail_t (MachineGObj_GetRailParam) while on the rail (camRailInit, camRailUpdateGoalOnRail) */
    Vec3 rail_up;                       /* 0x18C: node up, kept while on the rail and used after leaving it (camRailUpdateGoalOnRail) */
    Vec3 course_dir;                    /* 0x198: the course spline tangent, turned toward by param rail_course_turn_rate of the angle per frame (camRailUpdateGoalOnCourse) */
    Vec3 up;                            /* 0x1A4: the goal up, turned toward its target by param rail_up_rate per frame (camRailUpdateGoalOnRail) */
    f32 angle;                          /* 0x1B0: eased each frame (camRailUpdateGoalOnRail); printed in degrees as "ang %f" */
} CmMainKind9;

/* kind 10: 0x800CDCAC..0x800CE1D0 */
typedef struct CmMainKind10 {
    f32 height;                         /* 0x180: the eye's height above the node (eye = node pos + (0, height, 0)), at least
                                         * 2.0 (camFallDeathInit from the start eye, camFallDeathUpdateGoal) */
    f32 angle;                          /* 0x184: the spin about the vertical axis applied to `up`, wrapped at pi (camFallDeathUpdateGoal) */
    f32 angle_vel;                      /* 0x188: its step per frame: 1 deg at start, accelerated up to 3 deg (camFallDeathUpdateGoal) */
    Vec3 up;                            /* 0x18C: the unspun up vector: the start view direction flattened to the horizontal
                                         * plane (camFallDeathInit) */
} CmMainKind10;

/* kind 11: 0x800AFF18..0x800B00D4 (init camFollowInit, camFollowUpdateGoal copies that camera's param into goal_param) */
typedef struct CmMainKind11 {
    s32 camera;                         /* 0x180: the camera index (CmGlobal.gobj[]) whose current param it follows;
                                         * the init's argument, also stored in cp->render_camera */
} CmMainKind11;

/* the camera's current view and its transition from the queued one; dbCameraPrintBlend takes it on its own */
typedef struct CmBlend {
    s32 state;                          /* 0x00 */
    s32 timer;                          /* 0x04 */
    CmCameraParam param;                /* 0x08: current */
    struct CmMainData* next;            /* 0x30: queued maindata ("data0") */
    s32 done;                           /* 0x34: camUpdateBlend's result each frame (1 = the transition into param is done) */
    /* 0x38..0x77 is the transition's state; camUpdateBlend eases param from next->param (or the held view) to
     * coll_param by state (1 steps, 2 / 3 eases, 6 per-component rates, 7 holds relative to node). */
    union {                             /* 0x38 */
        struct {
            s32 step;                   /* state 1: the step (camSwitchKind / camPushSituationKind start it at 0) */
            s32 steps;                  /* state 1: the step count (their argument) */
        };
        struct {
            f32 rate;                   /* states 2 / 3: t += (1 - t) * rate each frame */
            f32 t;
        } ease;
        struct {
            f32 eye;                    /* state 6: the fraction of the way each component moves */
            f32 interest;
            f32 up;
            f32 fov;
        } split;
        CmCameraParam hold;             /* state 7: the held view; with a node only up and fov are used */
    };
    Vec3 hold_eye;                      /* 0x60: state 7: the eye in the node's basis (camGetNodeBasis axes, camUpdateMerge) */
    Vec3 hold_interest;                 /* 0x6C: state 7: the interest in the node's basis */
} CmBlend; /* size 0x78 */

typedef struct CmMainData {
    s32 kind;                           /* 0x000: index into the camera kind function table */
    s32 prev_kind;                      /* 0x004 */
    s32 base_kind;                      /* 0x8: the last of kinds 1 / 2 / 3 switched to (camSwitchKind; other kinds keep
                                         * the old one); passed to the situational kinds 5..9 as the kind to return to
                                         * (camPushSituationKind) */
    CmBlend blend;                      /* 0x00C */
    CmViewOffset offset;                /* 0x084 */
    CmCam* node;                        /* 0x094: the attached node (cmAttachNode: node = g, g->cameras |= 1 << number;
                                         * a player's node is plGetRiderCam(player)); `offset` is applied around node->pos */
    CmCam* x98;                         /* 0x098 */
    /* 0x09C: the per-frame view pipeline flags */
    u8 eye_coll : 1;                    /* 0x80: camCollideEye runs the eye collision (set by the kind inits, 0 at switch) */
    u8 eye_coll_init : 1;               /* 0x40: its first frame: eye_dist from the current distance */
    u8 eye_coll_ran : 1;                /* 0x20: it ran this frame (camOnFootUpdateGoal reads it) */
    u8 reset : 1;                       /* 0x10: passed to the kind's update_goal as its reset argument, cleared after
                                         * (1 at camSwitchKind) */
    u8 sphere_pullback : 1;             /* 0x08: camApplyOffset backs the eye off by the node's sphere growth (param
                                         * sphere_pullback_gain / _max) plus the Bomb charge while set: set by the rail
                                         * / objective inits (camRailInit, camObjectiveInit), cleared by camCreate /
                                         * camReset / camPush, kept across a camera param swap (camCreateAnimCamera,
                                         * cmanimation.c) */
    u8 wall_valid : 1;                  /* 0x04: wall_normal / wall_d are valid */
    u8 : 2;
    u8 pad9D[0xA0 - 0x9D];
    Vec3 prev_target;                   /* 0x0A0: camCollideEye: the previous frame's look target */
    f32 eye_dist;                       /* 0x0AC: camCollideEye: the eased eye distance from the node */
    Vec3 wall_normal;                   /* 0x0B0: camCollideEye: grGetFaceNormal of the wall between the target and prev_target */
    f32 wall_d;                         /* 0x0BC: wall_normal . the hit point (the wall's plane constant) */
    /* the per-frame view pipeline (camUpdateData / camThink): the kind's update_goal / update_view derive kind_param
     * from goal_param (eased in camObjectiveUpdateView, copied in cmanimation.c); camApplyOffset applies `offset` (yaw
     * about up, distance, interest height) around the attached node -> adj_param; camCollideEye pushes the eye out of
     * walls
     * -> coll_param; camUpdateBlend blends coll_param into param (transition state, from the queued `next`). */
    CmCameraParam goal_param;           /* 0x0C0: the kind's target view */
    CmCameraParam kind_param;           /* 0x0E8: the kind's output view (CObj state at create) */
    CmCameraParam adj_param;            /* 0x110: kind_param after `offset` (camApplyOffset) */
    CmCameraParam coll_param;           /* 0x138: adj_param after wall collision (camCollideEye) */
    Vec3 cur;                           /* 0x160 */
    Vec3 prev;                          /* 0x16C */
    s32 first;                          /* 0x178 */
    struct CmCamera* cp;                /* 0x17C: owner (camCreate) */
    union {
        u8 raw[0x488 - 0x180];
        CmMainKind1 k1;
        CmMainKind2 k2;
        CmMainReplay replay;            /* kind 3 */
        CmAnimData anim;                /* kind 4 */
        CmMainKind5 k5;
        CmMainKind6 k6;
        CmMainKind7 k7;
        CmMainKind8 k8;
        CmMainKind9 k9;
        CmMainKind10 k10;
        CmMainKind11 k11;
    } u;                                /* 0x180: per kind */
} CmMainData; /* size 0x488 */

/* one entry of the camera kind function table cmKindDescTable (indexed by CmMainData.kind, 0x18 bytes): camSwitchKind
 * calls init(cam, arg) then update_goal(cam, 1); the per-frame driver camUpdateData calls update_goal(cam, flag) and
 * update_view(cam); camFreeData calls destroy before freeing the maindata. */
typedef struct CmKindDesc {
    void* x0;
    void (*init)(CmMainData* cam, void* arg);   /* arg: the kind's start argument (camCannonInit reads an s32) */
    s32 (*control)(CmMainData* cam, u8 arg);    /* camThink: called with CmCamera.controller_idx after the frame's update;
                                                 * nonzero runs camUpdateBlend again */
    void (*update_goal)(CmMainData* cam, s32 reset); /* computes goal_param (kind 1: camObjectiveUpdateGoal; kind 11:
                                                 * camFollowUpdateGoal copies the followed camera's view); flag =
                                                 * CmMainData.reset (1 from camSwitchKind) */
    void (*update_view)(CmMainData* cam);       /* derives kind_param (the kind's output view) from goal_param (kind 0:
                                                 * fn_camFixedUpdateView copies it, kind 1: camObjectiveUpdateView
                                                 * eases toward it); camSwitchKind copies goal_param instead on the
                                                 * first frame */
    void (*destroy)(CmMainData* cam);
} CmKindDesc;

/* the kind table's entries (camera.c's .data, cmKindDescTable); kind 3's are in game/cmreplay.h, camReplayInit /
 * camAnimInit take the start arguments below. */
typedef struct CmReplayArg {
    s32 fixed_player;   /* -> CmMainReplay.fixed_player; also the region shot's player */
    s32 player;         /* -> CmMainReplay.player (-1 = none) */
    s32 mode;           /* -> CmMainReplay.mode */
    u16 shot_mask;      /* -> CmMainReplay.shot_mask */
    struct CmRegion* region; /* start on that type-6 region shot (CmReplaySel.region, camReplayRegionApply); NULL = none */
} CmReplayArg;
typedef struct CmAnimArg {
    s32 base_kind;      /* -> CmAnimData.base_kind */
    s32 x4;             /* 0 from every cmlib.c caller, not read */
    CmAnimDesc* desc;   /* -> CmAnimData.desc */
    s32 anim;           /* desc->anims[anim] is added to the CObj */
    s32 frame;          /* the anim's start frame (HSD_CObjReqAnim) */
    s32 blend_len;      /* -> CmAnimData.blend_len */
    void* mtx;          /* copied into CmAnimData.mtx */
} CmAnimArg;
void camReplayInit(CmMainData* p, CmReplayArg* arg);
void camAnimInit(CmMainData* cam, CmAnimArg* arg);
s32 fn_camFixedThink(CmMainData* cam, u8 port);
void fn_camFixedUpdateGoal(CmMainData* cam, s32 reset);
void fn_camFixedUpdateView(CmMainData* cam);
void fn_camFixedInit(CmMainData* cam, CmCameraParam* arg);
void fn_camFixedDestroy(CmMainData* cam);
s32 camFollowThink(CmMainData* cam, u8 port);
void camFollowUpdateGoal(CmMainData* cam, s32 reset);
void camFollowUpdateView(CmMainData* cam);
void camFollowInit(CmMainData* cam, s32* arg);
void camFollowDestroy(CmMainData* cam);
s32 camSubjectiveThink(CmMainData* cam, u8 port);
void camSubjectiveUpdateGoal(CmMainData* o, s32 reset);
void camSubjectiveUpdateView(CmMainData* o);
void camSubjectiveInit(CmMainData* o, void* arg);
void camSubjectiveDestroy(CmMainData* cam);
void camObjectiveUpdateGoal(CmMainData* cam, s32 reset);
void camObjectiveUpdateView(CmMainData* cam);
void camObjectiveInit(CmMainData* cam, void* arg);
s32 camObjectiveThink(CmMainData* cam, u8 port);
void camObjectiveDestroy(CmMainData* cam);
void camReplayDestroy(CmMainData* cam);
s32 camGetAnimBlendFrames(void);
s32 camAnimThink(CmMainData* cam, u8 port);
void camAnimUpdateGoal(CmMainData* cam, s32 reset);
void camAnimUpdateView(CmMainData* c);
void camAnimDestroy(CmMainData* p);
s32 camGetJumpEnterFrames(CmMainData* cam);
s32 camJumpThink(CmMainData* p, u8 port);
void camJumpUpdateGoal(CmMainData* cam, s32 reset);
void camJumpUpdateView(CmMainData* cam);
void camJumpInit(CmMainData* p, s32* a);
void camJumpDestroy(CmMainData* cam);
s32 camGetGondolaEnterFrames(CmMainData* cam);
s32 camGondolaThink(CmMainData* p, u8 port);
void camGondolaUpdateGoal(CmMainData* cam, s32 reset);
void camGondolaUpdateView(CmMainData* cam);
void camGondolaInit(CmMainData* p, s32* a);
void camGondolaDestroy(CmMainData* cam);
s32 camGetCannonEnterFrames(CmMainData* cam);
s32 camCannonThink(CmMainData* cam, u8 port);
void camCannonUpdateGoal(CmMainData* cam, s32 reset);
void camCannonUpdateView(CmMainData* cam);
void camCannonInit(CmMainData* cam, s32* arg);
s32 camGetWalkEnterFrames(CmMainData* cam);
s32 camOnFootThink(CmMainData* cam, u8 port);
void camOnFootUpdateGoal(CmMainData* o, s32 reset);
void camOnFootUpdateView(CmMainData* cam);
void camOnFootInit(CmMainData* cam, s32* arg);
void camOnFootDestroy(CmMainData* cam);
s32 camGetRailEnterFrames(CmMainData* cam);
s32 camRailThink(CmMainData* cam, u8 port);
void camRailUpdateGoal(CmMainData* obj, s32 reset);
void camRailUpdateView(CmMainData* obj);
void camRailInit(CmMainData* obj, s32* arg);
void camRailDestroy(CmMainData* cam);
s32 camGetFallDeathEnterFrames(CmMainData* cam);
s32 camFallDeathThink(CmMainData* cam, u8 port);
void camFallDeathUpdateGoal(CmMainData* obj, s32 reset);
void camFallDeathUpdateView(CmMainData* obj);
void camFallDeathInit(CmMainData* obj, void* arg);
void camFallDeathDestroy(CmMainData* cam);
void camCannonDestroy(CmMainData* cam);

/* CmCamera 0xD0: the hit volumes the camera eye is inside.  camUpdateEyeHits (a camera GObj proc) clears `hits`, then
 * collects up to 4 (kind, owner) pairs whose volume clobject_FindCameraHitAtPoint finds the CObj eye in (riders, machines, enemies);
 * camUpdateEyeHitEffects fades a screen effect in while a kind-1 hit or a kind-7 hit of another rider is listed; camSetEyeHitsEnabled
 * switches it on / off, camClearEyeHits clears it at camera create. */
typedef struct CmEyeHit {
    s32 kind;                           /* clobject_FindCameraHitAtPoint's out value */
    struct HSD_GObj* obj;               /* the owner (GObj) */
} CmEyeHit;

typedef struct CmEyeHits {
    u8 enabled : 1;                     /* camSetEyeHitsEnabled */
    u8 state : 2;                       /* camUpdateEyeHits: 2 = some hit, 1 = none */
    u8 prev : 2;                        /* the previous frame's state (0: first frame) */
    u8 : 3;
    s32 count;                          /* 0x04: hits used */
    CmEyeHit hits[4];                   /* 0x08 */
    u64 effect1;                            /* efRequest handle of the kind-1 effect (camUpdateEyeHitEffects) */
    f32 effect1_fade;                   /* 0x30: effect1's (EfKind_CopybombCam) fade value for efSetCopybombCamAlpha:
                                         * 0.5 at once or +0.05 per frame to 0.5 while a kind-1 hit lasts, -0.05 after;
                                         * the effect goes at < 0 (camUpdateEyeHitEffects) */
    u8 pad34[4];
    u64 effect7;                            /* efRequest handle of the kind-7 effect */
    f32 effect7_fade;                   /* 0x40: effect7's (EfKind_Onpucam) fade value for efSetOnpucamAlpha, the
                                         * same ramp to 0.6 (+-0.06) while another rider's kind-7 hit lasts */
} CmEyeHits; /* size 0x44 */
void camClearEyeHits(CmEyeHits* p);
void camSetEyeHitsEnabled(CmEyeHits* p, s32 enabled);
/* the two eye-hit GObj procs (cmeyehits.c / cmeyehits.c); camUpdateAllEyeHits runs them on every camera GObj */
struct HSD_GObj;
void camUpdateEyeHits(struct HSD_GObj* gobj);
void camUpdateEyeHitEffects(struct HSD_GObj* g);
f32 cmSin(f32 x);
void camObjectiveUpdateTilt(CmMainData* o, Vec3* n, f32 spd, f32 ang);
void camObjectiveUpdateQuake(CmMainData* o, f32* out, s32 flag, f32 v);
f32 cmCos(f32 x);
CmMainData* camGetByPlayer(s32 id);
s32 camGetPlayer(CmMainData* p);

/* GObj user data of a camera ("cp") */
typedef struct CmCamera {
    CmMainData* maindata;               /* 0x00: "cp->maindata" (camCreate asserts it) */
    struct HSD_CObj* cobj;              /* 0x04 */
    struct HSD_GObj* fog;               /* 0x08: the fog object on this camera's CObj, made on first use by
                                         * lbBgFlashCreate (cmlib.c camApplyFlash / camApplyFlashAll: LbBgFlashDesc
                                         * {cobj, 0, 0, 640, 480}; = MnGlobal.fog), lbBgFlashApply / lbBgFlashReset on
                                         * it, HSD_GObjFree'd by camFreeCamera */
    u8 mode : 2;                        /* 0x0C & 0xC0: 1 blend in -> 2, 3 blend out -> 0 (camPauseThink) */
    u8 pause_roll : 1;                  /* 0x0C & 0x20: the pause camera rolls (camPauseRoll) instead of turning
                                         * (camPauseTurn) on the C-stick; camStartPauseAll sets it for kinds 4 / 5 /
                                         * 7 / 8, clears it for 1 / 2 / 6 / 9 */
    u8 disabled : 1;                    /* 0x0C & 0x10: camIsActive false, camGetCObj returns CmGlobal.inactive_cobj (camSetDisabled) */
    u8 has_render_camera : 1;           /* 0x0C & 0x08: set with render_camera (camSetRenderCamera) */
    u8 no_input : 1;                    /* 0x0C & 0x04: the pad does not move the camera */
    u8 b02 : 1;
    u8 b01 : 1;
    u8 padD[0x10 - 0xD];
    CmCameraParam goal;                 /* 0x10: from maindata->blend.param (camPauseStart) */
    CmCameraParam cur;                  /* 0x38: eased toward goal by param->pause_ease each frame and applied to the
                                         * CObj; blended with maindata->blend.param over blend_len frames
                                         * (camPauseThink) */
    f32 dist;                           /* 0x60: the goal eye's distance from the interest (camPauseStart, at most 999); camPauseThink
                                         * keeps the stick-turned eye at it */
    s16 blend_frame;                    /* 0x64: frame of a blend over blend_len frames */
    s16 blend_len;                      /* 0x66: the blend's length in frames (5 in: camStartPauseAll, 3 out:
                                         * camEndPauseAll) */
    s16 number;                         /* 0x68: camera number (CmGlobal index) */
    s16 render_camera;                  /* 0x6A: the camera this one is drawn as: camRender copies this CObj over that
                                         * camera's CObj for the render (and makes its GObj current), restoring it
                                         * after; -1 = itself (camCreate); set by camFollowInit (kind 11: the followed
                                         * camera) and camSetRenderCamera */
    f32 fov_scale;                      /* 0x6C: the CObj fov is param.fov * fov_scale (camThink); 1.0 at create, the replay
                                         * zoom (0.5 .. 1.5) in cmreplay.c */
    u8 controller_idx;                  /* 0x70: the controller this camera follows: HSD_PadCopyStatus[controller_idx] (camReplayGetZoomStick),
                                         * camGetFromControllerIndex searches it [hoshi PlayerCamData controller_idx] */
    u8 viewport_kind;                   /* 0x71: the viewport table the cobj uses: 1 full screen (camSetFullScreenView -> lbcamera_SetFullScreenView), 2 / 3 the
                                         *  split tables (camSetHalfScreenView -> lbcamera_SetHalfScreenView,
                                         *  camSetQuarterScreenView -> lbcamera_SetQuarterScreenView); 0 none; picks the
                                         *  fov param (cmobjective.c) [hoshi PlayerCamData lod] */
    u8 viewport_index;                  /* 0x72: the entry of that table (camSetHalfScreenView / camSetQuarterScreenView argument) */
    u8 pad73;
    struct LbQuakeListener* quake_listener; /* 0x74: the camera's quake listener, lbQuakeCreateListener() (camCreate); camFreeCamera frees it by
                                         * its id (lbQuakeFreeListener), lbQuakeCreateOffsetSrc(quake_listener, ..) */
    LbCamLerp lerp;                     /* 0x78: the viewport / scissor blend camStartViewportLerp / camStartViewportRestore start (lbcamera_StartViewportLerp(&lerp, cobj,
                                         * &viewport, &scissor, n)) and camUpdateViewportLerp steps (lbcamera_UpdateViewportLerp(&lerp)) */
    HSD_RectS16 viewport;                /* 0xC0: HSD_CObjGetViewport(cobj, &viewport) */
    HSD_Scissor scissor;                 /* 0xC8: HSD_CObjGetScissor(cobj, &scissor) */
    CmEyeHits eye_hits;                 /* 0xD0 */
    u8 pad114[0x118 - 0x114];
} CmCamera; /* size 0x118 */

/* the ground camera-region record (0x9C; grData cam_regions table: grGetCamRegions() = array, grGetCamRegionNum() =
 * count): the course range p0 .. p1, two camera settings camA / camB (blended per `mode` in camReplayRegionUpdate: 0
 * camA, 1 by the player's place along camA.eye .. camB.eye, 2 by time, 3 by his place in the range; camA.interest = the
 * player when posMode is 1), flags, modes, pick weight. the db camera editor's block (dbcamera.c: the edited block, the
 * memory-card save / load, the 0x100-entry table) is this record: camReplayIsInRegion / camReplayIsEnteringRegion take
 * a CmRegion* and get &the edited block, camReplayGetRegions hands out the stage's region array as the block table; the
 * course positions are CoursePos (dbCameraEditRange0Path / dbCameraEditRange1Path copy DbCameraData.pos into p0 / p1)
 * and the two settings CmCameraParam (dbCameraEditCam0 copies a db camera's param into camA). */
typedef struct CmRegion {
    CoursePos p0;           /* 0x00: the range start (the editor's "path" row; flags bit 4 = set) */
    f32 t0s;                /* 0x0C: p0's spline's course-rate range start / end (DbCameraSplineRange; dbCameraEditRange0Path) */
    f32 t0e;                /* 0x10 */
    CoursePos p1;           /* 0x14: the range end (flags bit 8 = set) */
    f32 t1s;                /* 0x20: p1's spline's course-rate range start / end (dbCameraEditRange1Path) */
    f32 t1e;                /* 0x24 */
    CmCameraParam camA;     /* 0x28 */
    CmCameraParam camB;     /* 0x50 */
    u32 flags;              /* 0x78: 0x01000000 = the shot never ends by itself (camReplayRegionUpdate); the debug editor sets it on every block (dbCameraInitTables, dbCameraUnpackBlocks) and clears it in the saved copy */
    s32 posMode;            /* 0x7C */
    s32 mode;               /* 0x80 */
    /* 0x84..0x98 are named after the db camera edit window's labels (dbcamera.c dbCameraPrintEdit prints them). */
    s16 radius;             /* 0x84: "radius" (0 = "unlimited"): camReplayCheckRegion skips the region when the player is farther from his course point */
    s16 maxDist;            /* 0x86: "max dist" (x0.1; posMode 1 zoom) */
    s16 camDist;            /* 0x88: "cam dist" ("max fov-" in the fovy zoom; x0.1) */
    s16 speed;              /* 0x8A: "speed" (x0.001; mode 2) */
    s16 limitUp;            /* 0x8C: "limit up" (degrees, 0..180) */
    s16 limitDown;          /* 0x8E: "limit down" */
    s16 limitLeft;          /* 0x90: "limit left" */
    s16 limitRight;         /* 0x92: "limit right" */
    s16 timeout;            /* 0x94: "timeout": the replay hold frames of a region shot (camReplayRegionApply copies it into the replay
                             * type table's limit; < 1 = none) */
    s16 weight;             /* 0x96: pick weight ("prob"; camReplayPickShot) */
    s16 program;            /* 0x98: "program" (0 = off, 0..100) */
    u8 pad9A[2];
} CmRegion; /* size 0x9C */

/* The stick-control limits camUpdateStickOffset(cam, port, &prm) applies: its callers (camRailThink, camObjectiveThink)
 * fill them from CmMainParam (rail_)ctrl_yaw_max (kind 1 adhered: ctrl_yaw_max_adhered), (rail_)zoom_dist_min,
 * (rail_)zoom_dist_max, (rail_)zoom_height_max (scale = the yaw limit in radians). */
typedef struct CtrlParams {
    f32 scale; /* the pan per stick x */
    f32 min;   /* the clamp of offset.dist */
    f32 max;
    f32 out;
} CtrlParams;
void camUpdateStickOffset(CmMainData* cam, u8 port, CtrlParams* prm);

#ifdef __cplusplus
extern "C" {
#endif
void CmCam_SetCamSphereRadius(CmCam* p, f32 cam_sphere_radius);
#ifdef __cplusplus
}
#endif

/* the camera GObj at an index (NULL when it is out of range), its work and that work's main data; the cm* files' own copies were all the same */
static inline struct HSD_GObj* cmGetGObj(s32 i)
{
    if (i < 0 || i >= 32) {
        return NULL;
    }
    return cmGlobal.gobj[i];
}

static inline CmCamera* cmGetCamera(s32 i)
{
    struct HSD_GObj* c = cmGetGObj(i);
    return c != NULL ? c->user_data : NULL;
}

static inline CmMainData* cmGetMainData(s32 i)
{
    CmCamera* s = cmGetCamera(i);
    return s != NULL ? s->maindata : NULL;
}

#endif
