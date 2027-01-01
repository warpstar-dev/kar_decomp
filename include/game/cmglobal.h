#ifndef GAME_CMGLOBAL_H
#define GAME_CMGLOBAL_H

/*
 * The camera system's global block (.bss 0x80557248, 0x268 bytes; the name follows gmGlobal, mnGlobal and efGlobal;
 * neither HAL strings nor refs/kar_wj name it). camInit (camera init) sets up the four object pools, clears the
 * per-camera tables and fills saved_offset_dist. The camera create in camera.c stores a camera's GObj and CObj at its
 * index (gobj[idx], cobj[idx]) and zeroes inactive_cobj[idx]; CmCam_Alloc (cmlib.c) takes a 0xE8-byte node from alloc2
 * and pushes it on `list`. names only where the code says what a member is, the rest keep their offset (xNNN).
 */

#include "types.h"
#include "sysdolphin/baselib/objalloctypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "dolphin/gxcolor.h"

/* "cmMainParamCommon" from CmCommon.dat (cmLoadCommon): the camera's tuning parameters.  Members from
 * the 14 unit views of CmGlobal.param (no offset had two types); the views reach up
 * to 0x4AC bytes (+ camera.c's x488..x4A8), the real size is not known. */
typedef struct CmMainParam {
    f32 quake_ef_scale_s;               /* 0x00: the quake effects' scale by size (efRequest's EfKind_QuakeS / QuakeSAll ... through the cmlib getters: efSetScale) */
    f32 quake_ef_scale_m;               /* 0x04: ... EfKind_QuakeM / QuakeMAll */
    f32 quake_ef_scale_l;               /* 0x08: ... EfKind_QuakeL / QuakeLAll */
    f32 quake_ef_scale_loop;            /* 0x0C: ... EfKind_QuakeLoop / QuakeFrame and their All kinds */
    f32 quake_interest_scale;           /* 0x10: camThink: the quake listener's vol2 shake moves the interest by vol2 *
                                         * sphere_pullback_gain / sphere_pullback_max * this (the eye's vol shake is not
                                         * scaled) */
    f32 aspect_mult_1p;                 /* 0x14: the CObj aspect multiplier for viewport_kind 0 / 1 (cmGetAspectMult; hoshi name) */
    f32 aspect_mult_2p;                 /* 0x18: viewport_kind 2 (hoshi name) */
    f32 aspect_mult_4p;                 /* 0x1C: viewport_kind 3 / 4 (hoshi name) */
    f32 sphere_pullback_gain;                  /* 0x20: camApplyOffset (sphere_pullback): the eye backs off by (node cam_sphere_radius - 1.7) * this ... */
    f32 sphere_pullback_max;                   /* 0x24: ... at most this */
    /* 0x28..0x328: tuning floats; the members below are the offsets camera units read */
    f32 dyna_blade_pitch;               /* 0x28: kind 1, camObjectiveGetEventPitch: the City Trial Dyna Blade event's pitch in degrees at distance 0, fading to 0 at ... */
    f32 dyna_blade_pitch_dist;          /* 0x2C: ... this distance (ground plane) between Dyna Blade and the eye */
    f32 ufo_pitch;                      /* 0x30: ... the same for the UFO event (kind 12) */
    f32 ufo_pitch_dist;                 /* 0x34: ... its fade distance */
    f32 meteor_pitch;                   /* 0x38: ... the meteor event (kind 2): a constant pitch in degrees */
    u8 pad3C[0x40 - 0x3C];
    f32 formation_pitch;                /* 0x40: ... the same for the machine formation event (kind 11, vcGetFreeFormationMachinePos) */
    f32 formation_pitch_dist;           /* 0x44: ... its fade distance */
    u8 pad48[0x88 - 0x48];
    f32 fov_1p;                         /* 0x88: goal fov for viewport_kind 1 (kind-1 camObjectiveUpdateGoal, kind-8 getFov; hoshi name) */
    f32 fov_2p;                         /* 0x8C: viewport_kind 2 (hoshi name) */
    f32 fov_4p;                         /* 0x90: viewport_kind 3 / 4 (hoshi name) */
    f32 eye_dist_min;                   /* 0x94: kind 1: the eye distance at dist_ratio 0 (camObjectiveCalcEyeDist, camObjectiveInit) */
    f32 eye_dist;                       /* 0x98: the default eye distance behind the target (kind 8: eye = pos - front * eye_dist; kind 1: the initial dist_ratio) */
    f32 eye_dist_max;                   /* 0x9C: kind 1: the eye distance at dist_ratio 1 */
    f32 move_dir_speed_min;             /* 0xA0: kind 1: below this ground speed front stands in for the movement direction and slip_angle is 0 (camObjectiveUpdateGoal) */
    f32 interest_dist;                  /* 0xA4: the interest lead along front (kind 8: interest = pos + front * interest_dist; kind 1 on reset) */
    f32 var_interest_dist_back;         /* 0xA8: kind 1: the lead of the interest point is -this at angle pi */
    u8 padAC[0xB4 - 0xAC];
    f32 eye_height;                     /* 0xB4: the eye lift along up (kind 8; kind 1 scaled by (interest_dist + distance) / (interest_dist + eye_dist)) */
    f32 interest_height;                /* 0xB8: the interest lift along up (kinds 1 and 8) */
    u8 padBC[0xE8 - 0xBC];
    f32 xE8;
    f32 xEC;
    u8 padF0[0x100 - 0xF0];
    f32 eye_dir_rate;                   /* 0x100: kind 1: the share of the angle eye_dir turns toward dir per frame (camObjectiveUpdateGoal) */
    u8 pad104[0x108 - 0x104];
    f32 var_eye_dir_max_lag;            /* 0x108: kind 1: eye_dir's lag limit in degrees (camObjectiveUpdateGoal) */
    f32 charging_hold_frames;           /* 0x10C: kind 1: CmMainKind1.charging_timer's value while the node charges (or holds Wheel) */
    u8 pad110[0x12C - 0x110];
    f32 up_rate;                        /* 0x12C: kind 1: the share kind_param.up moves toward the goal up per frame on the ground (0.1 airborne; camObjectiveUpdateView) */
    u8 pad130[0x170 - 0x130];
    f32 var_probe_dist_near;            /* 0x170: the course probe distances (ray 0 / 1 / 2) */
    f32 var_probe_dist_mid;             /* 0x174: ... ray 1 */
    f32 var_probe_dist_far;             /* 0x178: ... ray 2 */
    f32 course_turn_cos;                /* 0x17C: kind 1: camObjectiveUpdateGoal takes the first course probe ray whose direction . the one before is below it (a turn), else the last */
    f32 var_slope_scale_near;           /* 0x180: scales the slope pitch by the probe ray that turned: ray 0 */
    f32 var_slope_scale_mid;            /* 0x184: ... ray 1 */
    f32 var_slope_scale_far;            /* 0x188: ... ray 2 */
    f32 slope_deadzone;                 /* 0x18C: kind 1: course slopes within it (degrees) give no pitch (camObjectiveGetSlopePitch) */
    f32 pitch_max;                      /* 0x190: kind 1: pitch's upper clamp, degrees (camObjectiveUpdateGoal) */
    f32 pitch_min;                      /* 0x194: kind 1: pitch's lower clamp, degrees, stored positive (camObjectiveUpdateGoal) */
    f32 pitch_pivot_dist_pos;           /* 0x198: kind 1: camObjectiveApplyPitch's pivot lies this far from pos away from eye_base while pitch > 0 */
    f32 pitch_pivot_dist_neg;           /* 0x19C: ... and this far otherwise */
    f32 slope_pitch_gain_pos;           /* 0x1A0: kind 1: camObjectiveGetSlopePitch: pitch per slope angle over slope_deadzone */
    f32 slope_pitch_gain_neg;           /* 0x1A4: ... and below -slope_deadzone */
    f32 pitch_speed;                    /* 0x1A8: kind 1: pitch's top speed in degrees per frame (cmCalcApproachVel max; camObjectiveApplyPitch) */
    f32 pitch_accel;                    /* 0x1AC: kind 1: pitch's acceleration in degrees per frame (cmCalcApproachVel accel) */
    f32 slope_view_angle_max;           /* 0x1B0: kind 1: a view turned further than this (degrees) from the course direction gives no slope pitch (camObjectiveGetSlopePitch; full below 10) */
    f32 tilt_speed_min;                 /* 0x1B4: kind 1: tilt rises only while charging at this speed or more (camObjectiveUpdateTilt) */
    f32 tilt_slip_angle;                /* 0x1B8: kind 1: while charging, a front vs movement angle above it (degrees) starts the tilt drop */
    f32 tilt_accel_min;                 /* 0x1BC: kind 1: without charging, a speed gain and dash / charge-boost accel above it start the tilt drop */
    f32 tilt_rise;                      /* 0x1C0: kind 1: tilt's per-frame rise toward 1 */
    f32 tilt_return;                    /* 0x1C4: kind 1: tilt's per-frame return to 0 */
    f32 tilt_drop;                      /* 0x1C8: kind 1: tilt's per-frame drop in state 1 */
    f32 tilt_drop_min;                  /* 0x1CC: kind 1: state 1 ends below it */
    f32 tilt_angle;                     /* 0x1D0: kind 1: the eye tilt at tilt 1.0, degrees (camObjectiveUpdateGoal) */
    f32 air_height;                     /* 0x1D4: kind 1: ground_dist above it counts as airborne (camObjectiveUpdateGoal) */
    f32 ground_probe;                   /* 0x1D8: kind 1: the length of the ground probe along -node up; ground_dist is capped by it */
    f32 ground_dist_step;               /* 0x1DC: kind 1: ground_dist's per-frame step limit */
    u8 pad1E0[0x1FC - 0x1E0];
    f32 var_roll_goal_wrap;                 /* 0x1FC: kind 1: roll_goal past +-this (degrees) is wrapped by it (camObjectiveUpdateRollGoal) */
    f32 roll_goal_gain;                 /* 0x200: kind 1: roll_goal += the sideways movement change * this (camObjectiveUpdateRollGoal) */
    f32 roll_goal_gain_back;            /* 0x204: kind 1: the same when the change points back toward 0 */
    f32 roll_goal_max;                  /* 0x208: kind 1: roll_goal's clamp, degrees */
    f32 roll_rate;                      /* 0x20C: kind 1: the share of the way roll moves to roll_goal per frame (grounded; camObjectiveUpdateGoal) */
    f32 roll_rate_air;                  /* 0x210: kind 1: the same while airborne */
    f32 roll_step;                      /* 0x214: kind 1: roll's per-frame step limit */
    u8 pad218[0x22C - 0x218];
    f32 pullback_max;                   /* 0x22C: kind 1: the cap of pullback (camObjectiveCalcEyeDist) */
    f32 pullback_accel;                 /* 0x230: kind 1: pullback's return acceleration (cmCalcApproachVel accel) */
    f32 dash_accel_min;                 /* 0x234: kind 1: |node dash_accel| (or charge_boost) below it is ignored (camObjectiveCalcEyeDist) */
    f32 dash_accel_max;                 /* 0x238: kind 1: the accel giving the full pullback impulse / look pitch */
    f32 pullback_impulse_min;           /* 0x23C: kind 1: pullback_vel += lerp(min, max) of the accel each frame (camObjectiveCalcEyeDist) */
    f32 pullback_impulse_max;           /* 0x240: kind 1: see pullback_impulse_min */
    f32 pullback_speed;                 /* 0x244: kind 1: pullback's top return speed (cmCalcApproachVel max) */
    f32 look_pitch_dash;                /* 0x248: kind 1: look_pitch target at full dash accel, degrees */
    f32 look_pitch_step;                /* 0x24C: kind 1: look_pitch's per-frame step away from 0, degrees */
    f32 look_pitch_return;              /* 0x250: kind 1: look_pitch's per-frame step back, degrees */
    f32 look_pitch_charge_speed;        /* 0x254: kind 1: the charge look pitch needs at least this speed */
    f32 look_pitch_decel_min;           /* 0x258: kind 1: the speed loss (prev_speed - speed) where the charge look pitch starts */
    f32 look_pitch_decel_max;           /* 0x25C: kind 1: the speed loss giving look_pitch_charge_max */
    f32 look_pitch_charge_min;          /* 0x260: kind 1: the charge look pitch at look_pitch_decel_min, degrees */
    f32 look_pitch_charge_max;          /* 0x264: kind 1: the charge look pitch at look_pitch_decel_max, degrees */
    f32 pullback_fov;                   /* 0x268: kind 1: the fov added per unit of pullback (capped by fov_speed_max; camObjectiveCalcEyeDist) */
    f32 fov_speed_max;                  /* 0x26C: clamp of the fov offset camObjectiveCalcEyeDist returns in out2 (hoshi name) */
    f32 quake_fade_amp;                 /* 0x270: kind 1: the shake amplitude at the start of its fade (camObjectiveUpdateQuake) */
    f32 quake_hold;                     /* 0x274: kind 1: frames the shake holds before fading */
    f32 quake_fade_min;                 /* 0x278: kind 1: quake_fade_len at the start */
    f32 quake_fade_max;                 /* 0x27C: kind 1: quake_fade_len's cap */
    f32 quake_speed;                    /* 0x280: kind 1: quake_phase step per frame while holding */
    f32 quake_speed_end;                /* 0x284: kind 1: quake_phase step at the end of the fade */
    f32 quake_decay;                    /* 0x288: kind 1: quake_level's per-frame factor (camObjectiveUpdateQuake) */
    f32 quake_gain;                     /* 0x28C: kind 1: the hold amplitude is quake_level * this */
    f32 quake_amp_max;                  /* 0x290: kind 1: the hold amplitude's cap */
    f32 quake_charge_gain;              /* 0x294: kind 1: node charge * this is added to the shake impulse */
    f32 quake_dist_scale;               /* 0x298: kind 1: quake_dist = the cos part * this */
    f32 down_ratio;                     /* 0x29C: kind 1: down_dist target = the ground distance * this (camObjectiveUpdateGoal) */
    f32 down_dist_max;                  /* 0x2A0: kind 1: cap of the down_dist target */
    f32 down_rate;                      /* 0x2A4: kind 1: the share down_dist moves to its target per frame */
    f32 down_rate_capped;               /* 0x2A8: kind 1: the same while the target is capped */
    f32 down_dist_step;                 /* 0x2AC: kind 1: down_dist's per-frame step limit */
    f32 eye_drop_min;                   /* 0x2B0: kind 1: eye_drop at drop_angle_min (camObjectiveApplyLift) */
    f32 eye_drop_max;                   /* 0x2B4: kind 1: eye_drop at drop_angle_max, and eye_drop_max's cap */
    f32 interest_lift_min;              /* 0x2B8: kind 1: interest_lift at drop_angle_min */
    f32 interest_lift_max;              /* 0x2BC: kind 1: interest_lift at drop_angle_max, and interest_lift_max's cap */
    f32 drop_angle_min;                 /* 0x2C0: kind 1: the node up vs goal up angle (both perpendicular to the view) where the drop / lift start, degrees */
    f32 drop_angle_max;                 /* 0x2C4: kind 1: the angle where they reach their max, degrees */
    f32 side_air_angle_min;             /* 0x2C8: kind 1: airborne side shift: the view vs node front angle where it starts, degrees (camObjectiveGetAirSideShift) */
    f32 side_air_angle_max;             /* 0x2CC: kind 1: the angle where it is full, degrees */
    f32 side_air_gain;                  /* 0x2D0: kind 1: the full airborne side shift */
    f32 side_course_angle_min;          /* 0x2D4: kind 1: course side shift: the view vs course angle where it starts, degrees (camObjectiveGetCourseSideShift) */
    f32 side_course_angle_max;          /* 0x2D8: kind 1: the angle where it is full, degrees */
    f32 side_course_gain;               /* 0x2DC: kind 1: the full course side shift */
    u8 pad2E0[0x2E4 - 0x2E0];
    f32 side_course_speed_min;          /* 0x2E4: kind 1: the course side shift needs at least this speed */
    f32 side_shift_rate;                /* 0x2E8: kind 1: the share side_shift moves to its target per frame (camObjectiveUpdateGoal) */
    f32 side_shift_step;                /* 0x2EC: kind 1: side_shift's per-frame step limit */
    f32 side_shift_interest;            /* 0x2F0: kind 1: the interest moves side_shift * this along the side axis */
    f32 side_shift_eye;                 /* 0x2F4: kind 1: the eye moves side_shift * this along the side axis */
    f32 subjective_fov_1p;                   /* 0x2F8: kind 2: goal fov for viewport_kind 0 / 1 before the zoom (camSubjectiveUpdateGoal; the fov_1p twin) */
    f32 subjective_fov_2p;                   /* 0x2FC: kind 2: viewport_kind 2 */
    f32 subjective_fov_4p;                   /* 0x300: kind 2: viewport_kind 3 / 4 */
    f32 subjective_eye_height;               /* 0x304: kind 2: eye = node pos + up * this + front * subjective_eye_front (camSubjectiveUpdateGoal) */
    f32 subjective_eye_front;                /* 0x308: kind 2: the eye's offset along front */
    f32 subjective_pitch;                    /* 0x30C: kind 2: degrees the view direction turns about up x front (camSubjectiveUpdateGoal) */
    f32 x310;
    f32 subjective_zoom_fov_scale;           /* 0x314: kind 2: the fov at full C-stick zoom is fov * this (camSubjectiveUpdateGoal lerps by u.k2.zoom) */
    f32 subjective_pan_step;                 /* 0x318: kind 2: u.k2.pan's per-frame step toward pan_target (camSubjectiveUpdateGoal) */
    f32 x31C;
    f32 x320;
    f32 subjective_fov_rate;                 /* 0x324: kind 2: the share kind_param.fov moves to the goal fov per frame (camSubjectiveUpdateView) */
    f32 x328;
    f32 tiltSpeed;                      /* 0x32C: camera tilt per stick y (camUpdateStickOffset) */
    f32 panAccel;                       /* 0x330: pan step per stick x (camUpdateStickOffset) */
    f32 panMax;                         /* 0x334: pan step clamp (camUpdateStickOffset) */
    f32 var_yaw_level;                      /* 0x338: camApplyOffset: the share of its elevation the eye loses at a full quarter-turn C-stick yaw (beside yaw_lift) */
    f32 yaw_lift;                       /* 0x33C: camApplyOffset: eye and interest rise along up by this x (the C-stick
                                         * yaw's horizontal turn / 90 degrees) */
    f32 ctrl_yaw_max;                        /* 0x340: kinds 1 / 8 (camObjectiveThink): CtrlParams.scale, degrees: the C-stick yaw target at full stick x (camUpdateStickOffset: -x * scale) */
    f32 ctrl_yaw_max_adhered;                /* 0x344: the same while the node is adhered (camObjectiveThink) */
    f32 zoom_dist_min;                  /* 0x348: CtrlParams.min / max, the offset.dist clamp (camObjectiveThink; hoshi names) */
    f32 zoom_dist_max;                  /* 0x34C */
    f32 zoom_height_max;                     /* 0x350: CtrlParams.out: offset.height at zoom_dist_max (camUpdateStickOffset: out * dist / max) */
    f32 rail_ctrl_yaw_max;                   /* 0x354: kind 9: CtrlParams.scale, degrees (camRailThink; ctrl_yaw_max's twin) */
    f32 rail_zoom_dist_min;                  /* 0x358: kind 9: CtrlParams.min, the offset.dist clamp (camRailThink) */
    f32 rail_zoom_dist_max;                  /* 0x35C: kind 9: CtrlParams.max */
    f32 rail_zoom_height_max;                /* 0x360: kind 9: CtrlParams.out, offset.height at rail_zoom_dist_max */
    s32 jump_enter_frames;              /* 0x364: blend frames into kind 5 (camGetJumpEnterFrames -> camPushSituationKind) */
    s32 jump_exit_frames;               /* 0x368: blend frames back out of kind 5 (camJumpThink; < 1 cuts) */
    f32 jump_interest_dist;                  /* 0x36C: kind 5: interest = node pos + front * this + up * jump_interest_height (camJumpUpdateGoal; the walk_interest_dist twin) */
    f32 jump_interest_height;                /* 0x370: kind 5: the interest lift along up (camJumpUpdateGoal) */
    f32 jump_eye_dist;                       /* 0x374: kind 5: eye = node pos - front * this + up * jump_eye_height (camJumpUpdateGoal) */
    f32 jump_eye_height;                     /* 0x378: kind 5: the eye lift along up (camJumpUpdateGoal) */
    f32 jump_fov;                            /* 0x37C: kind 5: goal_param.fov (camJumpUpdateGoal) */
    s32 gondola_enter_frames;           /* 0x380: into kind 7 (camGetGondolaEnterFrames) */
    s32 gondola_exit_frames;            /* 0x384: out of kind 7 (camGondolaThink) */
    f32 gondola_interest_dist;               /* 0x388: kind 7: interest = node pos + front * this + up * gondola_interest_height (camGondolaUpdateGoal) */
    f32 gondola_interest_height;             /* 0x38C: kind 7: the interest lift along up (camGondolaUpdateGoal) */
    f32 gondola_eye_dist;                    /* 0x390: kind 7: eye = node pos - front * this + up * gondola_eye_height (camGondolaUpdateGoal) */
    f32 gondola_eye_height;                  /* 0x394: kind 7: the eye lift along up (camGondolaUpdateGoal) */
    s32 gondola_fov;                         /* 0x398: kind 7: goal_param.fov, read as an integer (camGondolaUpdateGoal) */
    s16 walk_enter_frames;              /* 0x39C: into kind 6 (camGetWalkEnterFrames) */
    s16 walk_exit_frames;               /* 0x39E: out of kind 6 (camOnFootThink) */
    f32 walk_interest_dist;             /* 0x3A0: kind 6: interest = followed point + up * walk_interest_height + front * this (camOnFootUpdateGoal) */
    f32 walk_interest_height;           /* 0x3A4: kind 6 */
    f32 walk_eye_height;                /* 0x3A8: kind 6: eye_target lift along up */
    f32 walk_eye_dist_min;              /* 0x3AC: kind 6: below it eye_target_rate rises */
    f32 walk_eye_dist;                  /* 0x3B0: kind 6: the eye distance, kept within +-1 of it */
    f32 walk_eye_dist_max;              /* 0x3B4: kind 6: above it eye_target_rate rises */
    u8 pad3B8[0x3D4 - 0x3B8];
    f32 walk_anchor_dist_front;         /* 0x3D4: kind 6: the horizontal distance from the held anchor that ends the hold: the anchor ahead along the view ... */
    f32 walk_anchor_dist_side;          /* 0x3D8: ... to the side ... */
    f32 walk_anchor_dist_back;          /* 0x3DC: ... behind (camOnFootUpdateGoal's state 1 blends them by the angle) */
    f32 walk_anchor_ofs_max;                 /* 0x3E0: kind 6: while the node jumps, u.k6.anchor_v_ofs above it ends the held anchor (camOnFootUpdateGoal's state 1) */
    f32 walk_anchor_ofs_min;                 /* 0x3E4: kind 6: anchor_v_ofs below it ends it too */
    u8 pad3E8[0x3EC - 0x3E8];
    f32 walk_anchor_return_rate;             /* 0x3EC: kind 6: anchor_v_ofs returns to 0 by |anchor_v_ofs| * this per frame (state 2) ... */
    f32 walk_anchor_return_min;              /* 0x3F0: kind 6: ... clamped to at least this ... */
    f32 walk_anchor_return_max;              /* 0x3F4: kind 6: ... and at most this */
    f32 walk_interest_rate;             /* 0x3F8: kind 6: the share kind_param.interest moves to the goal per frame (camOnFootUpdateView) */
    f32 walk_eye_rate;                  /* 0x3FC: kind 6: eye_rate on the ground */
    f32 walk_eye_rate_fall;             /* 0x400: kind 6: eye_rate while the node is falling */
    f32 walk_eye_rate_frames;                /* 0x404: kind 6: u.k6.eye_rate moves between walk_eye_rate and walk_eye_rate_fall over this many frames (camOnFootUpdateView) */
    s16 walk_fov;                       /* 0x408: kind 6: goal_param.fov */
    u8 pad40A[0x40C - 0x40A];
    s32 rail_enter_frames;              /* 0x40C: into kind 9 (camGetRailEnterFrames) */
    s32 rail_exit_frames;               /* 0x410: out of kind 9 (camRailThink) */
    /* 0x414..0x438: the rail camera (kind 9, camRailUpdateGoalOnRail) */
    f32 rail_lookahead;                 /* 0x414: interest = pos + forward * this; also the rail parameter step (this / rail length) */
    f32 rail_interest_ofs;              /* 0x418: interest += the rail normal (made perpendicular to the view) * this */
    f32 rail_eye_dist;                  /* 0x41C: eye = pos - forward * this */
    f32 rail_eye_ofs;                   /* 0x420: eye += the machine's up (made perpendicular to the view) * this */
    f32 rail_front_rate;                /* 0x424: kind 9: forward turns this share of its angle to the machine front */
    f32 rail_up_tilt_max;               /* 0x428: kind 9: the largest tilt of the rail camera's up from -gravity toward the rail up, degrees */
    f32 rail_up_tilt_peak_angle;        /* 0x42C: ... reached when the two are this many degrees apart; it falls back to 0 at 180 */
    f32 rail_up_rate;                   /* 0x430: kind 9: the share of its angle CmMainKind9.up turns to the target up per frame */
    f32 rail_angle_rate;                /* 0x434: kind 9: the share of the change CmMainKind9.angle (the eye pitch) moves per frame */
    f32 rail_fov;                       /* 0x438: goal_param.fov */
    f32 rail_interest_rate;                  /* 0x43C: kind 9 off the course spline: the share kind_param.interest moves to the goal per frame (camRailUpdateView; 0.7 when grIsRapidRiverRail fails) */
    f32 rail_eye_rate;                       /* 0x440: kind 9 off the course spline: the eye's share per frame (camRailUpdateView) */
    f32 rail_course_interest_height;         /* 0x444: kind 9 on the course spline (camRailUpdateGoal -> camRailUpdateGoalOnCourse): the interest lift along up */
    f32 rail_course_turn_rate;               /* 0x448: kind 9 on the course spline: u.k9.course_dir turns this share of its angle to the spline tangent per frame (camRailUpdateGoalOnCourse) */
    f32 rail_course_eye_dist;                /* 0x44C: kind 9 on the course spline: eye = node pos - course_dir * this + up * rail_course_eye_height (camRailUpdateGoalOnCourse) */
    f32 rail_course_eye_height;              /* 0x450: kind 9 on the course spline: the eye lift along up */
    f32 rail_course_spline_dist_max;         /* 0x454: kind 9 on the course spline: the cap of the shift toward the spline point (camRailUpdateGoalOnCourse) */
    f32 rail_course_fov;                /* 0x458: kind 9 on the course spline: the goal fov */
    f32 rail_course_interest_rate;           /* 0x45C: kind 9 on the course spline: the share kind_param.interest moves to the goal per frame (camRailUpdateView) */
    f32 rail_course_eye_rate;                /* 0x460: kind 9 on the course spline: the eye's share per frame */
    f32 rail_course_up_rate;                 /* 0x464: kind 9 on the course spline: the up's share per frame */
    f32 angle[4];                       /* 0x468: angle steps (x STRUCT_FLOAT_COUNT_1805DF1EC) for the eye-vector angle (camRender) */
    f32 value[4];                       /* 0x478: value at each step, lerped in between -> grSetFogEndScale */
    /* 0x488..0x4A8: the pause camera (CmCamera.mode; camStartPauseAll -> camPauseStart, stick turns camPauseThink) */
    f32 pause_fov;                      /* 0x488: its fov (camPauseStart) */
    f32 pause_interest_height;          /* 0x48C: its interest is the node pos + up x this (camPauseStart) */
    f32 pause_pitch_max;                /* 0x490: the eye's elevation limits, degrees (camPauseTurn; min 10 in trial mode below y 75) */
    f32 pause_pitch_min;                /* 0x494 */
    f32 pause_pitch_speed;              /* 0x498: degrees per full stick y (camPauseTurn) */
    f32 pause_yaw_speed;                /* 0x49C: degrees per full stick x (camPauseTurn) */
    f32 pause_ease;                     /* 0x4A0: cur eases toward goal by this per frame (camPauseThink) */
    f32 pause_roll_max;                 /* 0x4A4: the roll limit, degrees (camPauseRoll, CmCamera.pause_roll) */
    f32 pause_roll_speed;               /* 0x4A8: degrees per full stick x (camPauseRoll) */
} CmMainParam;

