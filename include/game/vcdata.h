#ifndef GAME_VCDATA_H
#define GAME_VCDATA_H

/*
 * vcDataCommon: the machines' common archive (vcLoadCommon: lbLoadArchive(.., "vcDataCommon") -> stc_vcDataCommon). Its
 * root is a table of block pointers; vcLoadCommon caches root[0] (the common machine parameters) in stc_vcCommonParam
 * and root[2] / root[3] / root[4] in vcSoundCommon / vcSoundKindParam / vcSoundKind; root[1] is the machines' sound
 * script table (lbcolanim_Apply(&work->colanim.s[k], root->colanim_scripts, idx, 0), vcApplyStateColAnim).
 * VcCommonParam field types are the load/store types of every access in the vc units (no two users disagree). The block
 * is at least 0x224 bytes (highest access 0x220).
 */

#include "types.h"
#include "game/vcwork.h"
#include "game/sfxid.h"

typedef struct VcCommonParam {
    f32 drag_scale;                 /* 0x000: scales every airflow drag force: drag_scale * speed^2 * coefficient * air
                                     * density (grGetAirDensity; the drag helpers of vcmove.c, vcCalcDrag) */
    f32 freemove_speed;             /* 0x004: free-move (machine state 4, vcFreeMove_Phys) speed per unit of stick / C stick y */
    f32 freemove_turn;              /* 0x008: free-move turn angle per unit of C stick (vcFreeMove_Phys) */
    f32 stick_tilt_y;                   /* 0x00C: the nml_stickY tilt that VcWork.stick_up_frames / stick_down_frames
                                     * (vcInputThink) and the rail stick counters (vcCheckRailChange,
                                     * vcUpdateRailStickFrames, vcrail.c) count from; RdCommonParam.stick_tilt_y's
                                     * role */
    s32 charge_ef_interval;             /* 0x010: frames between the charge sparks 0x27C5 (VcWork.charge_ef_timer, vcUpdateEffects) */
    f32 boost_slip_angle;           /* 0x014: degrees: the charge boost is full up to this slip angle (vcGetSlipAngle),
                                     * then falls linearly to 0 at 180 degrees (vcUpdateBoostGain) */
    f32 boost_rumble_charge;        /* 0x018: a boost released above this charge_value rumbles (vcStartRumble kind 4) */
    s32 boost_min_frames;           /* 0x01C: vcExtendBoostFrames' frames: boost_frames is raised to it (dash, full charge) */
    s32 accel_bonus_boost_frames;       /* 0x020: MachineGObj_StartAccelBonus's vcExtendBoostFrames argument (boost_min_frames' role for the accel bonus) */
    f32 boost_effect_charge;            /* 0x024: a boost released at or above this charge_value starts vcStartBoostEffect (vcUpdateBoostGain); as boost_rumble_charge / boost_extend_charge */
    f32 boost_extend_charge;        /* 0x028: a boost released at or above this charge_value extends the boost frames */
    u8 pad2C[0x34 - 0x2C];
    f32 hit_sfx_l_min;                  /* 0x034: machine-machine / machine-object bumps: SFX_char_hit_l when the two contact speeds of Trigger_CalcPairPushback add up to it, else _s (vcCheckMachineBump, vcCheckItemBump) */
    f32 bump_ref_speed;             /* 0x038: vcRequestBumpAnim: the bump amplitude is the pick row's bump_scale * speed / it; on material 0x1D the speed
                                     *  used is it */
    u8 pad3C[0x48 - 0x3C];
    f32 damage_frames_scale;            /* 0x048: damage frames per hit amount (vcSetDamage: n = amount * it, at least 1; the level thresholds below compare n) */
    f32 damage_level_frames[2];     /* 0x04C: vcSetDamage: damage frames below [0] give damage.level 0, below [1] level 1, else 2 */
    s32 damage_intangible_frames[3]; /* 0x054: vcGiveIntangibility per damage.level (vcSetDamage); as RdCommonParam.damage_intangible_frames */
    u8 pad60[0x68 - 0x60];
    f32 wrong_way_angle;            /* 0x068 [deg] VcWork.wrong_way (vcUpdateWrongWay): the angle between the machine's
                                     * forward and the course spline beyond which it counts as facing the wrong way */
    f32 wrong_way_min_move;         /* 0x06C ... while it moved at least this far along the course since the last frame */
    f32 wrong_way_on_frames;        /* 0x070 frames of that before the flag is set */
    f32 wrong_way_off_frames;       /* 0x074 frames without it before the flag is cleared */
    s32 spin_panel_frames;          /* 0x078: the spin length a spin panel gives (vcCheckSpinPanel: mpGetSpinZone, plIncrementSpinPanelNum, vcStartSpin's
                                     *  val = VcWork.spin.frames) */
    s32 spin_brake_frames;              /* 0x07C: VcWork.spin.brake_frames at the spin start (vcStartSpin, vcactionquickspinturn.c) */
    f32 spin_brake;                     /* 0x080: vcApplyBrake while the (quick) spin turn is grounded (vcActionQuickSpinTurn_Phys, vcActionSpinTurn_Phys during spin.brake_frames) */
    f32 spin_wall_reflect;              /* 0x084: VcWork.wall_reflect at vcActionQuickSpinTurn_Enter / vcActionSpinTurn_Enter */
    f32 spin_end_effect_frames;         /* 0x088: vcActionQuickSpinTurn_Anim requests the end effect this many frames before spin.anim_len */
    f32 trail_min_speed;            /* 0x08C: below this speed no airflow trail segment is made (vcSpawnAirflowTrail) */
    f32 trail_min_strength;         /* 0x090: a segment's strength floor and the strength it fades to */
    f32 trail_fade_dist;            /* 0x094: the radius a segment grows by over its lifetime */
    f32 trail_force_scale;          /* 0x098: the linked-airflow force scale (vcUpdateTrailForce) */
    f32 trail_ef_step;                  /* 0x09C: VcWork.trail_ef_accum spawns one trail effect per step of it (vceffect.c) */
    f32 skid_ef_step;                   /* 0x0A0: VcWork.skid_ef_accum spawns one drift effect per step of it (vcStarUpdateDriftEffect, vcWheelUpdateDriftEffect); as trail_ef_step */
    u8 padA4[0xA8 - 0xA4];
    s32 rail_blend_time;            /* 0x0A8: frames the machine eases onto a rail (VcMoveRail.blend_frames counts it down, vcUpdateRailPos) */
    f32 rail_thrust;                /* 0x0AC: VcWork.thrust while on a rail (vcSetRailThrust); the thrust term of the rail speed cap (vcApplyRailThrust) */
    s32 rail_stick_frames;              /* 0x0B0: vcCheckRailChange: when the rail stick_up / stick_down counter (stick_tilt_y) reaches it, the next rail up / down is taken (grGetRailUpLeapTarget / grGetRailDownLeapTarget) */
    f32 slope_turn_dead_angle;                        /* vcTurnDownhill: no turn while the heading is within it (degrees) of straight uphill; 0x0B4 */
    /* 0xB8..0xE0 are the wall-response tunables of vcmap.c (vcUpdateWallTurn / vcBounceOffWallOnCourse /
     * vcCalcWallTurnDir / vcBounceOffWallInAir); "speed" is the velocity into the wall (-vel . n) */
    f32 wall_push_effect_speed;     /* 0x0B8: vcBounceOffWallInAir: at or over it the first wall_push frame rumbles the
                                     * rider (vcStartRumble), runs colanim 0x16 and the effect 0x3A99B */
    f32 wall_turn_flip_angle;       /* 0x0BC: vcCalcWallTurnDir: the turn direction is flipped when it is this far
                                     * (degrees) from the velocity */
    f32 wall_turn_max_angle;        /* 0x0C0: vcUpdateWallTurn: wall_turn is set only for a glancing angle below it (degrees) */
    f32 wall_turn_min_speed;        /* 0x0C4: vcUpdateWallTurn / vcCalcWallTurnDir: no wall_turn at or under this speed */
    s32 wall_turn_hold_frames;      /* 0x0C8: vcCalcWallTurnDir: the stick held down / up longer than this keeps the turn off */
    f32 wall_colanim_speed;         /* 0x0CC: on a wall's first frame (not prev_wall_hit), at or over it the rider
                                     * rumbles (vcStartRumble) and colanim 0x15 runs */
    f32 wall_effect_speed;          /* 0x0D0: ... and at or over it vcRequestQuakeEffect runs */
    f32 wall_push_min_speed;        /* 0x0D4: vcBounceOffWallInAir: a face with the grIsAirWallFace flag starts / adds wall_push only above it */
    s32 wall_push_frames;           /* 0x0D8: vcBounceOffWallInAir: VcWork.wall_push_frames at a new push */
    f32 wall_push_blend;            /* 0x0DC: vcBounceOffWallInAir: a push during one adds it * frames left / wall_push_frames of the new one */
    f32 wall_push_max;              /* 0x0E0: vcBounceOffWallInAir: the push vector's length cap (lbvector_ClampLength) */
    f32 headon_min_speed;               /* 0x0E4: the head-on hitbox: HitInit.min_rel_speed (vcInitHeadOnHitColl) and the pos_delta length vcUpdateHeadOnHitColl arms it at */
    f32 takeoff_rumble_speed_per_frame;                        /* vcTakeoff: the takeoff rumble lasts speed / it frames (vcStartRumble's last argument is HSD_PadRumbleActiveID's frame); 0x0E8 */
    s32 takeoff_rumble_frames_max;                        /* ... at most it; 0x0EC */
    u32 perfect_landing_air_frames;     /* 0x0F0: vcLand sets perfect_landing when a ridden machine lands after at least this many air_frames */
    f32 drop_pitch_return_speed;                        /* degrees per frame the pitch returns to 0 in the drop state (vcDrop_UpdatePitch); 0x0F4 */
    f32 drop_roll_return_speed;                        /* the same for the roll (vcDrop_UpdateRoll), as VcParam.roll_return_speed; 0x0F8 */
    s32 drop_wait_frames;                        /* VcWork.mv.drop.timer once the drop motion has ended (vcDrop_CheckEnd); 0x0FC */
    s32 superjump_blend_frames;         /* 0x100: VcMoveSuperJump.blend_frames at the enter (vcSuperJump_Init) and its divisor (vcFollowSuperJumpPath) */
    s32 gondola_slide_frames;           /* 0x104: VcMoveGondola.slide_frames at the enter (vcStartGondola) and its divisor (vcFollowGondola) */
    f32 wait_run_brake;                 /* 0x108: vcApplyBrake in vcWaitRun_Phys */
    f32 var_ground_reach_extra;                       /* 0x10C */
    f32 slot_model_scale;               /* 0x110: VcWork.model_scale when a machine takes a slot (vcAllocSlot) or a formation slot (vcJoinFormation) */
    f32 stopped_speed;                       /* below it the machine counts as standing still (VcWork.stopped, vcUpdateStopped); the boost's EfKind_P_1_DashSlip sparks need more (vceffect.c); 0x114 */
    f32 arrow_tilt_angle;               /* 0x118: vcUpdateArrowTilt: the arrow joint child tilts to it * vcGetRiderStickY (rotation x) */
    f32 arrow_tilt_step;                /* 0x11C: vcUpdateArrowTilt: the largest arrow tilt change per frame */
    f32 anim_rate_up_max;               /* 0x120: vcStarAnimThink: the largest per-frame rise of star.anim_rate */
    f32 anim_rate_down_max;             /* 0x124: vcStarAnimThink: the largest per-frame drop of star.anim_rate */
    s32 panel_hitlag;                       /* vcSetExtraHitlag on a dash, spin or floor-switch panel (vcSetPanelHitlag); as powerup_hitlag; 0x128 */
    f32 low_hp_ratio;                   /* 0x12C: hp below it * param.hp_max is low HP (vcIsHPLow, Machine_GiveDamage, vcUpdateHeal: colour anim 0x30) */
    s32 boost_hit_frames;               /* 0x130: VcWork.boost_hit_frames at the boost hit (vcUpdateBoostHitColl) */
    f32 crash_launch_angle;                       /* degrees: vcWaitCrash_Enter turns the knocked-away velocity up by it; 0x134 */
    f32 crash_sfx_large_min;                 /* 0x138: vcWaitCrash_Enter: a crash strength above it plays SFX_char_hit_obj_nora_l, else SFX_char_hit_obj_nora_s */
    f32 knock_weight_scale;             /* 0x13C: vcCheckKnockAway: both machines' weights are scaled by it */
    f32 knock_offense_scale;            /* 0x140: vcCheckKnockAway: the other machine's param.offense is scaled by it */
    f32 crash_gravity_scale;                       /* vcWaitCrash_Phys: gravity = param.knock_gravity * (it * weight); 0x144 */
    f32 crash_speed_max_div;                       /* vcWaitCrash_Phys: the speed cap is param.knock_speed_max / (it * weight); 0x148 */
    f32 wall_stuck_speed;               /* 0x14C: vcCheckWallStuck: the speed into the wall (dot * |pos_delta|) above which a City Trial machine may stick */
    s32 wall_stuck_chance;              /* 0x150: vcCheckWallStuck: then it sticks when HSD_Randi(it) == 0 */
    s32 wall_stuck_frames;              /* 0x154: VcWork.wall_stuck_timer at vcTakeoff (no new wall stick while it runs, vcCheckWallStuck) */
    f32 wall_stuck_angle;               /* 0x158: vcCheckWallStuck: degrees; the move must be within it of the wall normal */
    f32 push_forward_stick;             /* 0x15C: nml_stickX at or above it is the push-forward input (vcWheelRunPushForward_CheckEnter, vcStarRunPushForward_CheckEnter, vcStarRunPush_CheckEnterFromForward, vcWheelRunPush_CheckEnterFromForward) */
    f32 push_forward_anim_rate;         /* 0x160: vc{Star,Wheel}RunPushForward_Phys: the push anim rate = nml_stickX * it (VcMove{Star,Wheel}run.anim_rate) */
    f32 push_forward_speed;             /* 0x164: vc{Star,Wheel}RunPushForward_Phys: the push velocity = nml_stickX * it along the forward */
    f32 push_forward_brake;                       /* vc{Star,Wheel}RunPushForward_Phys: the velocity along the ground lost per frame (vcStarApplyPushForwardBrake, vcWheelApplyPushForwardBrake); 0x168 */
    s32 fall_death_frames;              /* 0x16C: VcMoveFallDeath.fall_timer at the fall (Machine_SetFallDead) */
    s32 heal_frames_min;                /* 0x170: VcWork.heal_frames is at least it (vcStartHeal / vcStartFullHeal) */
    f32 rough_ef_dist_scale;                       /* the surface-effect distance scale on rough ground, times rough_scale (vcAddSurfaceEffectDist); 0x174: (VcWork.rough_scale) */
    f32 surface_ef_interval;                 /* 0x178: the surface effect code restarts VcWork.surface_ef_dist from it after each surface effect (the travelled length between two; as VcWheelAttr.skid_ef_interval) */
    f32 surface_ef_dist;                /* 0x17C: VcWork.surface_ef_dist's start and cap; the surface effect fires once
                                     * the travelled length reaches it (vcInitSurfaceEffect, vceffect.c); also the
                                     * least |move_delta| per frame that counts (vcAddSurfaceEffectDist) */
    s32 vanish_frames;                       /* the frames until the vanishing machine is freed or hidden (vcWaitVanish_Enter); 0x180 */
    f32 vanish_vel;                     /* 0x184: vcWaitVanish_Enter: the upward vel.y the vanishing machine starts with (SFX_vehicle_nora_takeoff) */
    f32 vanish_vel_max;                 /* 0x188: vcWaitVanish_Phys: the vel.y cap */
    f32 vanish_accel;                   /* 0x18C: vcWaitVanish_Phys: accel.y */
    s32 vanish_frames_min;              /* 0x190: vcAllocSlot: a timed_vanish machine's slot timer = it + HSD_Randi(vanish_frames_max - it) */
    s32 vanish_frames_max;              /* 0x194: vcAllocSlot: the upper end of that range */
    u8 pad198[0x19C - 0x198];
    s32 water_ef_interval;              /* 0x19C: frames between the water sprays 240039 / 240040 (VcWork.water_ef_timer, vcUpdateEffects) */
    f32 damage_multiplier;              /* 0x1A0: vcSetDamageMultiplier outside City Trial and the stadiums */
    f32 damage_multiplier_city;         /* 0x1A4: vcSetDamageMultiplier in City Trial (gmIsInCity) */
    f32 damage_multiplier_stadium[2]; /* 0x1A8: per stadium group (vcSetDamageMultiplier; >= 2 entries) */
    u8 pad1B0[0x1C8 - 0x1B0];
    Vec3 formation_offset[6];       /* 0x1C8: per vcFormationNum the formation spawn's offset from formation_start,
                                     * turned to the formation direction (vcgenerator.c vcGeneratorSpawnFormation) */
    s32 powerup_hitlag;                 /* 0x210: vcSetExtraHitlag when the machine touches a power-up (vcCheckItemPickup) */
    s32 ko_hitstop_frames;                       /* vcOnKO's hitstop: frames frozen; 0x214 */
    s32 ko_hitstop_slow_frames;                       /* ... then the slowed tail's length; 0x218 */
    f32 ko_hitstop_slow_scale;                       /* ... and the factor on the frame period during it (PadAlarm_SetReqPeriod); 0x21C */
    f32 defense_max;                    /* 0x220: the cap of VcParam.defense after the patch scaling (vcUpdateParam, vcReloadParam) */
} VcCommonParam; /* >= 0x224 */

