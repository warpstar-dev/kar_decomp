#ifndef GAME_RDDATA_H
#define GAME_RDDATA_H

/*
 * rdDataCommon: the riders' common archive RdCommon.dat (rdLoadCommon -> stc_rdDataCommon).
 * Its root is a table of block pointers; root[0], the riders' common parameters, is cached in
 * stc_rdCommonParam; root[1] is the riders' sound script table (lbcolanim_Apply(.., root->colanim_scripts, idx, 0),
 * Rider_ApplyStateColAnim), root[2] a block whose word +4 is a count (RdMash_Start), root[4] an animation (rdInitHitlagShakeAnim).
 * RdCommonParam field types are the load/store types of every access in the rider units.
 * Names only where the code shows the meaning; the rest keep their offset. At least 0x27C bytes (highest 0x278).
 */

#include "types.h"

typedef struct RdCommonParam {
    f32 dzx;                        /* 0x000: main stick x dead zone: rdFreeMove_Input rescales x to (x -+ dzx) / (1 - dzx) */
    f32 dzy;                        /* 0x004: main stick y dead zone (rdFreeMove_Input) */
    f32 dz_analog;                      /* 0x008: analog trigger dead zone: Rider_InputThink zeroes nml_analog at or below it (as dzx / dzy / dzcx / dzcy) */
    f32 dzcx;                       /* 0x00C: C stick x dead zone (rdFreeMove_Input) */
    f32 dzcy;                       /* 0x010: C stick y dead zone (rdFreeMove_Input) */
    f32 stick_max_x;                /* 0x014: main stick x full tilt: Rider_InputThink / Rider_ConvertDPadToStick clamp to +-it, Rider_ApplyStickCurves
                                     * normalises by (it - dzx) */
    f32 stick_max_y;                /* 0x018: the same for y */
    f32 analog_a_threshold;         /* 0x01C: max(nml_analogL, nml_analogR) >= it presses PAD_BUTTON_A (Rider_InputThink) */
    s32 dpad_frames;                /* 0x020: frames the d-pad stick takes to full tilt (Rider_InitDPadStickStep: step = stick_max / it) */
    f32 curveX[11];                 /* 0x024: main stick x response, sampled at (|x| - dzx) / (stick_max_x - dzx) (Rider_ApplyStickCurves) */
    f32 turn_curve[11];             /* 0x050: |stick x| -> turn target table (Rider_UpdateTurnBlend: RdWork.turn_blend approaches it) */
    f32 turn_blend_rate;            /* 0x07C: the share of (target - turn_blend) taken per frame (Rider_UpdateTurnBlend) */
    f32 turn_blend_step;            /* 0x080: the largest turn_blend change per frame (Rider_UpdateTurnBlend) */
    f32 curveY[11];                 /* 0x084: main stick y response (Rider_ApplyStickCurves) */
    u8 padB0[0xE4 - 0xB0];
    f32 knockback_scale;                /* 0x0E4: the knock-back speed per damage amount: knockback_vel = HitDamage.knockback_dir *
                                     * amount * it (rdgetoffdamage.c, Rider_LaunchOnKo); VcParam.knockback_scale's role
                                     * (vcdamage.c) */
    u8 padE8[0xF0 - 0xE8];
    f32 damage_timer_scale;                  /* 0x0F0: the damage timer frames per damage amount (Rider_CalcDamageTime: mv.co.damage_timer = amount * it; rdKirbyGetOffDamage_SetDamage / Rider_LaunchOnKo); knockback_scale's twin */
    u8 padF4[0x108 - 0xF4];
    f32 hitlag_max;                 /* 0x108: the hitlag frame cap (Rider_GetHitlagMax; Rider_SetHitlag / vcSetHitlag / wnSetHitlag) */
    f32 hitlag_mul;                 /* 0x10C: hitlag frames per damage point (Rider_GetHitlagMul; Melee ftCommonData x198) */
    f32 hitlag_base;                /* 0x110: hitlag frames added (Rider_GetHitlagBase; Melee ftCommonData x19C) */
    u8 pad114[0x118 - 0x114];
    s32 thresh[3];                  /* 0x118: count thresholds picking scale[i] (Rider_StartHitlagShake) */
    f32 scale[4];                   /* 0x124: joint scale per threshold band (Rider_StartHitlagShake) */
    f32 hitlag_scale_fire;              /* 0x134: the hitlag factor of damage kind 1 (the kinds are the rows of vcActionDamage_EnterTable: 1 fire); the rider's and the machine's hits scale their hitlag by it, 1.0 for the kinds without a member */
    f32 hitlag_scale_elec;              /* 0x138: damage kind 2 (vcActionDamageElec_Enter) */
    f32 hitlag_scale_spin;              /* 0x13C: damage kind 6 (vcActionDamageSpin_Enter) */
    f32 hitlag_scale_numb;              /* 0x140: damage kind 7 (vcActionDamageNumb_Enter) */
    f32 hitlag_scale_ice;               /* 0x144: damage kind 4 (vcActionDamageIce_Enter) */
    f32 hitlag_scale_cutup;             /* 0x148: damage kind 3 (vcActionDamageCutup_Enter) */
    f32 sleep_mash_time;                /* 0x14C: the sleep states' mash timer start (Rider_StartMash in rdSleep_Enter
                                     * rdkirbywksleep.c, rdKirbyCpSleep_Enter rdkirbycpsleep.c; machine getter vcGetSleepMashTime)
                                     * */
    f32 sleep_mash_decay;               /* 0x150: taken off mash.timer each sleep frame (rdkirbywksleep.c, rdkirbycpsleep.c; getter vcGetSleepMashDecay) */
    f32 sleep_mash_step;                /* 0x154: Rider_UpdateMash's step in the sleep inputs (rdkirbywksleep.c, rdkirbycpsleep.c; getter vcGetSleepMashStep) */
    f32 damage_ice_stick_scale;         /* 0x158: rdDamageIce_Input: the stick input handed to the frozen machine is scaled by it */
    f32 ice_mash_time;                  /* 0x15C: the frozen mash timer per damage taken (rdGetOffDamageIce_Start: Rider_StartMash(.., it * taken * damage scale); machine getter vcGetIceMashTime); as sleep_mash_time */
    f32 ice_mash_damage;                /* 0x160: rdGetOffDamageIce_OnDamage: mash.timer -= it * taken */
    f32 ice_mash_decay;                 /* 0x164: rdGetOffDamageIce_Anim: taken off mash.timer each frame; as sleep_mash_decay */
    f32 ice_mash_step;                  /* 0x168: rdGetOffDamageIce_Input: Rider_UpdateMash's step; as sleep_mash_step */
    f32 mash_stick_threshold;           /* 0x16C: Rider_UpdateMash (rdcommon.c): nml_stickX / Y beyond +-it counts as a mash direction */
    f32 spring_impulse_max;                  /* 0x170: Rider_UpdateSpring: the clamp of the up-axis change of pos_delta added to the spring acceleration */
    f32 spring_stretch_accel;                /* 0x174: Rider_UpdateSpring: the acceleration while the displacement is negative (spring_stiffness is the compressed side) */
    f32 spring_stretch_damp;                 /* 0x178: Rider_UpdateSpring: past spring_stretch_max and still moving out, acc += it * -(spring_vel + acc) */
    f32 spring_stiffness; /* 0x17C: Rider_UpdateSpring (RdWork.spring_disp displacement, spring_vel velocity): the restoring acceleration for a positive displacement is -spring_stiffness * displacement / max compression */
    f32 spring_stretch_end_damp;                       /* Rider_UpdateSpring: the velocity lost when the stretched spring swings back through rest (it stops there when slower); 0x180 */
    f32 spring_squash_end_damp;                       /* the same when the compressed spring swings back; 0x184 */
    f32 spring_stretch_vel_max;                       /* ... and the velocity cap into the stretched side then; 0x188 */
    f32 spring_squash_rate; /* 0x18C: the aux joint's target scale y is 1 - displacement * this (Rider_UpdateSpring; (1 - spring_min_scale_y) / this is the max compression) */
    f32 spring_min_scale_y; /* 0x190: the floor of that target scale y (Rider_UpdateSpring) */
    f32 spring_scale_follow; /* 0x194: the fraction of (target - current) scale y applied per frame (Rider_UpdateSpring) */
    f32 spring_stretch_max;                  /* 0x198: Rider_UpdateSpring: the negative displacement where spring_stretch_damp starts (sets RdWork.spring_overstretched) */
    f32 spring_lift_rate; /* 0x19C: the aux joint's translate y is -displacement * this for a negative displacement (Rider_UpdateSpring) */
    f32 stick_tilt_x;               /* 0x1A0: the main stick x tilt that RdWork.stick_frames_right / _left count from (Rider_InputThink) */
    f32 stick_tilt_y;               /* 0x1A4: the same for stick_frames_up / _down */
    f32 quick_spin_stick;               /* 0x1A8: Rider_UpdateQuickSpinTimers: nml_stickX beyond +-it ... */
    f32 quick_spin_flick_frames;        /* 0x1AC: ... while stick_frames_right / _left is below it restarts flick_right_frames / flick_left_frames */
    f32 quick_spin_frames;              /* 0x1B0: Rider_CheckQuickSpinInput: a quick spin when one side was flicked now and the other less than it frames ago */
    u8 pad1B4[0x1B8 - 0x1B4];
    f32 patch_drop_min_damage;                       /* Rider_DropPatchesByDamage: a hit drops patches only when its damage is above it; 0x1B8 */
    s32 patch_drop_mode0_count;     /* 0x1BC: Rider_DropPatches mode 0: the drop count [karchipelago docs patch-drop-system] */
    s32 patch_drop_respawn_frames;                       /* the dropped patch's ItWork.respawn_timer (itlib_SpawnThrowItemWithPickupWait); 0x1C0 */
    f32 patch_drop_y_offset;        /* 0x1C4: added to the drop's spawn y (Rider_SpawnDropPatch) [karchipelago docs patch-drop-system] */
    f32 patch_drop_mode2_factor;    /* 0x1C8: Rider_DropPatches mode 2: drop count = positive stat sum x this [karchipelago docs patch-drop-system] */
    f32 patch_drop_mode1_factor;    /* 0x1CC: the same for mode 1 [karchipelago docs patch-drop-system] */
    f32 patch_drop_spread;          /* 0x1D0: max fan-out angle of a drop in degrees, sign alternating with the count [karchipelago docs patch-drop-system] */
    /* three {min, max} x 3 random ranges (rditem.c picks one per drop kind: [0..1] speed, [2..3] angle in degrees,
     * [4..5] the spawn offset along the throw direction) */
    f32 patch_drop_mode0_range[6];  /* 0x1D4: drop mode 0 [karchipelago docs patch-drop-system] */
    f32 patch_drop_mode1_range[6];  /* 0x1EC: drop mode 1 */
    f32 patch_drop_mode2_range[6];  /* 0x204: drop mode 2 */
    s32 patch_drop_cooldown;        /* 0x21C: -> RdWork.patch_drop_cooldown after each drop [karchipelago docs patch-drop-system] */
    s32 patch_drop_burst_threshold; /* 0x220: from this many drops (RdWork.item_count) on Rider_TickDropPatch takes stats without
                                     * spawning items [karchipelago docs patch-drop-system] */
    s32 piece_drop_roll_max;        /* 0x224: Rider_DropPatches mode 0: HSD_Randi(this) < pieces held -> one piece drops [karchipelago docs patch-drop-system] */
    s32 damage_intangible_frames[6]; /* 0x228: intangibility frames per damage level (rdGetOffDamage_EnterState: [mv.co.damage_level]) */
    f32 hit_sfx_l_min;                  /* 0x240: rider bumps: SFX_namachar_hit_l / SFX_char_hit_l when the two contact speeds of Trigger_CalcPairPushback add up to it, else _s (rdhittrigger.c); as VcCommonParam.hit_sfx_l_min */
    f32 sdi_min_stick_mag;              /* 0x244: the hitlag stick shift (Rider_ApplySDI, RdWork.hitlag_cb of the damage states): stick length needed; Melee ftCommonData sdi_min_stick_mag, same code */
    f32 sdi_stick_window;               /* 0x248: Rider_ApplySDI: a stick_frames_* counter must be below it (a fresh push); Melee sdi_stick_window */
    f32 sdi_pos_scale;                  /* 0x24C: Rider_ApplySDI: pos moves by the camera-relative stick * it; Melee sdi_pos_scale */
    f32 down_move_stick;                /* 0x250: the GetOffDown stick threshold: below it in both axes rdGetOffDownWait_Enter (rdGetOffDownWait_CheckEnter), at or over it rdGetOffDownMove_Enter (Rider_DeadCrawlCheck) */
    f32 down_flick_stick;               /* 0x254: rdGetOffDownMove_Phys: a stick push past it while flick_frames ... counts as a flick */
    f32 flick_frames;                   /* 0x258: a stick push past down_flick_stick counts as a flick only while a stick_frames_* counter is below it (rdgetoffdownmove.c) */
    f32 down_flick_speed;               /* 0x25C: rdGetOffDownMove_Phys: the move per stick unit after a flick */
    f32 down_move_speed;                /* 0x260: rdGetOffDownMove_Phys: the move per stick unit otherwise */
    f32 down_turn_rate;                 /* 0x264: rdGetOffDownMove_Phys: Rider_TurnTowardStickDir's rate (Kirby's walk passes attr turn_rate there) */
    f32 ko_damage;                           /* 0x268: the KO launch (run when the rider is KO'd: ko = 1, the KO count goes up): the fixed damage amount behind its damage_timer and knockback_vel (it * knockback_scale) */
    f32 ko_launch_angle;                     /* 0x26C: ... knockback_vel is forward turned -it degrees about side */
    f32 ground_angle_max;                       /* degrees between the up axis and the reversed contact direction below which a contact counts as ground (Rider_IsGroundAngle); 0x270 */
    s32 death_return_intangible_frames;                       /* MachineGObj_GiveIntangibility after the death return (rdDeathReturn_Anim); 0x274 */
    s32 ko_frames;                      /* 0x278: RdMoveCo.ko_timer at the KO (Rider_DieOnMachine) */
} RdCommonParam; /* >= 0x27C */

extern RdCommonParam* stc_rdCommonParam;

/* the archive root (rdLoadCommon: stc_rdDataCommon; root[0] is cached in stc_rdCommonParam) */
/* RdCommonData.var_mash_param: the count a button mash starts with (RdMash_Start stores it in RdMash.max) */
typedef struct RdMashParam {
    s32 x0;
    s32 max; /* 0x04 */
} RdMashParam;

typedef struct RdCommonData {
    RdCommonParam* param;               /* 0x00 */
    struct ScriptEntry* colanim_scripts;             /* 0x04: the riders' colour-animation script table (lbcolanim_Apply, Rider_ApplyColAnim) */
    struct RdMashParam* var_mash_param;             /* 0x08 */
    struct RdModelBranchDesc** cracker_model; /* 0x0C: -> Cracker's second model (rdKirbyCracker_CreateModel) */
    struct HSD_AnimJoint** rider_anim;              /* 0x10: points at the rider anim (HSD_JObjAddAnim, rdInitHitlagShakeAnim) */
} RdCommonData;

extern RdCommonData* stc_rdDataCommon;

#endif