/* an entry of "cmMainAnimTable" (CmCommon.dat): its two words go to the kind-4 (animation) camera setup
 * (camStartFallDeathAnim / camStartIntroAnim in cmlib.c: entry 0 / entry n) */
typedef struct CmMainAnim {
    struct CmAnimDesc* desc;            /* camAnimInit's desc */
    s32 anim;                           /* the anim index into desc->anims */
} CmMainAnim;

typedef struct CmGlobal {
    HSD_ObjAllocData alloc0;            /* 0x000: 0x118-byte objects, limit 0x20 (camInit) */
    HSD_ObjAllocData alloc1;            /* 0x02C: 0x118-byte objects, limit 0x20 */
    HSD_ObjAllocData alloc2;            /* 0x058: 0xE8-byte camera nodes on `list` (CmCam_Alloc), limit 0x20 */
    HSD_ObjAllocData alloc3;            /* 0x084: 0x488-byte objects, limit 0xE0 (cleared by camSwitchKind / camPushSituationKind) */
    HSD_GObj* gobj[32];                 /* 0x0B0: camera GObj per camera index (NULL when free) */
    struct HSD_CObj* cobj[32];          /* 0x130: that camera's CObj */
    struct HSD_CObj* inactive_cobj[32]; /* 0x1B0: per camera, 0 on create; returned instead of cobj[] while the
                                         * camera is inactive (camGetCObj); the replay stores the replaced camera's CObj (camSetInactiveCObj) */
    struct CmCam* list;                 /* 0x230: camera node list (alloc2 CmCam nodes, game/cmwork.h) */
    CmMainParam* param;                 /* 0x234: "cmMainParamCommon" of CmCommon.dat (cmLoadCommon) */
    CmMainAnim* anim_table;             /* 0x238: "cmMainAnimTable" of CmCommon.dat (cmLoadCommon) */
    GXColor color;                      /* 0x23C: (0, 0, 0, 0xFF) at init; grfog_Create / grfog_Update store a GXColor */
    f32 saved_offset_dist[10];          /* 0x240: CmMainData.offset.dist as camApplyOffset last applied it, per player:
                                         * all STRUCT_FLOAT_COUNT_1805DF1E8 at init; read as a pair per player ([2 *
                                         * player] for kind 1, [2 * player + 1] for kind 9: camGetSavedOffsetDist) */
} CmGlobal; /* size 0x268 */

extern CmGlobal cmGlobal;

#endif