/* the machine sound tables of the common machine data (VcCommonData sound_common / sound_kind_param / sound_kind;
 * vcaudio.c is their code: the engine, ground and rail loops and the one-shot effects).  Types from every view's
 * access types; offset names. */
typedef struct VcSoundRow {             /* one ground / rail sound row: VcSoundCommon.rows[grGetMaterialSoundRow(face)] */
    SfxId ground_loop;                             /* 0x0: vcGroundSFXThink (the ground loop) */
    SfxId ground_rumble_loop;             /* 0x4: the ground rumble loop on VcWork.ground_rumble_fgm_instance, by VcWork.rough_material (vcUpdateAudioEmitter) */
    SfxId rail_loop;                             /* 0x8: the rail loop (vcStartSurfaceLoop, vcUpdateSurfaceLoop, vcPlaySpawnSound) */
    s32 landing;                             /* the landing sound on that ground (-1 = none); 0xC: vcPlayGroundLandingSFX */
} VcSoundRow;
typedef struct VcSoundCommon {          /* VcCommonData.sound_common (vcSoundCommon) */
    f32 radius;                         /* 0x00: the machine emitter's radius (vcInitAudio -> VcWork.radius) */
    f32 var_leave_radius;                             /* 0x04 */
    f32 speed_range;                             /* 0x08: vcUpdateAudioEmitter: the ground rumble loop starts at this |move_delta| (range speed_range..speed_range_max) */
    f32 speed_range_max;                     /* 0x0C: the end of that range: the ground rumble loop's volume is (|move_delta| - speed_range) / (it - speed_range), capped at 1 */
    SfxId wind_loop;                      /* 0x10: the wind loop on VcWork.wind_fgm_instance (vcUpdateAudioEmitter) */
    f32 wind_level_rate;                     /* 0x14: VcWork.wind_level += it * (trail_force - wind_level) per frame (vcUpdateAudioEmitter) */
    f32 wind_volume_scale;              /* 0x18: wind volume = min(wind_level * this, 1) */
    f32 wind_pitch_scale;               /* 0x1C: wind pitch = wind_level * this * (wind_pitch_max - wind_pitch_min) + wind_pitch_min */
    f32 wind_pitch_max;                 /* 0x20 */
    f32 wind_pitch_min;                 /* 0x24 */
    f32 oneshot_threshold;                            /* 0x28: vcPlayImpactSFX: the threshold */
    s32 oneshot_cooldown;                            /* 0x2C: vcPlayImpactSFX: -> VcWork.oneshot_cooldown (a cooldown) */
    f32 oneshot_range;                            /* 0x30: vcPlayImpactSFX maps the range oneshot_range..oneshot_range_max onto oneshot_volume_min..max */
    f32 oneshot_range_max;                   /* 0x34: the end of the one-shot range: volume oneshot_volume_max at or above it */
    f32 oneshot_volume_min;             /* 0x38: the one-shot's volume at oneshot_range (vcPlayImpactSFX) */
    f32 oneshot_volume_max;             /* 0x3C: its volume at oneshot_range_max */
    s32 crash_sfx_count;                     /* 0x40: vcWaitCrash_Enter: mv.shared2.sfx_count; vcWaitCrash_Coll plays the crash sound on each ground bounce while it counts down */
    VcSoundRow rows[1];                 /* 0x44: per face sound kind */
} VcSoundCommon;
typedef struct VcSoundKindParam {       /* VcCommonData.sound_kind_param[kind] (vcSoundKindParam) */
    SfxId oneshot;                             /* 0x00: a one-shot id (vcPlayImpactSFX, vcBounceOffCeiling) */
    f32 rumble_scale;                   /* 0x04: the rumble loop's volume = level * this (vcSetRumbleLoopLevel / vcUpdateRumbleLoop) */
    VcSoundCurve ground_loop;                    /* 0x08: the ground loop (vcGroundSFXThink) */
} VcSoundKindParam; /* size 0x1C */
typedef struct VcSoundKind {            /* VcCommonData.sound_kind[kind][VcWork.machine_kind] (vcSoundKind) */
    SfxId engine_loop;                             /* 0x00: the engine loop (vcUpdateEngineLoop) */
    SfxId charge_loop[3];                 /* 0x04: the charge loops, by charge_value below charge_split[0] / [1] / else (vcUpdateAudioEmitter) */
    SfxId boost_l;                        /* 0x10: the boost release by charge_value >= boost_l_threshold / >= boost_m_threshold / else */
    SfxId boost_m;                        /* 0x14:  (vcPlayBoostSFX; nothing below boost_threshold) */
    SfxId boost_s;                        /* 0x18 */
    SfxId offrail_loop;                            /* 0x1C: the off-rail loop (vcStartSurfaceLoop, vcPlaySpawnSound) */
    SfxId rumble_loop;                    /* 0x20: the rumble loop on VcWork.rumble_fgm_instance (vcSetRumbleLoopLevel / vcUpdateRumbleLoop) */
    SfxId quick_spin;                     /* 0x24: a one-shot (vcactionspinturn.c) */
    SfxId engine_start;                   /* 0x28: one-shots played together on mounting (vcBoard_Enter) */
    SfxId surface_start;                  /* 0x2C */
    SfxId overheat;                       /* 0x30: a one-shot on the overcharge discharge (vcChargeUpdate) */
    f32 speed_cap;                            /* 0x34: vcUpdateSurfaceLoop: the move_delta speed cap */
    f32 loop_pitch_scale;            /* 0x38: vcUpdateSurfaceLoop: loop pitch target = speed * this + loop_pitch_base */
    f32 loop_pitch_base;             /* 0x3C */
    f32 loop_pitch_step;             /* 0x40: the loop pitch step limit per frame */
    f32 loop_volume_scale;           /* 0x44: loop volume = speed * this + loop_volume_base */
    f32 loop_volume_base;            /* 0x48 */
    f32 loop_volume_step;            /* 0x4C: the loop volume step limit per frame */
    f32 loop_volume_rail;            /* 0x50: loop volume factor on a rail */
    f32 loop_volume_air;             /* 0x54: loop volume factor when ground_or_air == 1 */
    f32 loop_volume_quick_spin;         /* 0x58: the surface loop's volume scale during a quick spin */
    f32 engine_volume_scale;         /* 0x5C: vcUpdateEngineLoop (the engine loop): engine volume = engine_level * this + engine_volume_base */
    f32 engine_volume_base;          /* 0x60 */
    f32 engine_volume_step;          /* 0x64: the engine volume step limit per frame */
    f32 engine_volume_air;           /* 0x68: engine volume factor when ground_or_air == 1 */
    f32 engine_volume_quick_spin;       /* 0x6C: the engine's volume scale during a quick spin */
    f32 engine_pitch_scale;          /* 0x70: engine pitch blend = min(engine_level * this, 1) */
    f32 engine_pitch_step;           /* 0x74: the engine pitch step limit per frame */
    f32 engine_pitch_max;            /* 0x78: the engine pitch at blend 1 */
    f32 engine_pitch_min;            /* 0x7C: the engine pitch at blend 0 */
    f32 charge_split[2];                /* 0x80: the charge_value steps between the charge loops */
    f32 boost_l_threshold;              /* 0x88 */
    f32 boost_m_threshold;              /* 0x8C */
    f32 boost_threshold;                /* 0x90: no boost release below it */
} VcSoundKind; /* size 0x94 */

/* the blocks of VcCommonData.anims / stat_rows / star_generator. */
typedef struct VcAnimPick {             /* VcCommonAnims.picks[grGetMaterialBumpRow(kind)] (vcbump.c) */
    s32 w[10];                          /* 0x00: the weights of anim[0..8] (9: none), summed against HSD_Randi(100) */
    s32 bump_interval;                  /* 0x28: -> VcWork.bump_interval (vcRequestBumpAnim) */
    f32 anim_rate;                            /* 0x2C: the anim rate (HSD_AObjSetRate) */
    f32 bump_scale;                     /* 0x30: VcWork.bump_scale = speed / common bump_ref_speed * it (vcRequestBumpAnim) */
} VcAnimPick; /* size 0x34 */
typedef struct VcCommonAnims {
    struct HSD_AnimJoint* anim[10];     /* 0x00: HSD_JObjAddAnim descriptions (vcbump.c) */
    VcAnimPick* picks;                  /* 0x28: one bump pick row per ground material (grGetMaterialBumpRow(kind), vcRequestBumpAnim) */
    struct HSD_AnimJoint* skid_anim[2];       /* [0] sliding to the right, [1] to the left; 0x2C: vcUpdateSkidAnim's two anims (by the side . move_delta sign) */
} VcCommonAnims;
typedef struct VcStatRow {              /* VcCommonData.stat_rows[stat] */
    f32 scale_min;                      /* 0x0: vcGetPatchStatScale at stat level -1 (1.0 at 0, linear in between) */
    f32 scale_max;                      /* 0x4: the scale at stat level +1 */
    u8 color[4];                        /* 0x8: the stat's colour (vcRefreshStatColAnim: RGBA / 255 into colour anim 0x25) */
} VcStatRow; /* size 0xC */
typedef struct VcGenRate {              /* VcGenTables.normal / mode2 rows (vcGeneratorThink) */
    f32 progress_max;                             /* the row is used up to this match progress (1 - time left / total_match_frames); 0x0 */
    s32 min;                            /* 0x4 */
    s32 max;                            /* 0x8 */
} VcGenRate;
typedef struct VcGenWeights {           /* VcGenTables.kind_weights rows: the first row with f <= key is used (vcGeneratorSpawn,
                                         * vcGeneratorSpawnFormation) */
    f32 key;                            /* 0x00 */
    f32 w[26];                          /* 0x04: one weight per kind */
} VcGenWeights; /* size 0x6C */
typedef struct VcGenPick {              /* VcGenTables.area_picks rows (vcGeneratorPickAreaPos) */
    s32 id;                             /* 0x0 */
    s32 weight;                         /* 0x4 */
} VcGenPick;
typedef struct VcGenTables {
    VcGenRate* normal;                  /* 0x00 */
    VcGenRate* mode2;                   /* 0x04: when gmGetCurrentCityMode() == 2 */
    VcGenWeights* kind_weights;                   /* 0x08 */
    VcGenPick* area_picks;                      /* 0x0C */
    s32* weights;                           /* 0x10: vcGeneratorPickKind reads weights[0xB + i], i < 26 */
} VcGenTables;

typedef struct VcCommonData {
    VcCommonParam* param;               /* 0x00: cached in stc_vcCommonParam */
    struct ScriptEntry* colanim_scripts;             /* 0x04: the machines' colour-animation script table (lbcolanim_Apply, vcApplyColAnim) */
    VcSoundCommon* sound_common;        /* 0x08: cached in vcSoundCommon */
    VcSoundKindParam* sound_kind_param; /* 0x0C: [kind], cached in vcSoundKindParam */
    VcSoundKind** sound_kind;           /* 0x10: [kind][VcWork.machine_kind], cached in vcSoundKind */
    VcCommonAnims* anims;                 /* 0x14: the bump and skid animations (vcRequestBumpAnim, vcUpdateSkidAnim) */
    struct HSD_Joint* arrow_joint;              /* 0x18: the arrow model (vcCreateArrow: HSD_JObjLoadJoint) */
    VcStatRow* stat_rows;                     /* 0x1C: one row per stat (vcGetPatchStatScale, vcRefreshStatColAnim) */
    VcGenTables* star_generator;                   /* 0x20: the City Trial star generator's tables (vcgenerator.c) */
    struct HitInit* headon_hit;                /* 0x24: hit slot 3's parameters (vcInitHeadOnHitColl) */
    struct HitInit* candy_hit;                /* 0x28: hit slot 2's (vcInitCandyHitColl) */
    struct HitInit* boost_hit;                /* 0x2C: hit slot 1's (vcInitBoostHitColl) */
} VcCommonData;

/* the loaded archive's root (vcLoadCommon); every user's view of it was one of these blocks. */
extern VcCommonData* stc_vcDataCommon;

extern VcCommonParam* stc_vcCommonParam;
/* the machine sound tables, cached from VcCommonData by vcLoadCommon */
extern VcSoundCommon* vcSoundCommon;
extern VcSoundKindParam* vcSoundKindParam;
extern VcSoundKind** vcSoundKind;

#endif
