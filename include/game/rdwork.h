#ifndef GAME_RDWORK_H
#define GAME_RDWORK_H

/*
 * The rider (Kirby) work block: the user data of a rider GObj (gobj + 0x2C), 0xAA0 bytes, zeroed and seeded
 * by Rider_InitData (rider.c) from the player's spawn description; HAL's rider prefix is
 * rd (stc_rdDataLookup). The machine the rider sits on is a separate block (game/vcwork.h, VcWork).
 * field types come from every accessor-macro / raw access in the rider units (WORK=rd); names only where the code says what a field is, the rest keep their offset (xNNN). Bits bytes
 * are the MSB-first flag bytes of game/flagbits.h.
 * 0x9F0..0xA8F are scratch regions each user types its own way: unions of per-ability (ability) and
 * per-action (act, mv) structs, as Melee's Fighter.mv; a unit's member follows from its .text range
 * (the rdKirby<Name> functions, the Rider_ActionStateChange ids).
 */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/flagbits.h"
#include "game/lbarchive.h"
#include "game/lbcolanim.h"
#include "game/hitcoll.h"
#include "game/grcoursespline.h"
#include "game/plstats.h"
#include "game/rdmash.h"
#include "game/mpcontactpush.h"
#include "game/rdstate.h"

typedef struct HSD_JObj HSD_JObj;
typedef struct HSD_GObj HSD_GObj;

/* 0x09F0..0x0A1F of RdWork: per copy-ability state; the member is the ability whose units use it. */
typedef struct RdAbilityFire { /* Fire: rdKirbyFireGet_Enter, rdKirbyCopyFire_Tick (rdKirbyCopyFire_Init sets it up) */
    f32 trail_dist;                     /* 0x9F0: the distance the machine moved since the last trail flame
                                         * (rdKirbyCopyFire_UpdateTrail drops a flame every attr fire_trail_spacing
                                         * and keeps the rest) */
    Vec3 trail_pos;                     /* 0x9F4: the machine centre of the last frame (MachineGObj_GetCenter; rdKirbyCopyFire_UpdateTrail) */
    f32 boost_fuel;                     /* 0xA00: attr fire_boost_fuel at pickup, - fire_boost_cost per boosting frame;
                                         * the ability ends below 0 (rdKirbyCopyFire_Tick) */
    u8 shot_ready : 1;                  /* 0xA04 0x80: set when A is let go after a charge (release), rdKirbyCopyFire_Trigger fires the fireball and clears it
                                         *  */
    u8 charging : 1;                    /* 0x40: A is held: charge counts up (rdKirbyCopyFire_Input) */
    u8 : 6;
    u8 padA05[0xA08 - 0xA05];
    f32 shot_fuel;                      /* 0xA08: attr fire_shot_fuel at pickup, - shot_power * fire_shot_cost per shot;
                                         * the ability ends below 0 */
    f32 shot_power;                     /* 0xA0C: the fireball's power: fire_power_min .. fire_power_max by charge /
                                         * fire_charge_frames (release); Rider_GetFirePowerRatio returns it /
                                         * fire_power_min, Rider_IsFirePowerMax tests >= fire_power_max */
    s32 charge;                         /* 0xA10: frames A was held, up to attr fire_charge_frames (rdKirbyCopyFire_Input) */
    s32 shot_cooldown;                  /* 0xA14: attr fire_shot_cooldown after a shot, counted down
                                         * (rdKirbyCopyFire_Tick); a release waits for 0 */
    s32 shot_max;                       /* 0xA18: attr fire_shot_max: with that many fireballs out the oldest is
                                         * despawned (rdKirbyCopyFire_Trigger) */
} RdAbilityFire;
typedef struct RdAbilityWheel { /* Wheel: rdKirbyWheelGet_Enter, rdKirbyCopyWheel_OnInterrupt; the machine the ability
                                 * replaced, saved at the pickup (rdKirbyCopyWheel_Init) and handed back to the
                                 * vcgenerator at the end (Rider_ReplaceMachineForAbility / vcGeneratorRemoveExist:
                                 * rdKirbyCopyWheel_Remove, rdKirbyCopyWheel_OnInterrupt) */
    s32 is_bike;                        /* 0x9F0: the replaced machine's MachineGObj_GetKind (VcWork.kind, 0 star / 1
                                         * wheel): vcMakeKind's family for vcGeneratorAddExist / vcGeneratorRemoveExist
                                         * and Rider_ReplaceMachine's is_bike at the end (rdKirbyCopyWheel_Remove,
                                         * rdKirbyCopyWheel_OnInterrupt) */
    s32 machine_kind;                   /* 0x9F4: VcWork.machine_kind (MachineGObj_GetMachineKind) */
    s32 gen_index;                      /* 0x9F8: MachineGObj_GetGenIndex (VcWork.gen_index), passed to vcGeneratorAddExist / vcGeneratorRemoveExist */
    s32 timed_vanish;                   /* 0x9FC: MachineGObj_IsTimedVanish of the replaced machine
                                         * (VcWork.timed_vanish), handed back to vcGeneratorAddExist /
                                         * vcGeneratorRemoveExist */
} RdAbilityWheel;
typedef struct RdAbilitySword { /* Sword: rdKirbySwordGet_Enter and the other rdKirbySword* states */
    s32 swing_cooldown;                 /* 0x9F0: frames before the next swing: attr sword_cooldown after a swing
                                         * (rdKirbyCopySword_ResetAttack(p, 1), rdKirbySwordAttack1End_Anim ..),
                                         * counted down by rdKirbyCopySword_Tick; rdKirbySwordAttack1Start_CheckEnter /
                                         * rdKirbySword_CheckNextAttack swing and rdKirby_DebugDraw draws the blade's
                                         * capsule only at 0 */
    u8 attack_disabled : 1;                    /* 0x9F4 & 0x80: set by the attack enters (rdKirbySwordGet_Enter,
                                         * rdKirbySwordAttack1Start_Enter, rdKirbySwordAttack2_Enter / 3_Enter), cleared
                                         * by their End states (rdKirbyCopySword_ResetAttack,
                                         * rdKirbySwordAttack3End_Anim) and on damage (rdKirbyCopySword_OnDamage); a new
                                         * swing (rdKirbySwordAttack1Start_CheckEnter / rdKirbySword_CheckNextAttack)
                                         * and the blade draw (rdkirby.c) need it clear */
    u8 : 7;
} RdAbilitySword;
typedef struct RdAbilityBomb { /* Bomb: rdKirbyBombGet_Enter and the other rdKirbyBomb* states */
    struct HSD_GObj* bomb;              /* the held bomb: Rider_CreateBomb(p) (rdKirbyBombGet_Anim), thrown by Rider_ThrowBomb (rdKirbyBombThrow_Throw, Rider_DropBomb) */
    s32 charge;                         /* frames charged: +1 per frame up to attr.kirby->bomb_charge_max (rdKirbyBombChargeStart_AddCharge / rdKirbyBombCharge_Anim) */
} RdAbilityBomb;
typedef struct RdAbilityPlasma { /* Plasma: rdKirbyPlasmaGet_Enter* and the other rdKirbyPlasma* states,
                                   * Rider_CreatePlasmaShot; the charge is the stick mash (level = 4 -
                                   * RdWork.mash.timer, rdKirbyCopyPlasma_Input) and A fires it */
    u64 effect;                         /* 0x9F0: the charge effect efRequest'd at pickup (rdKirbyCopyPlasma_Init),
                                         * removed with the ability (efDestroyByKey) */
    f32 var_charge;
    f32 var_release_time;              /* 0x9FC: 0 at pickup, RdKirbyAttr.var_plasma_release_time when the charge is cleared; while the two are
                                         * equal the charge effect plays its anim 3 (rdKirbyCopyPlasma_EffectProc) */
    Vec3 shot_offset;                   /* 0xA00: the shot's muzzle offset: rdKirbyPlasmaShoot_CheckEnter copies the
                                         * shot kind's RdKirbyAttr plasma_shot1_offset .. plasma_shot5_offset;
                                         * Rider_CreatePlasmaShot / Rider_CreatePlasmaShot3 hand it to
                                         * JObj_GetWorldPosition */
    s32 track;                          /* 0xA0C: lbaudio_AllocRiderSingleTrack() at pickup; lbaudio_StopTrack(track, 1)
                                         * at the removal (as RdActFirecracker.track); the charge sounds play on it */
    s32 shot_kind;                      /* 0xA10: the bullet kind rdKirbyPlasmaShoot_CheckEnter picks by level (5 / 6 /
                                         * 7 / 9 / 10, Rider_CreatePlasmaShot's kind; 7 fires three,
                                         * rdKirbyPlasma_Shoot) */
    s8 level;                           /* 0xA14: the charge level 0..4 (4 - mash.timer, rdKirbyCopyPlasma_Input; a new
                                         * level plays its sound, 4 the colour anim rdKirbyCopyPlasma_RestoreColAnim); 0
                                         * after a shot */
    s8 fire_timer;                      /* 0xA15: frames after a shot before charging resumes (attr
                                         * plasma_shot1_fire_frames / plasma_shot2_fire_frames for kinds 5 / 6, else 1);
                                         * rdKirbyCopyPlasma_Input counts it down while firing */
    s8 firing;                          /* 0xA16: set by the shot, cleared when fire_timer runs out; no shot or charge meanwhile */
    s8 shots_left;                      /* 0xA17: bullets left in this shot (attr plasma_shot1_shots /
                                         * plasma_shot2_shots for kinds 5 / 6, else 1): one per rdKirbyPlasma_Shoot,
                                         * the shot anim repeats until 0 (rdKirbyPlasmaShoot_Anim) */
    s8 shot_side;                       /* 0xA18: 0 at the shot, then -1 / 1 alternately per bullet of kind 6 (Rider_CreatePlasmaShot) */
} RdAbilityPlasma;
/* Spike's state byte at 0x0A00: st is the needle state rdKirbyCopyNeedle_Tick switches on (0 and 2 skip), out is
 * set while the needle is out (rdKirbyCopyNeedle_Trigger), b08 is cleared with it (rdKirbyCopyNeedle_Init). */
typedef struct RdSpikeState {
    u8 out : 1;                         /* set by rdKirbyCopyNeedle_Trigger when the needle comes out (A held); cleared on release (rdKirbyCopyNeedle_EndAttack),
                                         *  on damage (rdKirbyCopyNeedle_OnDamage) and at init */
    u8 st : 3;
    u8 b08 : 1;                         /* write-only: only cleared (rdKirbyCopyNeedle_Init, rdKirbyCopyNeedle_Tick) */
    u8 lo : 3;
} RdSpikeState;
typedef struct RdAbilitySpike { /* Spike (needle): rdKirbyNeedleGet_Enter and the other rdKirbyNeedle* states */
    u8 pad9F0[0x9F4 - 0x9F0];
    s32 sfx;                            /* 0x9F4: the needle sound (Rider_PlaySFX 0x2005E when the needle comes out,
                                         * rdKirbyCopyNeedle_Trigger; lbaudio_StopTrackHandleChain and -1 when it ends)
                                         * */
    u64 effect;                         /* 0x9F8: the needle effect (efRequest 0x5A586, rdKirbyCopyNeedle_Tick; removed
                                         * with efDestroyByKey and 0) */
    RdSpikeState needle;                /* 0xA00: the needle state */
} RdAbilitySpike;
typedef struct RdAbilityMic { /* Mic: rdKirbyMikeGet_Enter */
    u64 effect;                         /* 0x9F0: the shout effect (moved with pos by rdKirbyCpMikeLoop_PostColl, scaled
                                         * by effect_scale in rdKirbyCpMikeLoop_Enter, removed and 0 by the end paths)
                                         * */
    f32 effect_scale;                   /* 0x9F8: attr mic_effect_scale at the shout (rdKirbyCpMikeLoop_Enter: efSetQuakeScale(effect, it, it)) */
    s32 emitter;                        /* 0x9FC: the shout's emitter (lbaudio_AllocPlayerEmitter;
                                         * Rider_StartTrackSFX plays 0x2006B on it, Rider_UpdateEmitterPosition
                                         * moves it; -1 none; lbaudio_ReleaseEmitter at the end) */
} RdAbilityMic;
typedef struct RdAbilityIce { /* Ice: rdKirbyFreezeGet_Enter and the other rdKirbyFreeze* states */
    s32 sfx;                            /* 0x9F0: the freeze-breath sound (Rider_PlaySFX return in
                                         * rdKirbyCopyFreeze_Trigger; -1 none; lbaudio_StopTrackHandleChain at the end) */
    u8 var_ice_active : 1;                   /* 0x9F4 0x80: the freeze breath runs: A held on the ground starts it (Rider_StartIce with sfx), letting go, damage
                                         *  (rdKirbyCopyFreeze_OnDamage) and the ability's end stop it */
    u8 : 7;
} RdAbilityIce;
typedef struct RdAbilityTornado { /* Tornado: rdKirbyTornadoGet_Enter */
    u8 spin_right : 1;                  /* 0x9F0 0x80: the tornado spins to the right: stick x >= 0 at the charge release (rdKirbyTornadoSpinStart_CheckEnter ->
                                         *  rdKirbyTornadoSpinStart_Enter(p, 1)) or the machine's quick-spin dir > 0
                                         *  (rdKirbyTornadoSpin_CheckResume); picks the motion column
                                         *  (rdKirbyTornadoSpin_GetMotion), the effect 0x5A581 / 0x5A583 + it and the
                                         *  machine spin sign (rdKirbyTornadoSpinStart_Anim) */
    u8 charge_spin : 1;                 /* 0x40: the spin a full charge gives (rdKirbyTornadoSpinStart_CheckEnter): the TornadoChargeSpin motions
                                         *  (rdKirbyTornadoSpin_GetMotion) */
    u8 : 6;
} RdAbilityTornado;
typedef struct RdAbilityBird { /* Bird (wing): rdKirbyWingGet_Enter, rdKirbyCopyWing_Remove; as RdAbilityWheel */
    s32 is_bike;                        /* 0x9F0: as RdAbilityWheel.is_bike (rdKirbyWingGet_Enter, rdKirbyCopyWing_Remove, rdKirbyCopyWing_OnInterrupt) */
    s32 machine_kind;                   /* 0x9F4: VcWork.machine_kind */
    s32 gen_index;                      /* 0x9F8: VcWork.gen_index */
    s32 timed_vanish;                   /* 0x9FC: as RdAbilityWheel.timed_vanish */
} RdAbilityBird;
typedef union RdAbilityVars {
    RdAbilityFire fire;
    RdAbilityWheel wheel;
    RdAbilitySword sword;
    RdAbilityBomb bomb;
    RdAbilityPlasma plasma;
    RdAbilitySpike spike;
    RdAbilityMic mic;
    RdAbilityIce ice;
    RdAbilityTornado tornado;
    RdAbilityBird bird;
    u8 raw[0x30];
} RdAbilityVars;

/* 0x0A20..0x0A2F of RdWork: per-action state of the action ids 0x43..0x52. */
typedef struct RdActFirecracker { /* actions 0x43..0x47: rdKirbyCrackerGet_Enter and the states after it */
    f32 timer;      /* 0xA20: frames into the shot cycle (+1 per frame; a shot at attr cracker_fire_frame, back to 0 at cracker_cycle) */
    f32 anim_rate;  /* 0xA24: 30 / attr cracker_cycle (rdKirbyCrackerGet_Enter); the actions' anim rate, frame = timer * rate */
    s32 shots_left; /* 0xA28: attr cracker_shots at pickup, -1 per shot; the ability ends at 0 */
    s32 track;      /* 0xA2C: lbaudio_AllocRiderSingleTrack() at pickup; lbaudio_StopTrack(track, 1) when it ends */
} RdActFirecracker;
typedef struct RdActId48 { /* actions 0x48..0x4B (rdKirbyTimeBombGet_Enter enters 0x48) */
    struct HSD_GObj* bomb;              /* 0xA20: Rider_CreateTimeBomb's item; Rider_IsTimeBombBlastAttached checks it, Rider_ThrowTimeBomb places it and clears it */
} RdActId48;
typedef struct RdActGordo { /* actions 0x4C..0x4F: rdKirbyGordoPush_Anim, rdKirbyGordoPush_Throw */
    struct HSD_GObj* gordo;             /* 0xA20: the gordo held: Rider_CreateGordo at rdKirbyGordoGet_Anim, thrown and
                                         * cleared by rdKirbyGordoPush_Throw (Rider_ThrowGordo), dropped by
                                         * rdKirbyGordo_OnInterrupt on an interrupt */
    s32 throws_left;                    /* 0xA24: attr gordo_throws at the pickup (rdKirbyGordoGet_Start);
                                         * rdKirbyGordoPush_Throw counts it down, rdKirbyGordoPush_Anim gets the next
                                         * gordo while it is nonzero */
} RdActGordo;
typedef struct RdActId50 { /* actions 0x50..0x52 (rdKirbyMininadoLoop_Enter / rdKirbyMininadoStart_Enter / rdKirbyMininadoEnd_Enter) */
    u8 spin_right : 1;                  /* 0xA20 0x80: the mininado spins to the right: rdKirbyMininadoStart_Enter's flag (1 from the item get); picks the R
                                         *  motions (RDKIRBYMOTION_MININADOR / _MININADOREND, else the L ones) and
                                         *  Rider_StartMachineSpin's direction (rdKirbyMininadoStart_Anim) (=
                                         *  RdAbilityTornado.spin_right) */
    u8 : 7;
} RdActId50;
typedef union RdActVars {
    RdActFirecracker firecracker;
    RdActId48 id48;
    RdActGordo gordo;
    RdActId50 id50;
    u8 raw[0x10];
} RdActVars;

/* 0x0A38..0x0A97 of RdWork (to 0xA97, rdGetOffFallDeath_Enter's CoursePos at 0xA8C): per-action state; co is the view the common actions share. Members keep the block offset (xNNN). */
typedef struct RdMoveGeton { /* actions 1, 2, 0x1B (boarding: rdBoardEnd_Enter) */
    struct HSD_GObj* machine;           /* 0xA38: the machine GObj got on (rdBoard_Enter, rdSelect_Enter;
                                         * MachineGObj_GetRiderSitPos, Rider_LinkBoardingMachine at rdBoardEnd_Enter) */
    s32 seat_check;                     /* 0xA3C: 0 at rdBoard_Enter; set by the motion's frame signal (frame_signal,
                                         * rdBoard_Anim) or at once by rdSelect_Enter; from then rdBoard_PostColl ends
                                         * the boarding once parts[1] passes the seat */
} RdMoveGeton;
typedef struct RdMoveDamage { /* rdDamageIce_Start group: effect (0xA40) = the effect handle from efRequest; the Damage
                                   * rows (DamageSpin / DamageIce use the effect); their enter Rider_EnterDamageState
                                   * clears xA38 */
    s32 xA38;
    u8 padA3C[0xA40 - 0xA3C];
    u64 effect;                         /* 0xA40: the spin / ice damage effect (efRequest 0x3A9AA / 0x3A9AB:
                                         * rdDamageIce_Start, rdDamageSpin_Start; removed and 0 at the state end)
                                         * */
    s32 sfx_timer;                      /* 0xA48: rdDamageSpin_Anim plays voice 0x2008E + rand(2) when it is 0 and sets 8 */
} RdMoveDamage;
typedef struct RdMoveGetoffDamage { /* rdGetOffDamageIce_Start group: effect (0xA48) = the effect handle from efRequest;
                                   * the users are the GetOffDamageSpin / GetOffDamageIce rows, whose anim
                                   * (rdGetOffDamageSpin_Anim) also tests damage_level (== 3) */
    u8 padA38[0xA41 - 0xA38];
    u8 damage_level; /* RdMoveCo.damage_level */
    u8 padA42[0xA44 - 0xA42];
    s32 damage_timer;                   /* 0xA44: RdMoveCo.damage_timer (cleared by rdGetOffDamageSpin_Anim) */
    u64 effect;                         /* 0xA48: as RdMoveDamage.effect (rdGetOffDamageIce_Start, rdGetOffDamageSpin_Start) */
    s32 sfx_timer;                      /* 0xA50: as RdMoveDamage.sfx_timer (rdGetOffDamageSpin_Anim) */
} RdMoveGetoffDamage;
/* one struct, not two union arms. Its users fall in two families, the riding states (Kirby RUN/ACCEL*, Dedede 33-39, MK
 * 33-38: the bytes flick_right_frames, flick_left_frames, wave_count) plus the getoff-damage states (damage_level,
 * damage_kind, damage_timer), and the walking-Kirby / GetOffDown states (f32 move_stick_x / move_stick_y, Vec3 move_dir
 * / stick_dir / last_stick_dir, ko_timer .. respawn_pos, the flag bits at 0xA40); but single functions use both:
 * rdKirbyGetOffDamage_SetDamage / fn_rdGetOffDamage_ApplyDamage (rdgetoffdamage.c) set damage_level / damage_kind /
 * damage_timer and slerp the walking last_stick_dir, rdGetOffDamage_EnterState reads damage_level and sets the walking
 * flag flying (Rider_SetFlying), and the riding enters store the byte 0xA40 whole (0xFE) where the walking helpers
 * (Rider_IsJumping..Rider_SetAirJump, Rider_SetSwimming, Rider_ClearOnFootFlags) use its bits. */
typedef struct RdMoveCo { /* common actions (wait, swim, star charge/glide, ...) */
    f32 move_stick_x;                   /* 0xA38: nml_stickX past stc_rdCommonParam dzx, rescaled by stick_max_x - dzx,
                                         * clamped with move_stick_y to length 1 (Rider_UpdateMoveStick); the walk /
                                         * swim enter tests compare it with attr stick_dead_zone */
    f32 move_stick_y;                   /* 0xA3C: the same for nml_stickY (dzy / stick_max_y) (Rider_UpdateMoveStick) */
    union {                             /* 0x0A40: a byte (rdKirbyAccelF_Enter sets 0xFE) or flags (the run
                                        *  Rider_IsJumping .. Rider_SetSwimming get/set jumping .. swimming; all cleared
                                        *  by Rider_ClearOnFootFlags from Rider_ActionStateChange) */
        u8 flick_right_frames;          /* the riding states: frames since the stick was flicked right (past
                                         *  rdCommonParam quick_spin_stick within quick_spin_flick_frames frames of
                                         *  stick_frames_right), saturating at 0xFE, which the riding enters store
                                         *  (Rider_UpdateQuickSpinTimers); Rider_CheckQuickSpinInput spins on a flick
                                         *  right within quick_spin_frames of one left, and the other way round */
        struct {
            u8 jumping : 1;             /* 0x80: the db rider info "Cam_Flag" column prints it as "JP" (DbCommon.dat, dbRiderInfoPrintRider); set by the jump /
                                         *  star exit / board-jump enters (Rider_SetJumping), fed to CmCam_SetJumping */
            u8 landing : 1;             /* 0x40: "LG" there; set by the wait / jump squat enters (Rider_SetLanding), fed to CmCam_SetLanding */
            u8 falling : 1;             /* 0x20: set (Rider_SetFalling) only by rdKirbyFall_Enter / rdGetOffDamageFall_Enter; "FL" in Cam_Flag */
            u8 flying : 1;              /* 0x10: "FY" there; set by the air jump, the damage knock-back and the KO (Rider_SetFlying), fed to CmCam_SetAirborne
                                         *  */
            u8 air_jump : 1;            /* 0x08: set only by rdKirbyWkFly_Enter (the air jumps jumps_used counts); while set vel.xz is move_vel (Rider_AirPhys),
                                         *  the air speed cap is attr air_jump_speed (rdKirby_ApplyAirAccel) and the
                                         *  next air jump waits for cmd_vars[3] (rdKirbyWkFly_CheckEnter) */
            u8 swimming : 1;            /* 0x04: set (Rider_SetSwimming) only by rdKirbyWaterWait_Enter / rdKirbySwim_Enter */
            u8 : 2;
        };
    };
    union {
        u8 flick_left_frames;           /* the riding states: flick_right_frames' twin for the left */
        u8 damage_level;                        /* the get-off damage states: how hard the hit was (Rider_GetDamageLevel; 0..2 = the WkDamage1..3 motions, 3 = the DamageFly ones: rdKirbyGetOffDamage_SelectMotion), RdCommonParam.damage_intangible_frames' index; the getoff-damage states' byte (3 tested by rdGetOffDamage_*, rdKirbyGetOffDamage_SelectMotion's table index) */
    };
    union {                             /* 0xA42: */
        u8 wave_count;                  /* the run states: idle-wave countdown from attr wave_loops (rdKirbyRun_Anim / rdDededeRun_Anim) */
        u8 damage_kind;                 /* the damage states: HitDamage.kind at the hit (rdKirbyGetOffDamage_SetDamage / fn_rdGetOffDamage_ApplyDamage; 0 in Rider_LaunchOnKo);
                                         *  rdGetOffDamage_GetFlyMotion indexes rdGetOffDamage_FlyMotionTable by it */
    };
    u8 padA43[0xA44 - 0xA43];
    s32 damage_timer;                   /* 0xA44: the damage state's countdown: Rider_CalcDamageTime of the damage
                                         * amount at the hit (rdgetoffdamage.c, Rider_LaunchOnKo);
                                         * rdGetOffDamage_UpdateTimer counts it down and clears damaged at 0;
                                         * rdGetOffDamage_Anim leaves the state at an animation end after that
                                         * (damage_level 3: at the animation end) */
    u8 padA48[0xA54 - 0xA48];
    Vec3 move_dir;                      /* 0xA54: the wanted move: forward * |last_stick_dir| once
                                         * Rider_TurnTowardStickDir has turned forward toward last_stick_dir (forward
                                         * alone with no input); in the air (rdKirby_AirInput, no air jump) stick_dir
                                         * itself, forward with no input; the walk / air / swim accel functions push
                                         * vel along it */
    Vec3 stick_dir;                     /* 0xA60: the stick as a world vector: camera front (RiderGObj_GetCameraDir)
                                         * flattened * move_stick_y + its side * move_stick_x, each dropped below the
                                         * caller's dead zone (Rider_UpdateStickDir); 0 = no input */
    Vec3 last_stick_dir;                /* 0xA6C: the last nonzero stick_dir (Rider_UpdateStickDir); Rider_TurnTowardStickDir turns forward toward it */
    s32 ko_timer;                       /* 0xA78: the KO countdown: common ko_frames at the KO (Rider_DieOnMachine); in
                                         * Destruction Derby Rider_UpdateKoTimer counts it down while ko and sets
                                         * ko_no_hit_coll below 0; rdDeathReturn_Enter clears it */
    void (*water_enter_cb)(struct RdWork*); /* 0x0A7C: run by Rider_CheckWaterChange when Rider_IsInWater turns on and swimming is clear (set by
                                        *  Rider_SetWaterEnterCb: rdKirbyWaterWait_Start in rdKirbyWait_Enter, rdKirbySwim_EnterAtStart
                                        *  in rdKirbyWalk_Enter, rdKirbySwimDash_Start in rdKirbyDash_Enter) */
    void (*water_exit_cb)(struct RdWork*); /* 0x0A80: run by Rider_CheckWaterChange when Rider_IsInWater turns off and
                                        *  swimming is set (set by Rider_SetWaterExitCb: rdKirbyWait_Enter in
                                        *  rdKirbyWaterWait_Enter, rdKirbyWalk_EnterAtStart in rdKirbySwim_Enter,
                                        *  rdKirbyDash_EnterAtStart in rdKirbySwimDash_Enter); both cleared by
                                        *  Rider_ClearOnFootFlags */
    union { s32 dead_zone; struct { u8 var_stick_move : 1; }; }; /* 0x0A84: the dead zone entered (rdGetOffFallDeath_Enter's arg from Machine_CheckFallDeath's twin in rdmove.c);
                                        *  rdKirbyWkRebirth_Enter respawns at grGetLocalDeadZoneParam(it) when valid
                                        *  (grIsInvalidZone == 0), else at respawn_pos (= VcMoveFallDeath.dead_zone); or
                                        *  a flag in the GetOffDown state: the stick was held at the enter (rdGetOffDownMove_Enter/_Input) */
    s32 fall_timer;                           /* 0x0A88: a countdown (rdGetOffFallDeath_Enter: 120) */
    CoursePos respawn_pos;                     /* 0x0A8C: the respawn course position (course_pos copy) (rdGetOffFallDeath_Enter; grGetRebirthPos(&respawn_pos, ..) in rdKirbyWkRebirth_Enter) */
} RdMoveCo;
/* The QuickSpinTurn rows (Kirby / Dedede / Meta Knight: rdKirbyQuickSpinTurn_Enter, rdDededeQuickSpinTurn_Enter,
 * rdMetaKnightQuickSpinTurn_Enter clear the byte; no reader found in those rows' callbacks). */
typedef struct RdMoveQuickSpinTurn {
    u8 xA38;
} RdMoveQuickSpinTurn;
typedef union RdMoveVars {
    RdMoveGeton geton;
    RdMoveDamage damage;             /* 0x801A0D84: the Damage rows (DamageSpin / DamageIce effect + voice timer; Rider_EnterDamageState enter; RdMoveDamage) */
    RdMoveGetoffDamage getoff_damage;      /* 0x801A4990: the GetOffDamage rows (GetOffDamageSpin / GetOffDamageIce, rdGetOffDamageSpin_Anim; RdMoveGetoffDamage) */
    RdMoveCo co;
    RdMoveQuickSpinTurn quick_spin_turn;
    u8 raw[0x60];
} RdMoveVars;

/* the rider's model descriptor (RdData.model), the same layout as the machine's VcModelDesc: part_num is the
 * RdWork.parts count (the part loops, e.g. Rider_CopySkeletonToParts), damage_ef_part / weapon_part part indices
 * (damage_ef_part: the part whose jobj is the sfx handle, SNDHANDLE; weapon_part: JObj_GetWorldPosition in
 * rdKirbyBombThrow_Throw / rdKirbyGordoPush_Throw), disp_groups the display-group count (Rider_InitDisplayGroups points
 * RdWork 0x40C at it). */
/* RdModelDesc.tex_lists: per texture slot (RdWork.tex_slots[i]) a list of the main model's TObj indices (RdWork.tobjs):
 * RiderKirby_SetFaceTexture / RiderKirby_ApplyModelTexture request frame cur + base on each, Rider_InitTexAnims sets
 * their rate. */
typedef struct RdTexList {
    u16* idx;
    u32 count;
} RdTexList;
typedef struct RdTexLists {
    RdTexList* lists;
    u32 count;                          /* the RdWork.tex_slots slot count */
} RdTexLists;
/* a display-group channel table (PartsVisDesc.channel[ch]; Rider_Show/HideDisplayGroupChannel): one entry per
 * display group, each a list of DObj index sets (RdModelDObjs.list indices) whose DObjs the channel shows or hides. */
typedef struct RdDispSet {
    s32 n;
    u8* idx;
} RdDispSet;
typedef struct RdDispEntry {
    s32 n;
    RdDispSet* sets;
} RdDispEntry;
/* a model's display-group table (RdModelDesc.disp_groups, RdModelBranchDesc.groups, the hat's ModelDesc.groups;
 * RdModelGroups.group_desc points at it): group_num display groups (the RdWork.disp_group[] states
 * Rider_SetDisplayChannelVisible selects by), and per channel (0..2, Rider_SelectDisplayChannel) a table of
 * group_num RdDispEntry or NULL. The type keeps Rider_SetDisplayChannelVisible's name for it (Melee's ftParts_80074B6C
 * reads the same model_num / xC[] pair inline in the Fighter). The machine's table (VcModelDesc 0x0C,
 * VcDispGroups.group_desc) has 6 channels. */
typedef struct PartsVisDesc {
    s32 group_num;
    RdDispEntry* channel[3];
} PartsVisDesc;

typedef struct RdModelDesc {
    struct HSD_Joint* joint;            /* 0x00: the model's root joint desc (Rider_DetachModel walks it with
                                         * lbNextJoint, part_num parts) */
    struct HSD_MatAnimJoint* matanim;   /* 0x04: HSD_JObjAddAnimAll's matanim (Rider_InitTexAnims) */
    u8 part_num;                        /* 0x08: the RdWork.parts count (the part loops' bound, e.g. Rider_CopySkeletonToParts) */
    u8 damage_ef_part;                  /* 0x09: the parts[] index the damage states attach their effect / sound to
                                         * (rdDamageIce_Start, rdDamageSpin_Start, rdDamageSpin_End,
                                         * rdGetOffDamageIce_OnInterrupt .. rdGetOffDamageSpin_End, rdgetoffdamageice.c,
                                         * rdgetoffdownwait.c); no other reader */
    u8 weapon_part;                         /* 0x0A: the parts[] index weapons use: wnAttachToOwner attaches a weapon to its jobj (rider getter), and the bomb / gordo throws start at its world position (rdkirbybombthrow.c, rdkirbygordoget.c, the gordo throw); as damage_ef_part */
    u8 padB[0xC - 0xB];
    PartsVisDesc disp_groups;           /* 0x0C: the display-group table (RdWork.model_groups.group_desc points here) */
    RdTexLists tex_lists;                     /* 0x1C: the texture-anim slots' TObj lists */
    u8 arrow_color[8];                  /* 0x24: per RdWork.color, the index Machine_GetArrowColor takes (8 colours; RiderGObj_GetArrowColor) */
} RdModelDesc;

/* the model block Rider_AttachModelBranches / Rider_AttachModel / Rider_DetachModel take (the Bird
 * hat's: &models[10]->animjoint): joint = its root joint desc (stored in RdWork.joint_desc), branch_mask = the RdData.branches
 * entries whose duplicate branch is inserted (bit i = entry i). Rider_AttachModel walks the matanim tree
 * (lbNextMatAnimJoint) beside the DObj list, points RdModelGroups.group_desc at groups and clears the texanim rates. */
typedef struct RdModelBranchDesc {
    struct HSD_Joint* joint;            /* 0x00 */
    struct HSD_MatAnimJoint* matanim;   /* 0x04: one node per DObj (HSD_DObjAddAnimAll(dobj, node->matanim, 0)) */
    PartsVisDesc groups;                /* 0x08: the display-group table (Rider_AttachModel points RdModelGroups.group_desc here) */
    RdTexLists texanim;                 /* 0x18: rdStopTexAnims' lists */
    u32 branch_mask;                    /* 0x20 */
} RdModelBranchDesc;

/* RdData.branches: a table of part ids (slot, compared with the RdWork.parts index in the model-tree walks); the tree
 * caches skip those parts (Rider_GetBranchBit returns the entry's bit 1 << i), and Rider_AttachModelBranches hands each
 * entry whose bit is set in its request mask to Rider_AttachModelBranch. */
typedef struct RdDataX8Entry {
    u8 slot;                              /* 0x0: the part slot the branch fills (Rider_AttachModelBranch) */
    u8 parent;                              /* 0x1: the part it is attached to */
    u8 var_attach_mode;                              /* 0x2: how (0..3; 0 / 1 put it one level deeper than parent) */
    u8 joint_idx;                              /* 0x3: the joint desc index (0xFF: the first) */
} RdDataX8Entry;
typedef struct RdDataX8 {
    RdDataX8Entry* list;                /* 0x0 */
    s32 count;                          /* 0x4 */
} RdDataX8;

/* RdWork.disp_group[group] (the main model's model_groups display groups): req = the requested state
 * (Rider_RequestDisplayGroup), cur = the state applied (Rider_SetDisplayGroupState stores it and sets disp_group_dirty;
 * Rider_ApplyDirtyDisplayGroups re-applies req where they differ); Rider_InitDisplayGroups starts them at req -1, cur
 * -2. */
typedef struct RdDispGroupState {
    s8 req;
    s8 cur;
} RdDispGroupState;
/* RdWork.tex_slots[slot] (one per RdModelDesc.tex_lists list): req = the requested frame (RiderKirby_SetMaterialColor), base =
 * added to it (RiderKirby_SetMaterialColorAndUpdate), cur = the frame applied (RiderKirby_SetFaceTexture,
 * RiderKirby_ApplyModelTexture re-applies req where they differ); Rider_InitTexAnims starts them at req -1, base 0,
 * cur -2 (cf. RdDispGroupState). */
typedef struct RdTexSlot {
    s8 req;
    s8 base;
    s8 cur;
} RdTexSlot;

/* RdMash (RdWork.mash): game/rdmash.h */

/* RdData.sphere (Rider_AirEnvColl / Rider_SweepEnvSphereFrom hand radius to mpUpdateSweptSphereSegment with RdWork.weight). */
typedef struct RdSphereDesc {
    f32 radius;                         /* 0x0: the rider's env-collision sphere radius (Rider_InitEnvSphere: mpInitSphere's
                                         * radius; also the last argument of the swept-sphere updates); as WnSphereDesc.radius / EmAttr.sphere_radius */
    Vec3 offset;                        /* 0x4: its offset in the rider's frame (the sphere's local_pos); as WnSphereDesc.offset / EmAttr.sphere_offset */
} RdSphereDesc;

/* the rider's data (RdWork.data, stc_rdDataLookup[kind]): model (part indices
 * RdWork.parts[data->model->damage_ef_part], [data->model->weapon_part]), hurt the collision segment table
 * (Rider_InitHurtData), attr (0x1C) the attribute block the per-rider copy puts in RdWork.attr (rdKirby_CopyAttr /
 * rdDedede_CopyAttr / rdMetaKnight_CopyAttr). */
/* RdData.param's block, the kind's 0x44 bytes of defaults that Rider_InitParam / Rider_ReloadParam copy whole over
 * RdWork 0x348..0x38C (model_scale ..). */
typedef struct Params {
    u8 data[0x44];
} Params;

typedef struct RdData {
    Params* param;                         /* the kind's defaults Rider_InitParam / Rider_ReloadParam copy into RdWork (model_scale ..), as VcData.param; 0x00 */
    RdModelDesc* model;                 /* 0x04 */
    RdDataX8* branches;                       /* 0x08: (Rider_AttachModelBranches and the other model-tree walks; may be NULL) */
    struct RdMotionGroup* motion;       /* 0x0C: (Rider_GetMotionDesc) */
    struct HurtTable* hurt;             /* 0x10: the hurt segments (Rider_InitHurtData / Rider_RefreshCollisionSegments), as WnData / GroundYakuData hurt */
    struct RdSphereDesc* sphere;              /* 0x14: (Rider_AirEnvColl / Rider_SweepEnvSphereFrom: radius is the last f32 of mpUpdateSweptSphereSegment) */
    HitTriggerSrc* trigger_sphere;                 /* 0x18: the rider's trigger sphere (Rider_InitHitTrigger) */
    void* attr;                         /* 0x1C: the attribute block the per-rider copy puts in RdWork.attr (RdKirbyAttr /
                                         * RdDededeAttr / RdMetaKnightAttr: rdKirby_CopyAttr / rdDedede_CopyAttr / rdMetaKnight_CopyAttr) */
    struct T_802201E0* weapons;             /* 0x20: the rider's weapon data (wnwork.h); Rider_LoadWeapons passes it to wnRegisterKindData when set */
    struct ModelDesc** models;          /* 0x24: the rider's model table (game/ability.h; models[k] per copy-ability hat) */
} RdData;

/* RdWork.parts (0x2B0): one 0x10-byte record per model part, HSD_ObjAlloc'd; jobj is the part's joint (as Melee's
 * FighterBone). Rider units index it by RdModelDesc's part ids (damage_ef_part, weapon_part) and by RdCollDesc.part.
 * anim_jobj is a second joint of the part (Rider_SetupAnimSkeletonParts / Rider_AttachModelBranch set
 * it). */
typedef struct RdPart {
    HSD_JObj* jobj;
    HSD_JObj* anim_jobj;                /* 0x4: the part's joint in the animation skeleton (RdWork.anim_skeleton;
                                         * Rider_SetupAnimSkeletonParts): applyAnim plays the motion on it
                                         * (lbAnim_AddTracks), Rider_CopySkeletonToParts copies /
                                         * Rider_BlendSkeletonToParts blends its SRT into jobj (Melee
                                         * FighterBone.x4_jobj2, "used for interpolation") */
    union {                             /* 0x8: cleared as one halfword with x9 (Rider_AllocModelLists) */
        s16 x8_s16;
        struct {
            u8 used : 1;                /* 0x80: set once the part's joint is cached (Rider_SetupPart), tested by the copy / blend /
                                         * anim-frame loops */
            u8 is_branch : 1;           /* 0x40: a duplicated branch (Rider_AttachModelBranch) */
            u8 : 1;
            u8 no_blend : 1;            /* 0x10: copy the SRT instead of blending (Rider_BlendSkeletonToParts) */
            u8 no_anim : 1;             /* 0x08: applyAnim gives the joint no figatree track; no setter in C */
            u8 var_dobj_added : 1;      /* 0x04: DObjs of a duplicated branch were hung on the joint (Rider_AttachModelDObjs); Rider_DetachModel takes them off */
            u8 has_dobj : 1;            /* 0x02: the joint has DObjs */
            u8 : 1;
            u8 x9;
        };
    };
    u8 padA[0xC - 0xA];
    union {                             /* 0xC: cleared as one halfword with xD (Rider_AllocModelLists) */
        s16 xC_s16;
        struct {
            u8 depth;                   /* 0xC: the part's joint depth in the model tree (Rider_SetupPart) */
            u8 last_dobj : 7;                  /* 0xD: the RdWork.dobjs.list index of the part's last DObj (Rider_SetupPart) */
            u8 xD_lo : 1;
        };
    };
    u8 padE[0x10 - 0xE];
} RdPart; /* size 0x10 */

/* one collision-sphere description of the attribute block: Rider_ActivateHitSlot (via Rider_ActivateMotionCapsule,
 * rdDedede_ActivateMotionCapsule, rdMetaKnight_ActivateMotionCapsule) builds the rider collision from it; part indexes
 * RdWork.parts (its jobj is the sphere's bone). */
typedef struct RdCollDesc {
    f32 scale; /* -> the capsule desc's scale (Rider_ActivateHitSlot) */
    Vec3 offset;
    s32 part;
} RdCollDesc; /* size 0x14 */

/* Kirby: 0x324 bytes, rdKirby_CopyAttr copies it from the rider data (RdData.attr). Field types from the rider units' reads. */
typedef struct RdKirbyAttr {
    RdCollDesc push_coll;               /* 0x0: the charge (push) capsule: Rider_ActivateMotionCapsule sets the motion
                                         * capsule from it at the push start (pushStart, rdKirbyReadyPushStart_Enter) */
    RdCollDesc inhale_coll;             /* 0x14: the inhale capsule (rdKirbyDrawStart_Enter; the CPU reads it too, Rider_CPUFindInhaleEnemies) */
    s32 inhale_frames;                  /* 0x28: the inhale's length with nothing caught: Rider_ClearInhaled resets
                                         * draw.timer[] to it, Rider_TickInhaled counts timer[0] down and ends
                                         * the inhale (rdKirbyDrawEnd_Enter) at 0 (the draw.timer reset value) */
    s32 inhale_pull_frames;             /* 0x2C: frames an inhaled object takes to reach the mouth (Rider_AddInhaled:
                                         * its draw.timer; Rider_TickInhaled pulls it 1 / timer of the way per
                                         * frame and swallows it at 0) */
    f32 inhale_turn_rate;               /* 0x30: degrees per frame parts[49] turns toward the inhaled objects (rdKirbyDraw_TurnToInhaled, rdKirbyDraw_PostColl) */
    f32 hold_return_rate;               /* 0x34: degrees per frame parts[49] turns back to straight while holding (rdKirbyHold_PostColl) */
    s32 push_end_spring_delay;          /* 0x38: RdWork.spring_input_delay at the end of a charge release
                                         * (rdKirbyPushEnd_Anim, rdKirbyCrackerPushEnd_Anim); = Dedede / Meta Knight
                                         * attr push_end_spring_delay */
    s32 tornado_spin_frames;            /* 0x3C: the machine's spin length when the Tornado spin starts
                                         * (rdKirbyTornadoSpinStart_Anim: Rider_StartMachineSpin -> vcStartSpin's
                                         * val = VcWork.spin.frames) */
    s32 spin_invincible_frames;         /* 0x40: Rider_GiveInvincibility frames of the spin turns
                                         * (rdKirbySpinTurn_Enter, rdKirbyQuickSpinTurn_Enter,
                                         * rdKirbyTornadoSpin_Enter); = Dedede / Meta Knight attr
                                         * spin_invincible_frames */
    s32 wave_loops;                     /* 0x44: run-anim loops between two idle-wave rolls (rdKirbyRun_Anim counts mv.co.wave_count down from it) */
    s32 wave_chance;                    /* 0x48: the wave (rdKirbyRun2_Enter) starts on HSD_Randi(it) == 0 with no input and no ability motions (rdKirbyRun2_CheckEnter) */
    s32 getoff_hold_frames;             /* 0x4C: frames the stick must stay fully down on a stopped machine before Kirby
                                         * gets off (Rider_CheckGetOffInput counts kv.kirby.getoff_timer down from
                                         * it; reset at spawn / dismount) */
    s32 star_bump_frames;               /* 0x50: frames Kirby, airborne with every jump used, can keep bumping off one
                                         * star before no_bump lets him fall through (RdWork.star_bump_timer:
                                         * Rider_CheckMachineBump, Rider_ResetJumps) */
    f32 getoff_speed_max;               /* 0x54: the machine pos delta must stay below it for the get-off hold (Rider_CheckGetOffInput) */
    f32 friction;                       /* 0x58: speed lost per frame with no stick input: Rider_ApplyFriction (vel;
                                         * rdKirby_TurnGroundVel / rdKirby_TurnSwimVel) and
                                         * Rider_ApplyMoveFriction (move_vel in an air jump, rdKirby_TurnAirVel) */
    f32 brake_friction;                 /* 0x5C: rdKirbyRunBrake_Phys: Rider_ApplyFriction while braking (friction's role in the brake state) */
    f32 turn_friction;                  /* 0x60: rdKirbyRunTurn_Phys: Rider_ApplyFriction while turning around */
    f32 vel_turn_rate;                  /* 0x64: degrees per frame vel turns toward move_dir (rdKirby_TurnGroundVel
                                         * ground, rdKirby_TurnSwimVel swim, rdKirby_TurnAirVel air jump move_vel)
                                         * */
    f32 vel_turn_scale_top;             /* 0x68: vel_turn_rate multiplier at the speed cap (lerp 1 .. it by speed / the vel max) */
    f32 remount_dist;                   /* 0x6C: Kirby must walk this far from dismount_pos before he may get on a
                                         * machine again (Rider_UpdateAwayFromDismount sets away_from_dismount) */
    f32 getoff_jump_angle;                   /* 0x70: rdKirbyGetOff launch: the jump-off vel is forward * getoff_jump_speed turned by -it degrees about up x forward */
    f32 getoff_jump_speed;                   /* 0x74: ... the jump-off speed (as fire_shot_speed) */
    f32 getoff_flash_scale;                  /* 0x78: ... the EfKind_P_2_Flash effect's scale (efRequest 0xD0 scale argument) */
    s32 wait_alt_chance;                /* 0x7C: rdKirbyWait_Enter: motion 0x1E9 when HSD_Randi(it) == 0, else 0x1E8 */
    f32 wait_turn_scale_back;           /* 0x80: rdKirbyWait_Input: the turn_rate scale when last_stick_dir points straight back (angle pi) */
    f32 wait_turn_scale_front;          /* 0x84: ... and when it points along forward (lerped by the angle / pi) */
    f32 stick_dead_zone;                /* 0x88: the move_stick dead zone of the on-foot states (Rider_UpdateStickDir;
                                         * the walk enter tests rdKirbyDash_CheckWalk / rdKirby_CheckWalkOrSwim)
                                         * */
    f32 walk_accel;                     /* 0x8C: ground accel along move_dir (rdKirby_WalkPhys: wait / land / walk phys) */
    f32 walk_accel_falloff;             /* 0x90: the accel scale per axis while vel is below the target: * (1 - vel / target) * it */
    f32 walk_speed;                     /* 0x94: the ground target speed: move_dir * it, also the new ground_vel_max; the walk tiers are fractions of it */
    f32 walk_mid_ratio;                 /* 0x98: Rider_GetWalkTier: speed >= walk_speed * it is walk tier 1 */
    f32 walk_fast_ratio;                /* 0x9C: Rider_GetWalkTier: speed >= walk_speed * it is walk tier 2 */
    f32 walk_slow_anim_speed;           /* 0xA0: rdKirbyWalk_Anim: the anim rate in walk tier 0 is speed / it */
    f32 walk_mid_anim_speed;            /* 0xA4: ... tier 1 */
    f32 walk_fast_anim_speed;           /* 0xA8: ... tier 2 (and while turning) */
    f32 turn_rate;                      /* 0xAC: degrees per frame forward turns toward last_stick_dir (Rider_TurnTowardStickDir via rdKirby_TurnTowardStickDir / rdKirby_TurnTowardStickDirFull) */
    s32 lean_min_frames;                /* 0xB0: a lean (lean 1 / 2) in walk tier 2 lasts at least this long (lean_timer countdown) */
    f32 lean_angle;                     /* 0xB4: last_stick_dir more than this many degrees off move_dir leans the walk
                                         * anim left / right (rdKirbyDash_CheckWalk turnKind, the dash classify) */
    f32 turn_back_angle;                /* 0xB8: at or past this many degrees the walk / dash turns around (rdKirbyRunTurn_Enter; rdKirbyRunTurn_CheckEnter) */
    f32 slope_accel;                    /* 0xBC: accel along forward (on the ground plane) per unit of forward . gravity (rdKirby_ApplySlopeAccel, the walk phys) */
    f32 dash_stick;                     /* 0xC0: a stick axis past it ... */
    u8 dash_flick_frames;               /* 0xC4: ... within this many frames of leaving the neutral zone
                                         * (RdWork.stick_frames_*) starts a dash (rdKirbyDash_CheckEnter) */
    u8 padC5[0xC8 - 0xC5];
    f32 dash_anim_rate;                 /* 0xC8: rdKirbyDash_Enter: the dash start motion's rate */
    s32 dash_min_frames;                /* 0xCC: frames the dash runs before rdKirbyWalk_CheckEnter may drop it (dash_timer countdown, rdKirbyDash_Input) */
    f32 brake_stop_speed;               /* 0xD0: rdKirbyRunBrake_Anim: at the anim end Kirby stands (rdKirbyWait_Enter) once speed is below it */
    f32 air_accel;                      /* 0xD4: air accel along move_dir (rdKirby_ApplyAirAccel: fall / jump phys) */
    f32 air_accel_falloff;              /* 0xD8: as walk_accel_falloff, against move_vel */
    f32 air_speed;                      /* 0xDC: the air target speed (move_dir * it, the new move_vel_max) */
    f32 full_jump_vel;                  /* 0xE0: vel.y of a jump with A still held at take-off (rdKirbyJump_Enter, full_jump set) */
    f32 short_hop_vel;                  /* 0xE4: vel.y when A was let go during the squat (full_jump clear) */
    s32 jump_effect_delay;              /* 0xE8: frames after the jump take-off before the effect 0x27C2
                                         * (rdKirbyJump_Enter puts it in action_timer, rdKirbyJump_Anim counts down) */
    u8 max_jumps;                       /* 0xEC: rdKirbyWkFly_CheckEnter: jumps_used < max_jumps */
    u8 padED[0xF0 - 0xED];
    f32 air_jump_speed;                 /* 0xF0: rdKirbyWkFly_Enter clamps the horizontal vel to it; the air target speed while air_jump (rdKirby_ApplyAirAccel) */
    u8 padF4[0xF8 - 0xF4];
    f32 jump_vel[5];                    /* 0xF8: vel.y of each jump (rdKirbyWkFly_Enter indexes it by RdWork.jumps_used) */
    s32 land_jump_delay;                /* 0x10C: frames from an A press in the landing to the jump (rdKirbyWkLanding_Input counts land_jump_timer down) */
    f32 land_speed_scale;               /* 0x110: rdKirbyWkLanding_Enter: the horizontal vel kept on landing (projected on the ground, * it) */
    f32 swim_turn_scale_back;           /* 0x114: rdKirbyWaterWait_Input: as wait_turn_scale_back */
    f32 swim_turn_scale_front;          /* 0x118: as wait_turn_scale_front */
    s32 swim_ripple_interval;           /* 0x11C: frames between the swim ripple effects (Rider_RequestWaterRippleEffect; RdWork.swim_ripple_timer) */
    f32 swim_stick_dead_zone;           /* 0x120: the stick dead zone while swimming (rdKirbyWaterWait_Input, rdKirbySwim_Input) */
    f32 swim_accel;                     /* 0x124: swim accel along move_dir (rdKirby_SwimPhys) */
    f32 swim_accel_falloff;             /* 0x128: as walk_accel_falloff */
    f32 swim_speed;                     /* 0x12C: the swim target speed (move_dir * it, the new ground_vel_max) */
    f32 swim_enter_ratio;               /* 0x130: rdKirbySwim_CheckEnter: the swim starts once |vel| >= it * swim_speed */
    f32 swim_anim_speed;                /* 0x134: rdKirbySwim_Anim: the anim rate is |vel| / it (as walk_slow_anim_speed) */
    u8 pad138[0x13C - 0x138];
    f32 swim_sfx_frame;                 /* 0x13C: the swim anim frame that plays the stroke sound 0xD (rdKirbySwim_PlaySfx, rdKirbyWaterWait_Anim) */
    f32 swim_dash_stick;                /* 0x140: as dash_stick for the swim dash (rdKirbySwimDash_Input) */
    u8 pad144[0x148 - 0x144];
    f32 swim_dash_anim_rate;            /* 0x148: as dash_anim_rate (rdKirbySwimDash_Enter) */
    f32 geton_turn_rate;                /* 0x14C: degrees per frame forward / up turn toward the seat axes while getting
                                         * on a star (rdKirbyGetOn_PostColl) */
    f32 damage_level_frames[3];         /* 0x150: Rider_GetDamageLevel: a get-off damage time below [0] gives damage_level 0 (the WkDamage1 motions), below
                                         *  [1] level 1, below [2] level 2, else 3 (the DamageFly ones), as
                                         *  VcCommonParam.damage_level_frames */
    s32 rebirth_frames;                 /* 0x15C: the on-foot rebirth (rdKirbyWkRebirth_Enter, state 0x81) waits this long in action_timer before rdKirbyFall_Start (rdKirbyWkRebirth_Anim) */
    f32 ability_charge_scale;                           /* 0x160: the copy-ability charge scale (Rider_SetCopyTimer, while can_get_off) */
    f32 copy_damage_scale;              /* 0x164: the copy timer drain per machine damage: rdKirby_ReduceCopyTimerByDamage takes MachineGObj_GetDamageTaken * it off kv.kirby.copy_timer */
    s32 wheel_time;                     /* 0x168: the copy wheel's spin frames (rdKirbyCopyShuffle_Init) */
    s32 wheel_step_time;                /* 0x16C: frames per wheel slot */
    s32 wheel_sfx_steps;                /* 0x170: wheel slots per tick sound */
    s32 fire_copy_time;                 /* 0x174: Fire: the copy timer's start (rdKirbyCopyFire_Init: Rider_SetCopyTimer), as plasma_copy_time */
    f32 fire_boost_fuel;                /* 0x178: Fire: RdAbilityFire.boost_fuel at pickup */
    f32 fire_trail_spacing;             /* 0x17C: Fire: the distance between two trail flames (rdKirbyCopyFire_UpdateTrail) */
    f32 fire_boost_cost;                /* 0x180: Fire: boost_fuel spent per frame while the machine boosts (rdKirbyCopyFire_Tick) */
    f32 fire_charge_scale_max;               /* 0x184: Fire: the helper weapon's (wn kind 3, RdWork.ability_gobj) scale at full machine charge: lerp(1, it, MachineGObj_GetCharge) */
    f32 fire_shot_scale;                /* 0x188: Fire: the fireball's scale (Rider_CreateFireBullet) */
    f32 fire_shot_angle;                /* 0x18C: Fire: the fireball's launch pitch, degrees up (Rider_CreateFireBullet) */
    f32 fire_shot_speed;                /* 0x190: Fire: the fireball's speed (Rider_CreateFireBullet; the machine pos delta is added) */
    f32 fire_shot_fuel;                 /* 0x194: Fire: RdAbilityFire.shot_fuel at pickup */
    f32 fire_shot_cost;                 /* 0x198: Fire: shot_fuel spent per unit of shot_power (release) */
    f32 fire_power_min;                 /* 0x19C: Fire: shot_power with no charge */
    f32 fire_power_max;                 /* 0x1A0: Fire: shot_power at full charge */
    s32 fire_charge_frames;             /* 0x1A4: Fire: frames to full charge */
    s32 fire_shot_max;                  /* 0x1A8: Fire: fireballs out at once (RdAbilityFire.shot_max) */
    s32 fire_shot_cooldown;             /* 0x1AC: Fire: RdAbilityFire.shot_cooldown after a shot (rdKirbyCopyFire_Trigger) */
    s32 wheel_copy_time;                /* 0x1B0: Wheel: the copy timer's start (rdKirbyCopyWheel_Init) */
    s32 sword_copy_time;                /* 0x1B4: Sword: the copy timer's start (rdKirbyCopySword_Init) */
    s32 sword_cooldown;                 /* 0x1B8: RdAbilitySword.swing_cooldown after a swing (rdKirbyCopySword_ResetAttack, rdKirbySwordAttack1End_Anim, rdKirbySwordAttack2End_Anim, rdKirbySwordAttack3End_Anim) */
    RdCollDesc sword_coll;              /* 0x1BC: Sword: the held sword's capsule, set again after each swing
                                         * (rdKirbyCopySword_ResetAttack, rdKirbySwordAttack1End_Anim,
                                         * rdKirbySwordAttack2End_Anim, rdKirbySwordAttack3End_Enter,
                                         * rdKirbySwordAttack3End_Anim) */
    RdCollDesc sword_swing_coll;        /* 0x1D0: Sword: the swing capsule (the swing states 0x55 / 0x57: rdKirbySwordAttack1End_Enter, rdKirbySwordAttack2End_Enter) */
    s32 bomb_charge_max;                /* 0x1E4: Bomb: ability.bomb.charge stops here; Rider_GetBombChargeRatio returns charge / bomb_charge_max */
    f32 bomb_dist_min;                  /* 0x1E8: Bomb throw distance at no charge (rdKirbyBombThrow_Throw lerps by Rider_GetBombChargeRatio) */
    f32 bomb_dist_max;                  /* 0x1EC: ... at full charge */
    f32 bomb_aim_dist;                  /* 0x1F0: the throw target moves onto the range spline when it lies within this (rdKirbyBombThrow_Throw) */
    f32 bomb_aim_angle;                 /* 0x1F4: ... and within this angle (degrees) of the throw direction */
    f32 bomb_angle;                     /* 0x1F8: the throw's launch angle (degrees) */
    s32 plasma_copy_time;               /* 0x1FC: the Plasma copy timer's start (Rider_SetCopyTimer(p, t): copy_timer = t * scale) */
    s32 var_plasma_charge_max;
    s32 var_plasma_release_time;       /* 0x204: -> RdAbilityPlasma.var_release_time (fn_rdKirbyCopyPlasma_ClearCharge) */
    s32 plasma_sparks;                           /* 0x208: the Plasma charge sparks spawned per frame at full charge (scaled by the charge ratio) */
    s32 plasma_elec_chance_empty;            /* 0x20C: Plasma: the charge effect plays SFX_cp_plasma_elec_eff1 / 2 on HSD_Randi(n) == 0, n lerped from it (no charge) ... */
    s32 plasma_elec_chance_full;             /* 0x210: ... to it (full charge level) */
    s32 plasma_shot1_shots;                  /* 0x214: Plasma shot1 (level 0, bullet kind 5, SFX_cp_plasma_shot1): RdAbilityPlasma.shots_left */
    s32 plasma_shot1_anim_frames;            /* 0x218: ... the shoot anim is rated to last it frames per bullet (rdKirbyPlasmaShoot_Enter / _Anim) */
    s32 plasma_shot1_fire_frames;            /* 0x21C: ... RdAbilityPlasma.fire_timer */
    Vec3 plasma_shot1_offset;           /* 0x220: Plasma shot1: the muzzle offset (RdAbilityPlasma.shot_offset). The shot blocks run
                                         * per shot kind (levels 0..4 = bullet kinds 5 / 6 / 7 / 9 / 10, sounds SFX_cp_plasma_shot1..5):
                                         * shots, anim frames, fire frames, offset, cost, and the mash inputs that charge up to the kind */
    s32 plasma_shot1_cost;                   /* 0x22C: ... taken off kv.kirby.copy_timer after the last bullet */
    s32 plasma_shot2_shots;                  /* 0x230: Plasma shot2 (level 1, kind 6, SFX_cp_plasma_shot2): as plasma_shot1_shots */
    s32 plasma_shot2_anim_frames;            /* 0x234: ... as plasma_shot1_anim_frames */
    f32 plasma_shot2_spread;                 /* 0x238: ... each bullet turns a random 0..it degrees about up, alternating sides (shot_side) */
    s32 plasma_shot2_fire_frames;            /* 0x23C: ... as plasma_shot1_fire_frames */
    Vec3 plasma_shot2_offset;
    s32 plasma_shot2_cost;                   /* 0x24C: ... as plasma_shot1_cost */
    f32 plasma_shot2_charge_mashes;          /* 0x250: ... the mash inputs from level 0 to level 1 (rdKirbyCopyPlasma_Input: Rider_UpdateMash(p, 1 / it)) */
    f32 plasma_shot3_side_angle;             /* 0x254: Plasma shot3 (level 2, kind 7 + two kind 8, SFX_cp_plasma_shot3): the side bullets turn +-it degrees about up */
    Vec3 plasma_shot3_offset;
    s32 plasma_shot3_cost;                   /* 0x264: ... as plasma_shot1_cost */
    f32 plasma_shot3_charge_mashes;          /* 0x268: ... the mash inputs from level 1 to level 2 */
    Vec3 plasma_shot4_offset;
    s32 plasma_shot4_cost;                   /* 0x278: Plasma shot4 (level 3, kind 9, SFX_cp_plasma_shot4): as plasma_shot1_cost */
    f32 plasma_shot4_charge_mashes;          /* 0x27C: ... the mash inputs from level 2 to level 3 */
    Vec3 plasma_shot5_offset;
    s32 plasma_shot5_cost;                   /* 0x28C: Plasma shot5 (level 4, kind 10, SFX_cp_plasma_shot5): as plasma_shot1_cost */
    f32 plasma_shot5_charge_mashes;          /* 0x290: ... the mash inputs from level 3 to level 4 */
    s32 needle_copy_time;               /* 0x294: Spike (needle): the copy timer's start (rdKirbyCopyNeedle_Init) */
    u8 pad298[0x2B0 - 0x298];
    f32 mic_effect_scale;               /* 0x2B0: Mic: RdAbilityMic.effect_scale at the shout (rdKirbyCpMikeLoop_Enter) */
    f32 mic_hit_scale;                  /* 0x2B4: Mic: the shout scales its active hit slots' init.scale by it while cmd_vars[0] is set (rdKirbyCopyMike_ScaleHitColl) */
    f32 mic_emitter_range;                   /* 0x2B8: Mic: the range of RdAbilityMic.emitter, placed at the rider each frame (rdKirbyCpMikeLoop_PostColl: lbaudio_SetEmitterPosition) */
    s32 freeze_copy_time;               /* 0x2BC: Ice (freeze): the copy timer's start (rdKirbyCopyFreeze_Init) */
    u8 pad2C0[0x2C4 - 0x2C0];
    s32 tornado_copy_time;              /* 0x2C4: Tornado: the copy timer's start (rdKirbyTornadoGet_Enter) */
    u8 pad2C8[0x2D8 - 0x2C8];
    s32 wing_copy_time;                 /* 0x2D8: Wing: the copy timer's start (rdKirbyWingGet_Enter) */
    f32 wing_flap_turn_max;                  /* 0x2DC: Wing: the flap sound SFX_cp_wing_wing1 and the wing fall effect play only while |RdWork.turn_blend| is below it (rdKirbyRun_Anim, rdKirbyFly_Anim) */
    f32 wing_stick_y;                   /* 0x2E0: Wing: stick y beyond -it / +it enters the states whose rows play anims
                                         * 81 / 82 (from run / fly) (rdKirbyWingPitchUp_CheckEnter /
                                         * rdKirbyWingPitchDown_CheckEnter; they return while it stays there); = Meta
                                         * Knight attr wing_stick_y */
    f32 push_anim_scale;                /* 0x2E4: Wing push: the anim rate is |pos_delta| * it, capped at 1 (rdPush_Anim
                                         * from rdKirbyPush_Anim); = Meta Knight attr push_anim_scale */
    f32 cracker_cycle;                  /* 0x2E8: Firecracker: frames per shot cycle (RdActFirecracker.timer wraps here) */
    f32 cracker_fire_frame;             /* 0x2EC: ... the cycle frame that fires the shot (rdKirbyCracker_UpdateFire) */
    s32 cracker_shots;                  /* 0x2F0: ... the shots per pickup (rdKirbyCrackerGet_Enter) */
    f32 cracker_angle;                  /* 0x2F4: Firecracker: the shot's launch pitch, degrees up (Rider_CreateCracker) */
    f32 cracker_speed;                  /* 0x2F8: Firecracker: the shot's speed (Rider_CreateCracker) */
    Vec3 cracker_muzzle;                /* 0x2FC: ... the shot's spawn offset from model2 joint 3 (JObj_GetWorldPosition) */
    f32 timebomb_throw_angle;                /* 0x308: Time bomb: degrees the throw is pitched from the machine forward (as gordo_throw_angle; Rider_ThrowTimeBomb) */
    f32 timebomb_throw_speed;                /* 0x30C: ... the throw speed (the machine pos delta on the ground plane is added) */
    f32 gordo_throw_angle;              /* 0x310: rdKirbyGordoPush_Throw: degrees the throw is pitched up from the machine forward */
    f32 gordo_throw_speed;              /* 0x314: rdKirbyGordoPush_Throw: the throw speed (then the machine pos delta is added; Rider_ThrowGordo) */
    s32 gordo_throws;                   /* 0x318: the gordos per power-up (RdActGordo.throws_left, rdKirbyGordoGet_Start) */
    s32 mininado_spin_frames;           /* 0x31C: the machine's spin length when the Mininado starts
                                         * (rdKirbyMininadoStart_Anim: Rider_StartMachineSpin -> vcStartSpin's val
                                         * = VcWork.spin.frames) */
    s32 mininado_invincible_frames;     /* 0x320: Rider_GiveInvincibility frames of the Mininado loop (rdKirbyMininadoLoop_Enter) */
} RdKirbyAttr; /* size 0x324 */

/* King Dedede: 0x48 bytes, rdDedede_CopyAttr copies it. Field types from the rider units' reads. */
typedef struct RdDededeAttr {
    s32 push_end_spring_delay;          /* 0x0: as RdKirbyAttr.push_end_spring_delay (rdDededePushEnd_Anim) */
    u8 pad4[0x8 - 0x4];
    s32 spin_invincible_frames;         /* 0x8: = RdKirbyAttr.spin_invincible_frames */
    s32 wave_loops;                     /* 0xC: as RdKirbyAttr.wave_loops (rdDededeRun_Anim) */
    s32 wave_chance;                    /* 0x10: as RdKirbyAttr.wave_chance (rdDededeRun2_CheckEnter) */
    f32 var_low_hp_ratio;
    f32 var_lower_hp_ratio;
    s32 swing_cooldown;                 /* 0x1C: RdDededeVars.swing_cooldown after a swing (rdDedede_ResetAttack(p, 1), rdDededeHammerAttack1End_Anim) */
    RdCollDesc hammer_coll;                         /* 0x20: the held hammer's capsule, set again when the swing resets (the swing reset with swing_cooldown); as RdKirbyAttr.sword_coll */
    RdCollDesc hammer_swing_coll;                   /* 0x34: the swing capsule (rdDededeHammerAttack1End_Enter); as RdKirbyAttr.sword_swing_coll */
} RdDededeAttr; /* size 0x48 */

/* Meta Knight: 0x44 bytes, rdMetaKnight_CopyAttr copies it. Field types from the rider units' reads. */
typedef struct RdMetaKnightAttr {
    s32 push_end_spring_delay;          /* 0x0: as RdKirbyAttr.push_end_spring_delay (rdMetaKnightPushEnd_Anim) */
    u8 pad4[0x8 - 0x4];
    s32 spin_invincible_frames;         /* 0x8: as RdKirbyAttr.spin_invincible_frames (rdMetaKnightSpinTurn_Enter) */
    f32 wing_flap_turn_max;                  /* 0xC: the run / fly anims play the wing flap SFX_cp_wing_wing1 only while |RdWork.turn_blend| is below it; as RdKirbyAttr.wing_flap_turn_max */
    f32 wing_stick_y;                   /* 0x10: as RdKirbyAttr.wing_stick_y (rdMetaKnightPitchUp_CheckEnter / rdMetaKnightPitchDown_CheckEnter) */
    f32 push_anim_scale;                /* 0x14: as RdKirbyAttr.push_anim_scale (rdMetaKnightPush_Anim) */
    s32 swing_cooldown;                 /* 0x18: RdMetaKnightVars.swing_cooldown after a swing (rdMetaKnight_ResetAttack, rdMetaKnightSwordAttack1End_Anim, rdMetaKnightSwordAttack2End_Anim) */
    RdCollDesc sword_coll;                          /* 0x1C: the held sword's capsule, set again when the swing resets (the swing reset with swing_cooldown); as RdKirbyAttr.sword_coll */
    RdCollDesc sword_swing_coll;                    /* 0x30: the swing capsule (rdMetaKnightSwordAttack1End_Enter); as RdKirbyAttr.sword_swing_coll */
} RdMetaKnightAttr; /* size 0x44 */

/* RdWork.attr (0x38C): the rider's attribute block, HSD_ObjAlloc'd by Rider_AllocAttr and filled from the rider data
 * by the per-rider copy (as Melee's Fighter.dat_attrs); which member is live follows from the rider. */
typedef union RdAttrPtr {
    void* data;
    RdKirbyAttr* kirby;
    RdDededeAttr* dedede;
    RdMetaKnightAttr* metaknight;
} RdAttrPtr;

/* rider callbacks; every one is called with the rider's own work (Rider_Cam: p->cb.cam(p), rdDedede_AnimThink:
 * p->kv.dedede.cb_tick(p)); the damage hooks (0x7E4/0x7E8) take a second argument (Rider_RunDamageCallbacks). */
struct RdWork;
struct CpWork; /* game/cpwork.h */
struct HitObject; /* game/hitcoll.h */
typedef void (*RdWorkFn)(struct RdWork*);
struct HitDamage; /* game/hitcoll.h */
struct HitDealt; /* game/hitcoll.h */
/* the damage hooks (state_on_damage / ability_on_damage, run by Rider_RunDamageCallbacks): the hit taken
 * (HitObject.damage; Rider_StartMachineDamage passes NULL) */
typedef void (*RdDamageFn)(struct RdWork* p, struct HitDamage* damage);

/* RdWork 0x7B4: the current action state's callbacks, copied from the state table row by
 * Rider_ActionStateChange (rdstate.h); the names follow the rdXxx_Anim/_Input/_Phys/_Coll units. */
typedef struct RdStateCallbacks {
    RdWorkFn anim;                      /* 0x07B4 */
    RdWorkFn input;                     /* 0x07B8 */
    RdWorkFn phys;                      /* 0x07BC */
    RdWorkFn coll;                      /* 0x07C0 */
    RdWorkFn postcoll;                  /* 0x07C4 */
    RdWorkFn cam;                       /* 0x07C8: Rider_Cam */
} RdStateCallbacks;

/* Kirby's copy-ability hat model at RdWork 0x08FC (rdKirbyCopy<X>_GiveHat, rdKirbyCopy<X>_LoadHat,
 * ability_removeModel): jobj = HSD_JObjLoadJoint(models[k]->joint); dobjs is the block Rider_ListHatDObjs fills with
 * the hat's DObj list (list from HSD_ObjAlloc(rdDObjListPool), freed with the jobj by Rider_RemoveHat); tobjs is
 * the next block Rider_AttachModel takes; groups is the display-group block rdInitModelGroups(&model->groups,
 * groups, &dobjs) sets (group_desc = the value, three channel bytes). */
/* a loaded model's DObj list block and display-group block; the hat (0x900 / 0x910) and the second model at 0x77C
 * (model2_dobjs / model2_groups, Rider_LoadSecondModel: the same HSD_ObjAlloc(rdDObjListPool) list,
 * Rider_ListSecondaryModelDObjs fills it as Rider_ListHatDObjs does the hat's) */
typedef struct RdModelDObjs {
    s32 count; /* the entries of list */
    struct HSD_DObj** list;
} RdModelDObjs;
/* a loaded model's TObj list block (the hat's at 0x908, Rider_AttachModel's third argument; the main model's pair
 * is RdWork.tobjs): list[RdTexList.idx[j]] is the TObj rdStopTexAnims stops. */
typedef struct RdModelTObjs {
    s32 x0;
    struct HSD_TObj** list;
} RdModelTObjs;
typedef struct RdModelGroups {
    PartsVisDesc* group_desc;           /* -> the model desc's display-group table (RdModelDesc.disp_groups, RdModelBranchDesc.groups;
                                         *  rdInitModelGroups) */
    u8 channel_shown[3];                /* 0x04: set while channel ch is shown (rdInitModelGroups /
                                         * rdParts_InitGroups set it, rdParts_HideChannel /
                                         * Rider_HideDisplayGroupChannel clear it) */
} RdModelGroups;
/* the main model uses the same pair at RdWork 0x2B4 (DObjs) / 0x40C (groups); the machine's VcWork 0x304 / 0x678 has 6
 * channels (vcwork.h VcDispGroups). */
typedef struct RdKirbyHat {
    HSD_JObj* jobj;                     /* 0x08FC */
    RdModelDObjs dobjs;                 /* 0x0900 */
    RdModelTObjs tobjs;                 /* 0x0908 */
    RdModelGroups groups;               /* 0x0910 */
} RdKirbyHat;

/* RdWork 0x08F0..0x099B is per rider kind: the DOL census of displacements 0x8F0..0x99B finds them only in the Kirby
 * (0x801A5C20..0x801BDA33), Dedede (..0x801C161F) and MetaKnight (..0x801C4F97) rider units, each with its own layout
 * (as Melee's Fighter.fv). */
typedef struct RdKirbyVars {
    struct HSD_GObj* inhaled[3];        /* 0x08F0: the inhaled objects (inhaled_count of them; Rider_AddInhaled appends, rdKirbyDraw_OnInterrupt
                                         * releases each with Enemy_DestroyInhaled(obj, 5), Rider_CalcInhaledOffset reads Enemy_GetCenter(obj)) */
    RdKirbyHat hat;                     /* 0x08FC: the copy-ability hat model */
    s32 inhaled_count;                  /* 0x0918: the inhaled object count */
    s32 copy_timer;                     /* 0x091C: the copy ability expires at 0 (rdKirbyCopyTornado_Tick) [karchipelago docs copy-ability-system; hoshi copy_timer] */
    s32 copy_warn_time;                 /* 0x0920: Rider_SetCopyTimer sets it to copy_timer / 4; once copy_timer drops
                                         * below it Rider_TickCopyTimer plays colour anim 0x2B (the running-out flash)
                                         * and clears it */
    s32 var_inhaled_ability_count;      /* 0x0924: the number of inhaled objects that have a copy ability (set at the
                                         * end of the inhale); at 1, or when no copy shuffle may start,
                                         * rdKirbySwallow_Anim gives hold.ability, else it starts the shuffle */
    s32 getoff_timer;                   /* 0x0928: Rider_CheckGetOffInput counts it down while the machine is stopped
                                         * and the stick is fully down (race_started); Kirby gets off at 0; any other
                                         * frame resets it to attr getoff_hold_frames (0 when can_get_off is clear:
                                         * fn_rdKirby_LoadModel) */
    RdWorkFn cb_ability_tick;           /* 0x092C: the copy ability's per-frame hook (rdKirbyCopy<X>_Tick) [karchipelago docs copy-ability-system] */
    RdWorkFn cb_ability_input;          /* 0x0930: the copy ability's input hook, run by the kind's input hook
                                         * (rdKirby_Input = RdKindDesc.input): the roulette's A press
                                         * (rdKirbyCopyShuffle_Input), Fire's charge on A (rdKirbyCopyFire_Input),
                                         * Plasma's mash (rdKirbyCopyPlasma_Input); cleared with cb_ability_tick when
                                         * the ability ends */
    RdWorkFn cb_ability_trigger;        /* 0x0934: the copy ability's proc-7 hook, run by Kirby's RdKindDesc.trigger_cb
                                         * rdKirby_Trigger: Spike rdKirbyCopyNeedle_Trigger, Freeze
                                         * rdKirbyCopyFreeze_Trigger, rdKirbyCopySword_Trigger,
                                         * rdKirbyCopyPlasma_Trigger, rdKirbyCopyFire_Trigger, rdKirbyCopyWheel_Trigger;
                                         * cleared when the ability ends (rdKirbyCopyShuffle_OnInterrupt) */
    RdWorkFn cb_ability_attack;         /* 0x0938: the copy ability's proc-8 hook, run by Kirby's RdKindDesc.attack
                                         * rdKirby_Attack (proc 8 Rider_AttackThink, unless
                                         * Rider_CheckUnableAbility): only Sword sets it, to the swing checks
                                         * rdKirbySwordAttack1Start_CheckEnter / rdKirbySword_CheckNextAttack (the
                                         * next combo step) that enter the attack state when Rider_CheckAttackOverlap
                                         * finds a target in the motion capsule; as RdDededeVars.cb_attack */
    union {
        struct {                        /* the draw (inhale) actions (rdkirbydraw.c, Rider_ClearInhaled resets it): per inhaled object */
            s32 timer[3];               /* 0x093C: a countdown from the rider attr (Rider_AddInhaled / Rider_ClearInhaled); rdkirbydraw.c pulls
                                         * the object 1/timer of the way to the mouth each frame and swallows it at 0 */
            Vec3 mouth_offset[3];               /* 0x0948: its offset from the mouth (Rider_CalcInhaledOffset) */
            s32 ability[3];             /* 0x096C: its copy ability (Enemy_GetCopyKind when swallowed; -1 = none); their sum goes to
                                         * rdKirbyHold_Enter (hold.ability) */
            Vec3 basis[3];              /* 0x0978: forward / up / side at the inhale start (Rider_ClearInhaled), then
                                         * JObj_GetOrientation's three axes (rdkirbydraw.c);
                                         * rdKirbyDraw_TurnToInhaled turns the inhale toward the sum of the objects
                                         * in it */
        } draw;
        struct {                        /* the hold / spit / swallow actions (rdkirbyhold.c, rdKirbySpit_Enter, rdKirbySwallow_Anim) */
            s32 ability;                /* 0x093C: the held copy ability (rdKirbySwallow_Anim gives it; -1 = none:
                                         * rdKirbyHold_Anim spits instead) */
            s32 multi;                  /* 0x0940: 1 when more than one object was inhaled (rdKirbyHold_Enter:
                                         * inhaled_count != 1); rdKirbySpit_Enter's argument, Rider_CreateSpit's star
                                         * size */
        } hold;
        struct {                        /* the VisualScene state (0x82, Kirby only: rdKirbyVisualScene_*, the VSDRAGOON
                                         * / VSHYDRA motions) */
            struct HSD_GObj* next;      /* 0x093C: the gobj's p-link next, saved by rdKirbyVisualScene_Enter before it moves the gobj
                                         * (rdKirbyVisualScene_Exit relinks it there: HSD_GObjPLinkChangeAfter) */
            struct HSD_GObj* next_gx;   /* 0x0940: the same for the gx link (HSD_GObjGXLinkAfter) */
            s32 is_bike;                /* 0x0944: Rider_ReplaceMachine's is_bike (VcDesc.is_bike) for the machine the scene builds: 0, a star */
            s32 machine_kind;           /* 0x0948: Rider_ReplaceMachine's kind (VcDesc.machine_kind): VCKIND_DRAGOON, or VCKIND_HYDRA for
                                         * the Hydra scene (rdKirbyVisualScene_Enter's b) */
        } visual_scene;
    };
} RdKirbyVars;
/* Dedede and MetaKnight: a second model's DObj list / display-group blocks (rdDedede_SetDisplayChannelVisible / rdMetaKnight_SetDisplayChannelVisible show its
 * channel in place of the main model's 0x2B4 / 0x40C one) and kind hooks (rdDedede_ResetAttack / rdMetaKnightSwordAttack2End_Enter set,
 * rdDedede_AnimThink.. / rdMetaKnight_AnimThink.. run). */
typedef struct RdDededeVars {
    RdModelDObjs dobjs;                 /* 0x08F0 */
    u8 pad8F8[0x900 - 0x8F8];
    RdModelGroups groups;               /* 0x0900 */
    RdWorkFn cb_tick;                   /* 0x0908: the kind's proc-1 hook (RdKindDesc anim_think rdDedede_AnimThink)
                                         * runs it: the hammer's swing_cooldown countdown rdDededeHammer_Tick
                                         * (rdDedede_ResetAttack / the swing setup); RdKirbyVars.cb_ability_tick's
                                         * slot */
    RdWorkFn cb_input;                  /* 0x090C: the kind's input hook forwards to it (rdDedede_Input = RdKindDesc.input; as RdKirbyVars.cb_ability_input) */
    RdWorkFn cb_trigger;                /* 0x0910: the kind's proc-7 hook (RdKindDesc.trigger_cb) forwards to it: it updates the weapon's motion capsule, set by the swing setup and
                                         *  cleared at init (as RdKirbyVars.cb_ability_trigger) */
    RdWorkFn cb_attack;                 /* 0x0914: the kind's proc-8 hook (RdKindDesc.attack rdDedede_Attack / rdMetaKnight_Attack run it): the swing check that
                                         *  enters the attack state (<Kind>Attack1Start_CheckEnter at the standby,
                                         *  Attack2_CheckEnter after Attack1End) when Rider_CheckAttackOverlap finds
                                         *  a target in the motion capsule; RdKirbyVars.cb_ability_attack's slot */
    s32 face_timer;                     /* 0x0918: frames the turn face is held (10 at a change; rdDedede_UpdateFace counts it down) */
    s32 face;                           /* 0x091C: the turn face shown: 1 straight, 2 right, 3 left (|turn_blend| > 0.5; RiderKirby_SetFaceTexture(p, 1, 0 / 5 / 6)) */
    s32 swing_motion_ofs;               /* 0x0920: added to the motion id of the five swing states 0x34..0x38
                                         * (rdDededeHammerAttack1Start_Enter .. rdDededeHammerAttack2End_Enter): 5 picks
                                         * the alternate motion set when is_boss, else 0 (fn_rdDedede_LoadModel) */
    s32 swing_cooldown;                 /* 0x0924: frames before the next hammer swing: attr swing_cooldown after a
                                         * swing (rdDededeHammerAttack1End_Anim, setup in rddededehammerattack.c), counted down
                                         * by the cb_tick hook rdDededeHammer_Tick while swing_enabled;
                                         * rdDededeHammerAttack1Start_CheckEnter swings
                                         * (rdDededeHammerAttack1Start_Enter) and rdDedede_DebugDraw draws the hammer's
                                         * capsule only at 0 (= RdAbilitySword.swing_cooldown,
                                         * RdMetaKnightVars.swing_cooldown) */
    /* 0x0928: flags (rdDededeHammerAttack2_Enter) */
    u8 attack_disabled : 1;                    /* 0x80: set by the swing enters (rdDededeHammerAttack1Start_Enter, rdDededeHammerAttack2_Enter), cleared at the swing
                                         *  end (rdDededeHammerAttack1End_Enter) and by rdDedede_ResetAttack /
                                         *  rdDededeHammerAttack2End_Anim; no new swing while set */
    u8 swing_enabled : 1;               /* 0x40: set at the race start (rdDedede_EnableSwing from the kind's race_start hook rdDedede_RaceStart), cleared by
                                         *  fn_rdDedede_LoadModel; the swing hooks do nothing while clear */
    u8 : 6;
} RdDededeVars;
typedef struct RdMetaKnightVars {
    RdModelDObjs dobjs;                 /* 0x08F0 */
    u8 pad8F8[0x900 - 0x8F8];
    RdModelGroups groups;               /* 0x0900 */
    RdWorkFn cb_tick;                   /* 0x0908: the kind's proc-1 hook (RdKindDesc anim_think rdMetaKnight_AnimThink)
                                         * runs it: the sword's swing_cooldown countdown rdMetaKnightSword_Tick
                                         * (rdMetaKnight_ResetAttack / rdMetaKnightSwordAttack2End_Enter);
                                         * RdKirbyVars.cb_ability_tick's slot */
    RdWorkFn cb_input;                  /* 0x090C: the kind's input hook forwards to it (rdMetaKnight_Input = RdKindDesc.input; as RdKirbyVars.cb_ability_input) */
    RdWorkFn cb_trigger;                /* 0x0910: the kind's proc-7 hook (RdKindDesc.trigger_cb) forwards to it: it updates the weapon's motion capsule, set by the swing setup and
                                         *  cleared at init (as RdKirbyVars.cb_ability_trigger) */
    RdWorkFn cb_attack;                 /* 0x0914: the kind's proc-8 hook (RdKindDesc.attack rdDedede_Attack / rdMetaKnight_Attack run it): the swing check that
                                         *  enters the attack state (<Kind>Attack1Start_CheckEnter at the standby,
                                         *  Attack2_CheckEnter after Attack1End) when Rider_CheckAttackOverlap finds
                                         *  a target in the motion capsule; RdKirbyVars.cb_ability_attack's slot */
    /* 0x0918: flags */
    u8 var_flap_toggle : 1;         /* 0x80: which half of the wing-flap cycle played its sound last */
    u8 : 7;
    u8 pad919[0x91C - 0x919];
    s32 swing_cooldown;                 /* 0x091C: as RdDededeVars.swing_cooldown (attr swing_cooldown;
                                         * rdMetaKnightSword_Tick counts it down,
                                         * rdMetaKnightSwordAttack1Start_CheckEnter swings at 0) */
    s32 swing_motion_ofs;               /* 0x0920: as RdDededeVars.swing_motion_ofs for states 0x35..0x39
                                         * (rdMetaKnightSwordAttack1Start_Enter .. rdMetaKnightSwordAttack2End_Enter): 5
                                         * while A is held at the swing start (rdMetaKnightSwordAttack1Start_Enter),
                                         * else 0 */
    /* 0x0924: flags (rdMetaKnight_DisableAttack) */
    u8 attack_disabled : 1;                    /* 0x80: set by rdMetaKnight_DisableAttack / rdMetaKnightSword_OnDamage / rdMetaKnightSword_OnInterrupt, cleared by
                                         *  rdMetaKnight_ResetAttack; as RdDededeVars.attack_disabled */
    u8 swing_enabled : 1;               /* 0x40: set at the race start (rdMetaKnight_EnableSwing from rdMetaKnight_RaceStart); as Dedede's */
    u8 : 6;
} RdMetaKnightVars;
typedef union RdKindVars {
    RdKirbyVars kirby;
    RdDededeVars dedede;
    RdMetaKnightVars metaknight;
    u8 raw[0x99C - 0x8F0];
} RdKindVars;

/* one row of a rider state table (RdWork.common_states / kind_states, 0x20 bytes; rdstate.h): Rider_ActionStateChange
 * takes the anim id from it (unless the caller passes one), hands atk_id to Rider_SetAttackId (it lands in
 * RdWork.atk_rec.id) and copies the six callbacks to RdWork.cb. */
typedef struct RdStateRow {
    s32 anim;
    s32 atk_id;                         /* the state's attack id: Rider_SetAttackId stores it in RdWork.atk_rec.id */
    RdStateCallbacks cb;
} RdStateRow; /* size 0x20 */

/* a rider kind's descriptor, rdKindDescTable[kind] (Kirby, Dedede, MetaKnight; RdWork.kind, the dat-file index in
 * rdLoadKindData / rdLoadStageKinds): its state table (RdWork.kind_states = states) and the hooks the shared rider
 * code runs for the kind (rider.c; the other users: Rider_ResetStateColAnim.., Rider_EnterDefaultState..,
 * rdBoard_Enter). */
typedef struct RdKindDesc {
    RdStateRow* states;                 /* 0x00: RdWork.kind_states (Rider_InitData) */
    void (*load_motion)(s32, s32);      /* 0x04: after the kind's dat file is loaded (rdLoadKindData, Rider_LoadFile): Kirby's Rider_LoadMotionFile loads
                                         *  RdKirbyMotion(Demo / Walk).dat and the ability file; NULL for the others */
    void (*preload_motion)(s32, s32);               /* preloads the kind's motion and ability files (Rider_PreloadArchive: lbDvd_CreatePreloadEntry), as load_motion loads them; 0x08: rdPreloadKindData / rdLoadStageKinds */
    RdWorkFn create;                        /* only Dedede has one that does anything: rdDedede_Create sets full_detail for the boss; 0x0C: Rider_Create, before the gobj procs */
    RdWorkFn load_model;                          /* 0x10: the end of the rider's init: the kind's model setup (Kirby / Dedede / Meta Knight: their loadModel functions set the model visibility and material colours) */
    RdWorkFn copy_attr;                 /* 0x14: rdKirby_CopyAttr / rdDedede_CopyAttr / rdMetaKnight_CopyAttr, run by Rider_InitParam / Rider_ReloadParam right
                                         *  after the common params are copied */
    RdWorkFn reload_param;              /* 0x18: run by Rider_ReloadParam after copy_attr */
    void (*gx)(struct RdWork*, u32 pass, MtxPtr vmtx); /* 0x1C: Rider_GX; Kirby's fn_rdKirby_GX hands vmtx to HSD_JObjDispAll */
    RdWorkFn free;                      /* 0x20: Rider_UserDataDtor (the user-data free); the kind's part of the destructor, as WnKindDesc.free
                                         *  (wnUserDataDtor), VcKindFuncs.free and the enemy kind's free
                                         *  (Enemy_UserDataDtor) */
    s32 (*debug_draw)(struct RdWork*, s32 pass); /* draws the kind's debug collision shapes by draw_switch; 1 = something was drawn (HSD_StateInvalidate); 0x24: Rider_GX (the three definers take s32) */
    RdWorkFn on_state_change;                       /* 0x28: Rider_ActionStateChange, on every change */
    RdWorkFn anim_think;                       /* rdKirby_AnimThink / rdDedede_AnimThink / rdMetaKnight_AnimThink, as VcKindFuncs.anim_think; 0x2C: gobj proc 1 (after cb.anim) */
    RdWorkFn input;                     /* 0x30: gobj proc 2: Rider_InputThink runs it after cb.input unless
                                         * unable_ability; Kirby / Dedede / Meta Knight forward it to their kv input
                                         * hook (rdKirby_Input, rdDedede_Input) */
    RdWorkFn trigger_cb;                /* 0x34: the kind's proc-7 hook: Rider_TriggerThink runs it after
                                         * RdWork.trigger_cb unless Rider_CheckUnableAbility (Kirby rdKirby_Trigger runs
                                         * RdKirbyVars.cb_ability_trigger) */
    RdWorkFn attack;                              /* 0x38: gobj proc 8 unless the abilities are disabled: the kinds forward it to their kv attack hook (RdKirbyVars.cb_ability_attack, RdDededeVars.cb_attack) */
    s32 (*get_motion_id)(struct RdWork*, s32 anim); /* 0x3C: the motion id of a state anim (-1 = none): Rider_ActionStateChange stores
                                         *  it in RdWork.motion_id for Rider_GetMotionDesc (Kirby rdKirby_GetMotionId) */
    void (*set_channel_visible)(struct RdWork*, s32 part, s32 show); /* Rider_SetDisplayChannelVisible's part for the kind's own model; 0x40: shows/hides a display group (rdDedede_SetDisplayChannelVisible) */
    RdWorkFn restore_colanim;           /* 0x44: run right after the colour animation is reset or ends (Rider_ResetStateColAnim, Rider_RestoreColAnim,
                                         *  Rider_StateColAnimThink, Rider_ColAnimThink): the kind
                                         *  re-applies its standing glow (Kirby rdKirbyCopyPlasma_RestoreColAnim: Plasma
                                         *  level 4, colanim 0x25; Dedede rdDedede_RestoreColAnim: low machine HP) */
    void (*board_enter)(struct RdWork*, s32);   /* 0x48: rdBoard_Enter (getting on a machine; the machine's plGetStartAnim value) */
    RdWorkFn ready_enter;               /* 0x4C: the kind's ready-state enter (rdKirbyReady_Enter, rdDededeReady_Enter,
                                         * rdMetaKnightReady_Enter), run by rdReady_Enter when the boarding ends
                                         * (rdBoardEnd_Anim, RiderGObj_EnterReady); as run_enter */
    RdWorkFn race_start;                /* 0x50: run at the countdown's GO (Rider_RaceStart from RiderGObj_StartRace):
                                         * Kirby rdKirby_RaceStart, Dedede rdDedede_RaceStart (swing_enabled, back to
                                         * the run / push state) */
    RdWorkFn run_enter;                       /* 0x54: the kind's run-state enter (rdKirbyRun_Enter, rdDededeRun_Enter) */
    RdWorkFn var_resume_enter;                       /* the state that fits the moment (push, fly or run) after damage, ice, spin, sleep, mounting, the visual scene and the death return (Rider_EnterDefaultState); as VcKindFuncs.var_resume_enter; 0x58: Rider_EnterDefaultState */
    RdWorkFn damage_start;              /* 0x5C: run by Rider_DamageStart at every damage-state entry
                                         * (Rider_EnterDamageState, rdGetOffDamage_EnterState), right after
                                         * damaged is set; every kind sets the hurt face (RiderKirby_SetFaceTexture(p,
                                         * 1, 3)), Dedede also its low-HP colour anim (rdDedede_UpdateLowHpColAnim).
                                         * No game word: DbCommon.dat has state / motion labels only */
    RdWorkFn damage_end;                /* 0x60: run by Rider_DamageEnd where the damaged period ends (damaged cleared
                                         * in rdDamage_Anim / rdDamageSpin_Anim / rdGetOffDamage_UpdateTimer /
                                         * rdGetOffDamage_Anim, the ice breaks, rdKirbyGetOffDamage_End); every kind
                                         * restores the face (RiderKirby_SetFaceTexture(p, 1, 0)) */
    RdWorkFn rebirth_enter;             /* 0x64: the kind's Rebirth-state enter (rdKirbyRebirth_Enter,
                                         * rdDededeRebirth_Enter, rdMetaKnightRebirth_Enter), run by rdRebirth_Enter on
                                         * the machine's rebirth; the rider twin of VcKindFuncs.rebirth_enter */
} RdKindDesc;
extern RdKindDesc* rdKindDescTable[]; /* per rider kind (Kirby, Dedede, MetaKnight) */
extern RdKindDesc rdKirby_KindDesc;
extern RdKindDesc rdDedede_KindDesc;
extern RdKindDesc rdMetaKnight_KindDesc;
/* the rider kinds' archive roots (the rider dat loaders load each kind's archive into its slot), and the copy-ability
 * get enter per ability kind (run when Kirby picks up an ability) */
extern RdData* stc_rdDataLookup[];
extern RdWorkFn rdKirbyCopyGet_EnterTable[];

/* the rider kinds' archives (.data 0x804ADBC0, 3 entries: the dat file and its data-root symbol), indexed by rider kind
 * like rdKindDescTable.  Loading file / sym is followed by the kind's load_motion (Rider_LoadFile), preloading file
 * (Rider_PreloadArchive) by its preload_motion (rdPreloadKindData, rdLoadStageKinds). */
extern T_804ADBC0 var_rdKindFiles[]; /* game/lbarchive.h */

/* the motion's 12-byte entry (Rider_GetMotionDesc(rd, motion id), RdWork.motion_desc). */
/* the joint animation of a motion (Rider_StartSkeletonAnim / Rider_StartAnim): a figatree (game/lbanim.h): nodes
 * holds one track count per animated part (-1 ends it), tracks the 12-byte FigaTracks fed to lbAnim_AddTracks;
 * Rider_GetMotionFrames reads its frames with lbAnim_GetFrames. */
struct FigaTree;
typedef struct RdMotionDesc {
    struct FigaTree* figatree;          /* 0x0: nonzero: a joint animation (Rider_AdvanceAnim) */
    u32* script;                        /* the motion's frame-command script: Rider_SetFrameCommandStream starts RdWork.script on it */
    u32 b80 : 1;                        /* 0x8 (one u32 bitfield word, Rider_StartSkeletonAnim / Rider_StartAnim read it as u32) */
    u32 loop : 1;                       /* the motion loops: its AObjs are set to loop, and the states ask for the rewind instead of the end */
    u32 wrap_ofs : 1;                        /* frame wrap (Rider_AdvanceAnim) */
    u32 b10 : 1;
    u32 no_first_step : 1;                        /* no anim-frame step at the change (with loop) */
    u32 part_mask : 13;                 /* a part is skipped when Rider_GetBranchBit(rd, part) is nonzero and has none of these bits */
    u32 shared : 1;                     /* figatree is motion shared_idx's (rdResolveSharedMotion copies it) */
    u32 shared_idx : 10;
    u32 : 3;
} RdMotionDesc; /* size 0xC */
/* RdData.motion: the motion groups (Rider_GetMotionDesc walks them: an id past group i's num goes on into group i + 1);
 * rdkirby.c loads "rdMotionKirby" / "rdMotionKirbyDemo" into [0].desc and "rdMotionKirbyWalk" into [1].desc. */
typedef struct RdMotionGroup {
    s32 num;
    RdMotionDesc* desc;
} RdMotionGroup;


typedef struct RdWork {
    struct HSD_GObj* gobj;              /* 0x0000: the owner GObj (Rider_InitData) */
    s32 kind;                           /* 0x0004: the rider kind (0 = Kirby: Rider_TickCopyTimer); indexes stc_rdDataLookup and rdKindDescTable (Rider_InitData) */
    u8 player;                          /* 0x0008: player number: plGetControllerIndex(player), plGetColor(player) */
    u8 controller_index;                /* 0x0009: plGetControllerIndex(player) */
    u8 color;                           /* 0x000A: plGetColor(player) */
    u8 padB[0xC - 0xB];
    s32 is_bike;                        /* 0x000C: RdDesc.is_bike (PlayerData.is_bike) at the spawn (Rider_InitData);
                                         * MachineGObj_GetKind of the machine at boarding and at a stored machine
                                         * replacement (Rider_UpdateIsBike; -1 without a machine) */
    u8 machine_kind;                    /* 0x0010: RdDesc.machine_kind (PlayerData.machine_kind); hoshi machine_saved {is_bike, kind} */
    u8 team;                             /* 0x0011 */
    u8 pad12[0x14 - 0x12];
    struct HSD_Joint* joint_desc;              /* 0x0014: the model's root joint desc (Rider_AttachModelBranches stores
                                         * it; Rider_StartAnim / Rider_StartSkeletonAnim copy joint_desc->child's
                                         * transforms into the part slots) */
    RdData* data;                       /* 0x0018: stc_rdDataLookup[kind] */
    s32 state;                          /* 0x001C: the action state id (RdState, rdstate.h; Rider_ActionStateChange stores its action here) */
    s32 state_base;                            /* 0x0020: the first kind-table state id (0x1D, Rider_InitData) */
    s32 state_frame;                    /* 0x0024: frames in the action state (gobj proc Rider_Think `state_frame++`; 0 at Rider_ActionStateChange) */
    s32 motion_id;                            /* 0x0028: motion id (Rider_ActionStateChange: the kind's get_motion_id(rd, anim or row anim); -1 = none) */
    RdStateRow* common_states;          /* 0x002C: the common state table rdCommon_StateTable (rows for ids below state_base) */
    RdStateRow* kind_states;            /* 0x0030: the rider kind's state table *rdKindDescTable[kind] (row id - state_base) */
    RdMotionDesc* motion_desc;          /* 0x0034: the motion's 12-byte entry Rider_GetMotionDesc(rd, motion_id) (NULL when motion_id is -1) */
    Script script;                      /* 0x0038: the motion's frame-command script (Rider_SetFrameCommandStream starts it on the
                                         * RdMotionDesc script commands, timer = -frame when Rider_ActionStateChange starts the
                                         * motion at a frame; run by Rider_RunFrameCommands / Rider_AdvanceScript) */
    u8 pad4C[0x5C - 0x4C];
    LightCtx colanim;                   /* 0x005C: the rider's colour-anim context (lbcolanim: Rider_ApplyColAnim; Rider_ColAnimThink
                                         * runs s[0] / s[1]; Rider_GetTopColAnimSlot = lbcolanim_GetTopSlot(&colanim)) */
    struct LbAreaLightUser* light_user;       /* 0x0294: the rider's area-light user (Rider_CreateLightUser =
                                         * lbarealight_CreateUser(), Rider_FreeLightUser
                                         * lbarealight_FreeUser(light_user), Rider_ResolveColAnim
                                         * lbarealight_GetUserDifA(light_user, ..); VcWork.light_user's twin) */
    f32 anim_frame;                     /* 0x0298: the motion frame (Rider_StartAnim: frame - rate at the motion start; Rider_ApplyDirectionalAnim restarts the anim here) */
    f32 anim_frame_ofs;                 /* 0x029C: the script frame is anim_frame + anim_frame_ofs (rdscript.c; =
                                         *  WnWork / ItWork anim_frame_ofs, EmWork.frame_ofs); cleared
                                         *  by Rider_StartAnim */
    f32 anim_rate;                      /* 0x02A0: the motion rate (Rider_StartAnim / Rider_SetAnimRate; the event timers count down by it) */
    f32 x2A4;                           /* 0x02A4: Rider_LoadAnimSkeleton clears it with x2A8 */
    f32 x2A8;                           /* 0x02A8 */
    struct HSD_JObj* anim_skeleton;     /* 0x02AC: the animation skeleton: a second copy of the model's joint tree
                                         * (rdLoadIntpJObj(joint_desc), Rider_LoadAnimSkeleton) whose joints
                                         * become parts[i].anim_jobj; the motions animate it (HSD_JObjAnimAll in
                                         * Rider_ApplyDirectionalAnim, Rider_SetAnimRate) (Melee
                                         * Fighter.x8AC_animSkeleton) */
    RdPart* parts;                      /* 0x02B0 */
    RdModelDObjs dobjs;                 /* 0x02B4: the main model's DObjs (count: Rider_SetupParts; list
                                         * HSD_ObjAlloc'd from rdModelDObjPool by Rider_AllocModelLists, freed by
                                         * Rider_UserDataDtor; filled by Rider_SetupPart) */
    u8 pad2BC[0x2C0 - 0x2BC];
    struct HSD_TObj** tobjs;            /* 0x02C0: HSD_ObjAlloc'd from rdModelTObjPool (freed by Rider_UserDataDtor);
                                         * the main model's TObjs (Rider_SetupPart fills it beside dobjs.list) */
    f32 default_scale;                           /* 0x02C4: from RdDesc.base_scale (Rider_InitData); copied to base_scale (Rider_InitState) */
    f32 base_scale;                     /* 0x02C8: base_scale * model_scale to JObj_SetOrientationMtx (Rider_ApplyModelMatrix); reset to default_scale (Rider_InitState) [karchipelago docs hypernova / kirby-model-scale] */
    s32 ground_or_air;                  /* 0x02CC: 0 on the ground, 1 in the air (Rider_SnapToGround: 0 when the ground probe hits) */
    Vec3 accel;                         /* 0x02D0: added to vel every frame (Rider_Phys) */
    Vec3 vel;                           /* 0x02DC: added to pos every frame (Rider_Phys) */
    Vec3 pos_delta;                          /* 0x02E8: pos - prev_pos (Rider_UpdatePrevPos) */
    Vec3 prev_pos_delta;                /* 0x02F4: last frame's pos_delta (Rider_UpdatePrevPos) */
    Vec3 pos;                           /* 0x0300: spawn desc pos (Rider_InitData), plGetPosition */
    Vec3 prev_pos;                      /* 0x030C: pos of the last frame (Rider_ResetPosHistory; Rider_AirEnvColl pos - prev_pos) */
    Vec3 center;                        /* 0x0318: the world position of parts[2] (JObj_GetWorldPosition each frame,
                                         * rider.c; pos at spawn): the hit object origin, the camera pos
                                         * (CmCam_SetPos), the light / shadow probe, bullets and dropped patches start
                                         * there; RiderGObj_GetCenter returns it (= VcWork.center,
                                         * MachineGObj_GetCenter) */
    Vec3 forward;                       /* 0x0324: Rider_UpdateGroundedMovementVectors: (up x dir) x up */
    Vec3 up;                            /* 0x0330: Rider_UpdateGroundedMovementVectors: normalized ground normal */
    Vec3 side;                          /* 0x033C: Rider_UpdateGroundedMovementVectors: up x dir normalized (forward =
                                         * side x up); the matrix x column (Rider_GetOrientationMtx); as VcWork.side
                                         * */
    f32 model_scale;                    /* 0x0348: base_scale * model_scale to JObj_SetOrientationMtx (Rider_ApplyModelMatrix) [karchipelago docs event-scale-change] */
    f32 weight;               /* 0x034C: the rider's weight, handed to the env sphere and the hit trigger: mpInitSphere / mpUpdateSweptSphereSegment(env_sphere, ..,
                                         * it), Trigger_Init / Trigger_ActivateAndUpdate / Trigger_UpdateMotion(&hit_trigger, base_scale, it) (= VcWork param.weight,
                                         * Trigger_Init in vcInitHitTrigger) */
    f32 cam_sphere_radius;              /* 0x0350: the in_view sphere's radius (Rider_IsInView:
                                         * lbcamera_IsSphereVisible(cobj, &center, it); Rider_GetDisplayChannel, the
                                         * on-foot camera CmCam_SetCamSphereRadius); = ItAttr.cam_sphere_radius,
                                         * VcParam.cam_sphere_radius */
    f32 shadow_size;                    /* 0x0354: the shadow volume's size (Rider_UpdateShadowSizeAndVis: its extents 2
                                         * * it, the slope stretch len / sin + len / tan; = VcWork param.shadow_size in
                                         * vcUpdateShadowSizeAndVis) */
    f32 channel1_size;                  /* 0x0358: Rider_GetDisplayChannel (the display channel for
                                         * Rider_SelectDisplayChannel): channel 0 while the projected size of the cam
                                         * sphere (camCalcProjectedSize) is above it (= VcWork param.channel1_size) */
    f32 channel2_size;                  /* 0x035C: ... channel 1 while above this, else channel 2 (Rider_GetDisplayChannel; = VcWork param.channel2_size) */
    f32 knockback_decay;                /* 0x0360: taken off |knockback_vel| each frame (Rider_DecayKnockbackVel; as VcWork param.knockback_decay) */
    f32 var_damage_ef_scale;            /* 0x0364: the scale of the damage effects (fire, smoke, thunder) */
    f32 ice_ef_scale;                   /* 0x0368: the ice damage effect's scale (efRequest 0x3A9AA kind 0xD5: the
                                         * DamageIce enter rdDamageIce_Start (Rider_EnterDamageState, state
                                         * RDSTATE_DAMAGEICE 12) and the get-off one rdGetOffDamageIce_Start
                                         * (GetOff_DamageIce); the break-out effect 0x5A58D when the machine's damage
                                         * kind 4 = vcActionDamageIce ends (rdDamageIce_Break)) */
    f32 spin_ef_scale;                  /* 0x036C: the spin damage effect's scale (efRequest 0x3A9AB: the DamageSpin
                                         * enter rdDamageSpin_Start (state 9), the GetOff_DamageSpin one
                                         * rdGetOffDamageSpin_Start; 0x5A58C when the machine's damage kind 6 =
                                         * vcActionDamageSpin ends (rdDamageSpin_End)) */
    f32 air_gravity;                    /* 0x0370: the air physics Rider_AirPhys: accel = gravity_dir * (0.025 + it) */
    f32 air_vel_max_default;            /* 0x0374: from the kind defaults (RdData.param); Rider_ResetAirVelMax resets air_vel_max to it */
    f32 ground_vel_max_default;         /* 0x0378: Rider_ResetGroundVelMax resets ground_vel_max to it */
    f32 ground_probe_dist;              /* 0x037C: Rider_IsGroundLost (Rider_GroundColl's ground-lost test) casts the
                                         * env sphere this far down the ground normal (grCastSphereGround); no face
                                         * -> airborne */
    u8 pad380[0x384 - 0x380];
    f32 down_friction;                  /* 0x0384: Rider_ApplyFriction's limit in the get-off damage / down states
                                         * (Rider_DownPhys: rdGetOffDownBound_Phys, rdGetOffDownMove_Phys,
                                         * rdGetOffDownWait_Phys, rdKirbyWkSleepStart_Phys; rdGetOffDamage_Phys on the
                                         * ground) */
    f32 unable_gravity;                 /* 0x0388: Rider_AirPhys adds gravity_dir * it while unable_ability (damage / down / sleep states) */
    RdAttrPtr attr;                     /* 0x038C */
    struct HitObject* coll;             /* 0x0390: the rider hit/hurt object (clobject_AllocHandle; = ItWork/EmWork.coll; hoshi hurt_data) */
    f32 nml_stickX;                     /* 0x0394: the stick, normalized from stickX (Rider_InputThink; HSD_PadStatus names) */
    f32 nml_stickY;                     /* 0x0398: the stick, normalized from stickY */
    f32 last_nml_stickX;                /* 0x039C: nml_stickX at the frame start (saved_nml_stickX after a save) (Rider_InputThink) */
    f32 last_nml_stickY;                /* 0x03A0 */
    f32 saved_nml_stickX;               /* 0x03A4: nml_stickX saved while var_save_input (Rider_InputThink takes it over as last_nml_stickX once: var_saved_input_used) */
    f32 saved_nml_stickY;               /* 0x03A8 */
    f32 nml_subStickX;                  /* 0x03AC: HSD_PadStatus.nml_subStickX (Rider_InputThink) */
    f32 nml_subStickY;                  /* 0x03B0 */
    f32 last_nml_subStickX;             /* 0x03B4 */
    f32 last_nml_subStickY;             /* 0x03B8 */
    f32 saved_nml_subStickX;            /* 0x03BC */
    f32 saved_nml_subStickY;            /* 0x03C0 */
    f32 nml_analog;                     /* 0x03C4: max(nml_analogL, nml_analogR) (Rider_InputThink: >= analog_a_threshold sets PAD_BUTTON_A) */
    f32 last_nml_analog;                /* 0x03C8 */
    f32 saved_nml_analog;               /* 0x03CC */
    f32 dpad_stickX;                    /* 0x03D0: Rider_ConvertDPadToStick's virtual stick (ramped while PAD_BUTTON_LEFT / RIGHT are held) */
    f32 dpad_stickY;                    /* 0x03D4: the same for PAD_BUTTON_DOWN / UP */
    s32 button;                         /* 0x03D8: held buttons (PAD_BUTTON_A 0x100 also from the analog trigger) */
    s32 last_button;                    /* 0x03DC: button of the last frame */
    s32 saved_button;                   /* 0x03E0: button saved with the other saved_ values (Rider_InputThink) */
    s32 trigger;                        /* 0x03E4: newly pressed: button & (button ^ last_button) */
    s32 release;                        /* 0x03E8: newly released: last_button & (button ^ last_button) */
    s8 stickX;                            /* 0x03EC: the raw stick x (nml_stickX) */
    s8 stickY;                            /* 0x03ED: the raw stick y (nml_stickY) */
    u8 pad3EE[0x3F0 - 0x3EE];
    HSD_GObj* ability_gobj;                     /* 0x03F0: a copy ability's helper GObj (Rider_CreateFire / Rider_CreateNeedle / Rider_CreateIce make it, wnDespawnGObj(HSD_GObj*) frees it) */
    HSD_GObj* machine_gobj;             /* 0x03F4: the machine GObj ridden (Rider_IsOnMachine: != NULL) */
    HSD_GObj* boarding_machine;         /* 0x03F8: the machine being got on (Rider_SetBoardingMachine /
                                         * Rider_LinkBoardingMachine set it; MachineGObj_SetBoardingRider(it, NULL)
                                         * clears it in Rider_UnlinkBoardingMachine); Rider_BoardMachine /
                                         * rdDeathReturn_Anim then make it machine_gobj; Rider_GetBoardingMachine
                                         * returns it (no new get-on while set) */
    u32 machine_exist_num;              /* 0x03FC: MachineGObj_GetExistNum of machine_gobj at boarding
                                         * (Rider_UpdateMachineExistNum / Rider_BoardMachine);
                                         * Rider_DropPatchesForNewMachine compares it to tell a replaced machine */
    Vec3 sit_offset;                    /* 0x0400: added to MachineGObj_GetRiderSitPos for the riding position
                                         * (Rider_FollowMachine / Rider_BoardMachine); only cleared (rider.c), so
                                         * always 0 */
    RdModelGroups model_groups;                 /* 0x040C: the main model's display groups (Rider_InitDisplayGroups) */
    RdDispGroupState disp_group[(0x42A - 0x414) / 2]; /* 0x0414: per display group (up to 0x42A, the DOL census of 0x414..0x43B in
                                         * rider code finds only 0x414 / 0x415 indexed and 0x42A..0x42C) */
    RdTexSlot tex_slots[(0x43C - 0x42A) / 3]; /* 0x042A: the texture-anim slots (RdTexSlot; RiderKirby_SetFaceTexture) */
    s32 ef_group[2];                    /* 0x043C: effect groups (Rider_AllocEfGroups: efAllocGroup each; efRequest's group argument; Rider_FreeEfGroups kills
                                         *  them with efKillGroup and frees them with efFreeGroup), as VcWork.ef_group
                                         *  */
    u8 pad444[0x448 - 0x444];
    u64 attack_effect;                  /* 0x0448: an efRequest effect handle: the sword / hammer attack's effect (efRequest EfKind_Swordattack1 .. 3 /
                                         *         EfKind_Dededehammer); its anim is held during the hitlag
                                         *         (Rider_StopAttackEffect while attack_effect_stop) and released after it
                                         *         by the attacks' post_hitlag_cb (rdKirbySwordAttack_PostHitlag,
                                         *         rdDededeHammerAttack_PostHitlag, rdMetaKnightSwordAttack_PostHitlag:
                                         *         Rider_ReleaseEffectAnim) */
    struct CmCam* cam;                  /* 0x0450: the rider's camera node (CmCam_Alloc; Rider_SetCamPose feeds it forward/up/pos) */
    CopyKind copy_kind;                 /* 0x0454: the copy ability, -1 = none (Rider_SetCopyKind sets it, Rider_TickCopyTimer) */
    s32 queued_ability_kind;            /* 0x0458: the copy ability held back while Rider_CheckUnableAbility (-1 = none; rdKirbyWing_CheckResume) [karchipelago docs copy-ability-system] */
    s32 powerup_kind;                   /* 0x045C: the power-up held (-1 none: Rider_InitState, Rider_ClearPowerup): 0
                                         * cracker, 1 time bomb, 2 gordo, 3 mininado (rdKirbyWing_CheckResume /
                                         * rdKirby_EnterDefaultState store queued_powerup_kind through
                                         * Rider_SetPowerupKind before the Get enter); Rider_HasMininado tests 3;
                                         * Rider_RunAbilityInterrupt interrupts while it or copy_kind is set */
    s32 queued_powerup_kind;            /* 0x0460: the same for a power-up (Rider_GivePowerup, Rider_AbilityClearQueued resets both) [karchipelago docs copy-ability-system] */
    s32 turn_motion;                    /* 0x0464: the turn motion Rider_ApplyDirectionalAnim has loaded (restarted
                                         * when the wanted left / right one differs; -1 once turn_blend is ~0); the
                                         * riding enters preset it (rdKirbyAccelF_Enter 0xD, rdDededeRun_Enter 3, ..) */
    f32 turn_blend;                     /* 0x0468: -1 .. 1, eased each frame toward RdCommonParam turn_curve(|stick x|)
                                         * (signed) by turn_blend_rate, the step capped at turn_blend_step
                                         * (Rider_UpdateTurnBlend); Rider_ApplyDirectionalAnim blends the left (< 0)
                                         * / right turn motion by |it|; 0 at every action change; Dedede's turn face
                                         * (rdDedede_UpdateFace), the Wing run sound (rdKirbyRun_Anim) */
    u8 pad46C[0x470 - 0x46C];
    f32 x470;                           /* 0x0470 */
    CoursePos course_pos;                     /* 0x0474: the course position (Rider_UpdateCoursePos: grFindCoursePosition / the machine's MachineGObj_GetCoursePos; Rider_GetCoursePos reads it);
                                         * id -1 at spawn (Rider_InitState, -1 = none; cpu.c grGetConnectSpline(course_pos.id)), t the parameter on that spline
                                         * (cpu.c Rider_CPUDecideBatt2 / Rider_CPUDecidePoint: splArcLengthPoint(spl, course_pos.t)) */
    f32 gravity;                        /* 0x0480: the gravity strength at pos (Rider_UpdateGravity: grGetGravity(&pos, &gravity_dir)) */
    Vec3 gravity_dir;                          /* 0x0484: the stage gravity direction (Rider_UpdateGravity: grGetGravity out; the plane normal of lbvector_ProjectOntoPlane in rdKirbyBombThrow_Throw /
                                         * rdKirbyGordoPush_Throw; Rider_UpdateGravity derives gravity from pos and it) */
    Vec3 gravity_up;                          /* 0x0490: -gravity_dir (Rider_UpdateGravity) */
    s32 damage;                         /* 0x049C: the damage taken on foot: Rider_AddDamage adds each hit, capped at
                                         * 9999 (as WnWork.damage), and reports it (plRecordRiderDamage); 0 at spawn */
    f32 damage_scale;                   /* 0x04A0: scales the damage taken (rdGetOffDamageIce_Start: common
                                         * ice_mash_time * taken * it; the machine's damage through
                                         * vcGetRiderDamageScale): 1 at init, GmGameParams level value at
                                         * Rider_ExitMachine (fn_gmRaceGetDefaultDamageScales) and per level
                                         * (RiderGObj_SetDamageScale) */
    s32 hitlag_frames;                  /* 0x04A4: hitlag frames left: Rider_SetHitlag stores Rider_CalcHitlag's damage * hitlag_mul + hitlag_base, times the
                                         *  scale (Melee ftCommon_CalcHitlag's formula), capped at hitlag_max;
                                         *  Rider_UpdateHitlagTimer counts it down and clears hitlag / hitlag_victim at
                                         *  0 */
    RdMash mash;                        /* 0x04A8 */
    u8 stick_frames_right;              /* 0x04B4: frames nml_stickX has stayed >= stick_tilt_x (Rider_InputThink: 0 when it crosses, capped at 0xFE, 0xFE in the neutral zone; rdKirbySwimDash_CheckEnter flick test) */
    u8 stick_frames_left;               /* 0x04B5 */
    u8 stick_frames_up;                 /* 0x04B6 */
    u8 stick_frames_down;               /* 0x04B7 */
    f32 spring_vel;                     /* 0x04B8: the aux joint (parts[0x31]) spring's velocity (Rider_UpdateSpring;
                                         * rddata.h spring_stiffness) */
    f32 spring_disp;                    /* 0x04BC: its displacement: > 0 squashes the joint (scale y 1 - disp * spring_squash_rate), < 0 lifts it */
    s32 spring_input_delay;             /* 0x04C0: frames the aux joint spring ignores the machine's motion
                                         * (Rider_UpdateSpringDelayedInput passes input only at 0;
                                         * Rider_TickSpringDelay counts it down); set from attr push_end_spring_delay
                                         * at a charge release's end */
    struct LbCbNode* cb_list;              /* 0x04C4: a game/lbcblist.h callback list (Rider_AddCallback / Rider_RemoveCallback; Rider_RunCallbacks runs it) */
    s32 var_idle_spark;                 /* 0x04C8: Plasma: the uncharged rider shows the idle spark (rdKirbyCopyPlasma_EffectProc) */
    s32 emitter;                        /* 0x04CC: the player emitter (Rider_InitAudio: lbaudio_AllocPlayerEmitter(player)) */
    s32 track;                          /* 0x04D0: hoshi RiderData.audio_track (lbaudio_AllocRiderMultiTrack;
                                         * clobject_RequestDamageSFX(track, emitter, ..) as VcWork); lbaudio track
                                         * handles track .. candy_sfx (s32, as lbaudio's: Rider_InitAudio allocates
                                         * them, Rider_FreeAudio stops track .. var_single_track) */
    s32 state_track;                           /* a multi-voice track whose sounds stop with the state (Rider_ActionStateChange: Rider_StopAudioTrack): Rider_StartStateSFX (the inhale and plasma charge loops, the script's sound command); 0x04D4 */
    s32 state_single_track;                           /* the same with one voice (Rider_StartStateSingleSFX); 0x04D8 */
    s32 var_single_track;               /* 0x04DC: lbaudio_AllocRiderSingleTrack's track */
    s32 temp_effect_sfx[3];             /* 0x04E0: the temporary effects' sound handles (Rider_StartTempEffectSFX
                                         * picks the slot by the item kind; Rider_TickTempEffectTimers stops [i] when
                                         * temp_effect_timer[i] ends, Rider_StopTempEffectSfx stops all with candy_sfx);
                                         * allocated by Rider_InitAudio */
    s32 candy_sfx;                      /* 0x04EC: the candy sound handle: RiderGObj_StartCandy starts sfx 0x2F on it,
                                         * Rider_TickCandyTimer stops it when candy_timer ends, Rider_StopTempEffectSfx
                                         * with temp_effect_sfx */
    f32 bounds_dist;                    /* 0x04F0: pos's distance to the nearest face of the stage box
                                         * (Rider_UpdateBoundsDist: grGetDistToBounds, GrData4 bounds_min / max; < 0
                                         * outside); FLT_MAX at Rider_InitState, RiderGObj_GetBoundsDist returns it */
    struct HSD_JObj* hitlag_shake_jobj;              /* 0x04F4: a joint that lives while the hitlag shakes the model (rdLoadHitlagShakeJObj / rdRemoveHitlagShakeJObj(&hitlag_shake_jobj);
                                         * rdUpdateHitlagShake(&hitlag_shake_jobj, &hitlag_shake_offset)) */
    Vec3 hitlag_shake_offset;           /* 0x04F8: the shake joint's translation of the frame, added to the model when it is drawn */
    /* three temporary effects (the DOL census of 0x504..0x587: RiderGObj_SetTempEffect / RiderGObj_GetTempEffect /
     * Rider_ClearTempEffect / Rider_SetTempEffectStats / Rider_TickTempEffectTimers / Rider_StartRunAmok, all indexed
     * by effect i): */
    s32 temp_effect_kind[3];                        /* 0x0504: the effect's item kind while active (0x19: Rider_StartRunAmok; Rider_StartTempEffectSFX's
                                         * kind -> temp_effect_sfx audio slot) */
    s32 temp_effect_stats[3][9];                     /* 0x0510: its 9 stat-level deltas (VcWork.temp_effect_stats[i] copies them: MachineGObj_RestoreTempEffects,
                                         * vcGetPatchStatLevel sums them; Rider_StartRunAmok fills temp_effect_stats[2] by id - 13) */
    s32 temp_effect_timer[3];                        /* 0x057C: its timer (RiderGObj_SetTempEffectTimer sets; Rider_TickTempEffectTimers ends it at 0) */
    s32 candy_timer;                    /* 0x0588: hoshi map candyTimerDecreaser (Rider_TickCandyTimer) counts it down; at 0 it stops the candy_sfx sound */
    s32 sleep_frames;                   /* 0x058C: frames asleep: cleared by every sleep enter (Rider_StartSleep: rdSleep_Enter, rdKirbyCpSleep_Enter,
                                         *  rdKirbyWkSleep_Enter), counted up by their Anim; at the end
                                         *  Rider_EndSleep / rdSleepEnd_Anim call cpCheerSleepEnd(player) when it
                                         *  stayed <= 120 */
    s32 patch_drop_cooldown;            /* 0x0590: frames to the next patch drop: Rider_TickDropPatches counts it down, a drop
                                         * resets it to stc_rdCommonParam->patch_drop_cooldown [karchipelago docs patch-drop-system] */
    s32 item_count;                           /* 0x0594: count of items spawned (Rider_SpawnDropPatch), reset by Rider_DropPatches */
    s32 patch_drop_count;               /* 0x0598: items still to drop (Rider_DropPatches adds, each drop takes one, an all-up 9) [karchipelago docs patch-drop-system] */
    s32 patch_drop_mode;                /* 0x059C: Rider_DropPatches's mode (0 a fixed count, 1 / 2 the stat sum *
                                         * common patch_drop_mode1 / 2_factor; pieces: 0 may roll one legendary piece, 2
                                         * adds every collected one, 1 none); 1 aims the drops behind
                                         * (Rider_TickDropPiece, Rider_TickDropPatch); -1 at spawn */
    s32 piece_kind;                     /* 0x05A0: the legendary-piece item kind Rider_TickDropPiece drops: a random
                                         * collected hydra (0x37 + bit) or dragoon (0x3A + bit) part, whose collection
                                         * bit it then clears; -1 at spawn */
    s32 piece_drop_count;               /* 0x05A4: legendary-machine pieces still to drop (Rider_DropPatches adds up to the hydra +
                                         * dragoon collection, Rider_TickDropPiece takes one per thrown piece) [karchipelago docs patch-drop-system] */
    s32 motion_frames_left;             /* 0x05A8: a motion's length (Rider_GetMotionFrames: its figatree frames)
                                         * counted down per frame by the states that set it (rdMetaKnightPitchUp_Enter /
                                         * rdMetaKnightPitchDown_Enter, rdKirbyWingPitchUp_Enter);
                                         * rdKirbyWingPitchUp_Input / rdKirbyWingPitchDown_Input wait for 0 */
    f32 ground_vel_max;                 /* 0x05AC: |vel + accel| clamp of the ground physics (Rider_GroundPhys); = ground_vel_max_default (Rider_ResetGroundVelMax) */
    f32 air_vel_max;                    /* 0x05B0: |vel + accel| clamp of the air physics (Rider_AirPhys); = air_vel_max_default (Rider_ResetAirVelMax) */
    f32 move_vel_max;                   /* 0x05B4: |move_vel + move_accel| clamp (Rider_ClampMoveAccel) */
    Vec3 move_accel;                          /* 0x05B8: added to move_vel every frame (Rider_AirPhys), clamped like accel (Rider_ApplyMoveFriction / Rider_ClampMoveAccel) */
    Vec3 move_vel;                      /* 0x05C4: a second velocity: replaces vel.xz (Rider_IsAirJump) or is added to vel (Rider_AirPhys); Rider_ApplyMoveFriction brakes its xz; = vel at rdKirbyWkFly_Enter */
    Vec3 knockback_vel;                 /* 0x05D0: added to pos every frame (Rider_Phys); the on-foot knockback: set by
                                         * the get-off damage (fn_rdGetOffDamage_ApplyDamage,
                                         * rdKirbyGetOffDamage_SetDamage) and by the KO launch Rider_LaunchOnKo (forward
                                         * * common ko_damage * knockback_scale, pitched up by ko_launch_angle degrees
                                         * about side), shrunk by knockback_decay (Rider_DecayKnockbackVel), zeroed by
                                         * Rider_ClearAllVel (as VcWork.knockback_vel) */
    Vec3 x5DC;                          /* 0x05DC: only Rider_ClearAllMotion touches it (clears it with move_delta / x5F4) */
    Vec3 move_delta;                          /* 0x05E8 */
    Vec3 x5F4;                          /* 0x05F4: only cleared (Rider_ClearAllMotion) */
    /* two pos pushes, each with an id and last frame's copies (Rider_UpdatePrevPos saves push -> prev_push and id ->
     * prev_id of both every frame; Rider_Phys adds both pushes to pos; Rider_ClearPush zeroes both and sets the ids to
     * -1). */
    MpContactPush ground_push;          /* 0x0600: the moving-ground push (Rider_UpdateGroundPush: mpGetFaceMoveDelta on cur_ground_tri) */
    MpContactPush conveyor_push;        /* 0x0620: the conveyor push (Rider_UpdateConveyorPush: mpGetConveyorSpeed on cur_ground_tri) */
    s32 cur_ground_tri;                 /* 0x0640: the ground face id (grGetFaceNormal(cur_ground_tri), -1 = none; hoshi RiderData.cur_ground_tri) */
    s32 ground_material;                /* 0x0644: the ground face's material (grGetCollisionFaceMaterialId at each
                                         * Under hit: Rider_AirEnvColl, Rider_GroundEnvColl, Rider_ProbeGround; 0x2F
                                         * at spawn / none); 0x1D is water (Rider_IsOnWaterFace); as
                                         * VcWork.ground_material */
    Vec3 ground_pos;                    /* 0x0648: the Under hit's position (Rider_GetUnderContactPos), as VcWork.ground_pos */
    Vec3 ground_sphere_pos;             /* 0x0654: the env sphere's position at that hit (Rider_GetEnvSpherePos);
                                         * Rider_GroundColl takes ground_pos - it as the down direction */
    Vec3 ground_normal;                 /* 0x0660: grGetFaceNormal(cur_ground_tri) at the hit, as VcWork.ground_normal */
    HSD_GObj* shadow_gobj;              /* 0x066C: the shadow volume (SimpleShadow_CreateGObj, SimpleShadow_SetRenderEnable) */
    struct MpColl* env_sphere;          /* 0x0670: hoshi Rider_AllocCollData / RiderData.coll_data; the
                                         * environment-collision sphere (game/mpcoll.h; = VcWork.env_sphere):
                                         * mpAllocSphereHandle (Rider_AllocCollData),
                                         * mpUpdateSweptSphereSegment(env_sphere, &pos, ..) each frame;
                                         * Rider_CheckFallDeath: mpGetLocalDeadZone(env_sphere) is the dead zone id
                                         * rdGetOffFallDeath_Enter takes */
    HitTrigger hit_trigger;             /* 0x0674: the rider's trigger volume (Trigger_Init in Rider_InitHitTrigger, Trigger_ActivateAndUpdate, Trigger_UpdateMotion, Trigger_SetRadiusAndResponseScale) */
    PlBlk24 stats;                       /* 0x074C: the rider's stat block (f32 x 9: Stat_AddClamped(stats, idx, n),
                                         * Rider_DropPatches sums it, Rider_GetStats copies it, Rider_TickDropPatches(p,
                                         * &p->stats)) */
    s32 plus_patch_timer;               /* 0x0770: the on-foot twin of VcWork.plus_patch_timer; 20 at spawn /
                                         * Rider_ExitMachine, counted up to 20 by Rider_UpdatePatchTimers
                                         * (vcUpdatePatchTimers' twin, same order), never read */
    s32 minus_patch_timer;              /* 0x0774: the twin of VcWork.minus_patch_timer, as plus_patch_timer */
    struct CpWork* cpu;                 /* 0x0778: the CPU-player state (game/cpwork.h; Rider_InitCPU allocates it per CPU rider; hoshi rider `cpu`) */
    HSD_JObj* model2_root;                     /* 0x077C: a second loaded model's root joint (Rider_LoadSecondModel; HSD_JObjRemoveAll in Rider_RemoveSecondModel; drawn while model2_visible, fn_rdKirby_GX) */
    RdModelDObjs model2_dobjs;                  /* 0x0780: its DObj list (Rider_ListSecondaryModelDObjs; list freed to the rdDObjListPool pool in Rider_RemoveSecondModel) */
    RdModelGroups model2_groups;                 /* 0x0788: its display-group block (rdInitModelGroups, Rider_LoadSecondModel) */
    HSD_JObj** model2_joints;                    /* 0x0790: the second model's joint per part (Rider_SetupSecondModelJoints walks model2_root into it; HSD_ObjAlloc'd by Rider_AllocSecondModelJoints) */
    HitAtkRec atk_rec;                     /* 0x0794: the action state's attack record (game/hitcoll.h;
                                         * Rider_SetAttackId sets id from the state row's atk_id) */
    RdStateCallbacks cb;                /* 0x07B4: the action state's callbacks (Rider_ActionStateChange) */
    /* more per-state callbacks, each run by one rider gobj proc (rider.c): think by Rider_Think (proc 0), trigger_cb
     * by Rider_TriggerThink (proc 7), attack_cb by Rider_AttackThink (proc 8), var_late_cb by Rider_UpdatePrevPos
     * (proc 21) and hitlag_cb by Rider_Phys (proc 4) instead of cb.phys while in_hitlag is set. */
    RdWorkFn think;                     /* 0x07CC: the state's proc-0 hook: Rider_Think runs it last, after the accel clear and Rider_UpdateHitlagTimer (=
                                         *  WnWork.think in wnThink, VcWork.think in vcThink) */
    RdWorkFn trigger_cb;                /* 0x07D0: the state's proc-7 hook: Rider_TriggerThink (the TriggerThink slot,
                                         * as WnWork / ItWork / VcWork.trigger_cb) runs it first, then
                                         * RdKindDesc.trigger_cb; the ability states set their per-frame logic
                                         * (rdKirbyGordoPush_Throw, rdKirbyCrackerRun_Trigger) */
    RdWorkFn attack_cb;                      /* the state's proc-8 hook, run before RdKindDesc.attack: the inhale states try the inhale in it; 0x07D4 */
    RdWorkFn var_late_cb;                      /* 0x07D8 */
    RdWorkFn hitlag_cb;                 /* 0x07DC: Rider_Phys runs it instead of cb.phys and the vel / accel steps while in_hitlag (Melee Fighter::hitlag_cb); a
                                         *  state sets it (Rider_ApplySDI), Rider_ActionStateChange's reset clears it
                                         *  */
    RdWorkFn var_clear_charge_cb;       /* 0x07E0: fn_Rider_SetPlasmaIdleSpark's third argument (rdKirbyCopyPlasma_Init passes fn_rdKirbyCopyPlasma_ClearCharge;
                                         * Rider_InitState clears it); not read in the rider code */
    /* the damage hooks run by Rider_RunDamageCallbacks (the hit taken: Rider_StartMachineDamage before
     * Rider_EnterDamageState) and the interrupt hooks run by Rider_RunInterruptCallbacks (forced exits: fall death,
     * get off / on star, ...). state_* are set by a state's Enter and cleared by Rider_ActionStateChange; ability_* by
     * a copy ability's apply (rdKirbyCopySword_Init sword) and cleared by its removal (rdKirbyCopyShuffle_OnInterrupt).
     * */
    RdDamageFn state_on_damage;         /* 0x07E4 */
    RdDamageFn ability_on_damage;       /* 0x07E8 */
    RdWorkFn ability_on_recover;        /* 0x07EC: a copy ability's on_damage hook stores its resume hook here (Fire
                                         * rdKirbyCopyFire_OnDamage, Wheel rdKirbyCopyWheel_OnDamage, Sword
                                         * rdKirbyCopySword_OnDamage, Spike rdKirbyCopyNeedle_OnDamage, Ice
                                         * rdKirbyCopyFreeze_OnDamage); Rider_RunAbilityOnRecover runs and clears it
                                         * when the damage / ice / sleep state ends (rdDamage_Anim, rdDamageIce_Break,
                                         * rdDamageSpin_End, rdSleepEnd_Anim) */
    /* run by Rider_DmgApply (gobj proc 10) when coll's dealt.max_dealt is nonzero (deal_dmg_cb, with &dealt) or
     * its detect_owner is set (hurtbox_detect_cb, with its address) */
    void (*deal_dmg_cb)(struct RdWork* p, struct HitDealt* dealt); /* 0x07F0: the rider dealt damage (dealt.max_dealt; Melee
                                         *  Fighter::deal_dmg_cb, run in the same branch of the hit chain); = VcWork.deal_dmg_cb */
    void (*hurtbox_detect_cb)(struct RdWork* p, struct HSD_GObj** owner); /* 0x07F4: no damage either way but HitObject.detect_owner was set (Melee
                                         *  Fighter::hurtbox_detect_cb, the chain's last branch on unk_gobj); = VcWork / WnWork.hurtbox_detect_cb */
    RdWorkFn state_on_interrupt;        /* 0x07F8 */
    RdWorkFn ability_on_interrupt;      /* 0x07FC */
    RdWorkFn pre_hitlag_cb;             /* 0x0800: run by Rider_EnterHitlag when it sets in_hitlag (= VcWork / WnWork pre_hitlag_cb; Melee
                                         *  Fighter::pre_hitlag_cb, run as x2219_b5 is set) */
    RdWorkFn post_hitlag_cb;            /* 0x0804: run by Rider_ExitHitlag when it clears in_hitlag (Melee
                                         * post_hitlag_cb); both set by rdKirbySwordAttack2_Enter /
                                         * rdDededeHammerAttack1_Enter / rdMetaKnightSwordAttack1_Enter /
                                         * rdMetaKnightSwordAttack2_Anim */
    u32 cmd_vars[4];                    /* 0x0808: the anim-script variables: RiderScript_SetVariable stores the command's value in cmd_vars[idx] (Melee
                                         *  ftAction's set_cmd_var -> Fighter::cmd_vars); the states poll and clear
                                         *  them. u32 (cmplwi tests; [0] set from a u32 table value) */
    ScriptSignals script_signals;       /* 0x0818: cleared as one word at spawn (Rider_InitState); set by the script commands RiderScript_SetFireSignal / RiderScript_SetSignal */
    f32 script_timer;                   /* 0x081C: the script timer when the frame command RiderScript_SetSignal ran with arg 0 (it sets frame_signal
                                         *  with it), as ItWork.script_timer / VcWork / WnWork / EmWork.script_timer */
    /* 0x0820 */
    u8 no_hit_coll : 1;                 /* 0x80: Rider_UpdateHitColl does nothing while set (or ko_no_hit_coll), other riders' bumps skip it
                                         *  (Rider_CheckRiderBump): set by the board / select / wait / death-return /
                                         *  get-off fall-death enters, cleared by Rider_ActionStateChange (=
                                         *  VcWork.no_hit_coll) */
    u8 ko_no_hit_coll : 1;              /* 0x40: in Destruction Derby the KO'd rider takes and gives no more hits: set by Rider_UpdateKoTimer when ko_timer
                                         *  runs out, cleared at the death return; tested with no_hit_coll */
    u8 var_saved_input_used : 1;        /* 0x20: Rider_InputThink took the saved input (saved_nml_*) over as last frame's; cleared when the input is saved again
                                         *  (var_save_input) and by Rider_ClearAllInput */
    u8 var_save_input : 1;              /* 0x10: Rider_InputThink moves the input into saved_nml_* / saved_button and clears it while set; no setter in C */
    u8 b08 : 1;                         /* only cleared (Rider_InitState) */
    u8 charging : 1;                    /* 0x04: set only by the charge enters (rdKirbyPushStart_EnterAtStart, rdKirbyPush_EnterAtStart,
                                         *  rdKirbyPushStart_Enter, rdKirbyPush_Enter), cleared by
                                         *  Rider_ActionStateChange (as VcWork.charging) */
    u8 disp_group_dirty : 1;            /* 0x02: a display group changed or was requested: set by Rider_RequestDisplayGroup (req) and Rider_SetDisplayGroupState
                                         *  (cur), cleared by Rider_ApplyDirtyDisplayGroups /
                                         *  Rider_ResetDisplayGroupStates; Rider_ActionStateChange re-applies while set
                                         *  (= VcWork's) */
    u8 tex_locked : 1;                  /* 0x01: no texture-slot change while set: RiderKirby_SetFaceTexture returns, RiderKirby_SetMaterialColorAndUpdate /
                                         *  RiderKirby_ApplyModelTexture skip the anim; Dedede's turn face
                                         *  (rdDedede_UpdateFace) clears it around its own RiderKirby_SetFaceTexture and
                                         *  sets it after unless the face is the straight one; cleared by Rider_ActionStateChange */
    /* 0x0821 */
    u8 tex_dirty : 1;                   /* 0x80: a texture slot changed or was requested (RiderKirby_SetFaceTexture, RiderKirby_SetMaterialColor /
                                         *  SetMaterialColorAndUpdate); Rider_ActionStateChange runs
                                         *  RiderKirby_ApplyModelTexture while set (unless flags & 4), which clears it
                                         *  (as disp_group_dirty) */
    u8 in_view : 1;                     /* 0x40: the GX pass 3 camera test (Rider_IsInView: the owner's own cobj, else lbcamera_IsSphereVisible); the draw
                                         *  passes skip the rider and its shadow while clear (= VcWork / ItWork / EmWork
                                         *  / WnWork in_view) */
    u8 state_hidden : 1;                /* 0x20: the rider is not drawn in this state (Rider_IsHidden): set by rdWait_Enter, cleared by every
                                         *  Rider_ActionStateChange */
    u8 hidden : 1;                      /* 0x10: the rider is not drawn (Rider_IsHidden) until it is cleared: set for the Wheel copy (rdKirbyCopyWheel_Init) and
                                         *  by rdGetOffFallDeathWait_Enter */
    u8 damaged : 1;                     /* 0x08: in the damaged period: set by the damage entries (Rider_EnterDamageState, rdGetOffDamage_EnterState /
                                         *  rdgetoffdamage.c's damage2) right before Rider_DamageStart, cleared where it ends
                                         *  (rdDamage_Anim, rdDamageIce_Input, rdSleep_Input, rdDamageSpin_Anim,
                                         *  rdGetOffDamage_UpdateTimer / rdGetOffDamage_Anim when damage_timer runs out,
                                         *  then Rider_DamageEnd); rdGetOffDamage_Anim waits for it (= VcWork.damaged)
                                         *  */
    u8 in_hitlag : 1;                   /* 0x04: the rider is frozen in hitlag: set by Rider_EnterHitlag (runs pre_hitlag_cb), cleared by Rider_ExitHitlag
                                         *  (post_hitlag_cb, clears the whole set); while set the anim proc only moves
                                         *  hitlag_shake_jobj (Rider_UpdateHitlagShake) and Rider_Phys runs hitlag_cb
                                         *  (Melee Fighter x2219_b5) */
    u8 linked_hitlag : 1;               /* 0x02: Rider_UpdateHitlag: the machine's (Rider_IsMachineHitlag) or copy ability's (Rider_IsAbilityHitlag) hitlag;
                                         *  with hitlag it decides in_hitlag */
    u8 linked_hitlag_victim : 1;         /* 0x01: Rider_UpdateHitlag: the machine's / ability's hitlag_victim (Rider_IsMachineHitlagVictim /
                                         *  Rider_IsAbilityHitlagVictim); Rider_IsHitlagVictim */
    /* 0x0822 */
    u8 hitlag : 1;                      /* 0x80: own hitlag timer running: set by Rider_SetHitlag with hitlag_frames (Rider_DmgApply, a hit dealt or taken),
                                         *  cleared when it counts out (Rider_UpdateHitlagTimer) or by Rider_ExitHitlag
                                         *  */
    u8 hitlag_victim : 1;               /* 0x40: set with hitlag when the hit was taken (Rider_DmgApply's flag: damage amount nonzero); while set
                                         *  Rider_IsHitlagVictim keeps the pad input from being read (Rider_InputThink)
                                         *  */
    u8 no_hitlag : 1;                   /* 0x20: blocks new hitlag (Rider_SetHitlag returns, Rider_UpdateHitlag ignores the machine / ability): set by
                                         *  Rider_DisableHitlag (with the machine's no_hitlag) and
                                         *  Rider_EnterLegendaryAssembly, cleared by Rider_EnableHitlag */
    u8 show_keylever : 1;               /* 0x10: the HUD key lever (the mash prompt) is up: set by the mash states'
                                         *  enters (DamageIce rdDamageIce_Start / rdDamageIce_Continue, rdSleep_Enter,
                                         *  Rider_StartSleep) and while the Plasma copy charges (rdKirbyCopyPlasma_Init,
                                         *  rdKirbyCopyPlasma_Input), cleared when they break out (rdDamageIce_Break,
                                         *  rdGetOffDamageIce_Break), at the Plasma pickup and shot
                                         *  (rdKirbyPlasmaGet_Enter, rdKirbyPlasmaShoot_CheckEnter) and by every
                                         *  Rider_ActionStateChange; RiderGObj_IsShowKeylever
                                         *  -> plIsShowKeylever feeds ifKeyLeverThink / ifCityStatsThink (IfData
                                         *  keylever_shown) */
    u8 spring_overstretched : 1;        /* 0x08: the aux joint spring went past spring_stretch_max: downward motion is ignored (as with has_wings) until it
                                         *  swings back through rest */
    u8 has_wings : 1;                   /* 0x04: the rider has wings: set by the Wing copy (rdKirbyWingGet_Enter) and for Meta Knight
                                         *  (fn_rdMetaKnight_LoadModel), cleared when the Wing copy ends
                                         *  (rdKirbyCopyWing_OnInterrupt, rdKirbyCopyWing_Remove);
                                         *  Rider_UpdateSpring ignores downward pushes while set */
    u8 var_untargetable : 1;         /* 0x02: the guided weapons do not take the rider as a target; cleared by every state change */
    u8 no_bump : 1;                     /* 0x01: the rider's trigger is left out of the rider / machine bumps (Rider_CheckRiderBump skips it on both sides,
                                         *  Rider_CheckMachineBump returns) and not drawn (Rider_GX): set while getting
                                         *  on / off a star (rdKirbyGetOff_Enter, rdKirbyGetOn_Enter / _Anim), in the
                                         *  get-off damage (Rider_StartGetOffDamage) and its fall and down bound, at the KO (Rider_DieOnMachine), after a
                                         *  star landed on out of jumps (Rider_CheckMachineBump's attr star_bump_frames countdown);
                                         *  cleared by every state change (Rider_ActionStateChange), rdKirbyWkLanding_Enter,
                                         *  Rider_InitHitTrigger, Rider_UnlinkBoardingMachine */
    /* 0x0823 (cleared by Rider_ActionStateChange) */
    u8 var_state_no_marker : 1;         /* 0x80: cleared on every state change (Rider_ActionStateChange); as the next one */
    u8 var_no_marker : 1;               /* 0x40: cleared at the spawn; RiderGObj_IsMarkerVisible is true only while both are clear */
    u8 hidden_by_machine : 1;           /* 0x20: the machine's rider_hidden (Rider_UpdateHiddenByMachine copies MachineGObj_IsRiderHidden while aboard, else 0);
                                         *  one of Rider_IsHidden's reasons not to draw the model (Rider_GX) */
    u8 ground_found : 1;                /* 0x10: the env sphere found ground this frame (set with the ground_* block by Rider_AirEnvColl / Rider_GroundEnvColl /
                                         *  Rider_ProbeGround; cleared by Rider_EnvColl and Rider_SetAirborne);
                                         *  Rider_IsGroundFound returns it, Rider_AirColl lands on it */
    u8 fall_death : 1;                  /* 0x08: set by rdGetOffFallDeath(Wait)_Enter and the per-character
                                           states entered when the machine falls (rdKirbyFallDeath_Enter on MachineGObj_IsFallDeath) */
    u8 rebirth : 1;                     /* 0x04: the rider is reborn: set by rdKirbyWkRebirth_Enter (plGetRebirthReq while on foot: respawn point,
                                         *  plSetRebirthReq(0)) and rdRebirth_Enter (the kind's rebirth_enter hook, run when the
                                         *  machine's rebirth is seen in *FallDeath_Anim, or by Rider_StartDerbyRebirth);
                                         *  while set the *FallDeath_CheckEnter tests do not enter fall death (= VcWork
                                         *  rebirth) */
    u8 sleeping : 1;                    /* 0x02: set by rdSleep_Enter, rdSleepEnd_Enter, rdKirbyCpSleep_Enter, rdKirbyWkSleep_Enter */
    u8 unable_ability : 1;              /* 0x01: Rider_CheckUnableAbility returns it; set by the damage / down / sleep
                                         *  enters (Rider_EnterDamageState, rdGetOffDamage_EnterState,
                                         *  rdGetOffDown*_Enter, rdSleep*_Enter, ..), cleared by
                                         *  Rider_ActionStateChange */
    /* 0x0824 */
    u8 damage_ice : 1;                  /* 0x80: in the DamageIce / GetOff_DamageIce state: set by their enters (rdDamageIce_Start / rdDamageIce_Continue
                                         *  from Rider_EnterDamageState for state 12, rdGetOffDamageIce_Start /
                                         *  rdGetOffDamageIce_Continue for 0x13), cleared by Rider_ActionStateChange;
                                         *  Rider_EnterDamageState reads it before the change: a new ice hit while
                                         *  frozen keeps the effect (rdDamageIce_Continue) */
    u8 damage_spin : 1;                 /* 0x40: the same for DamageSpin / GetOff_DamageSpin (rdDamageSpin_Start / rdDamageSpin_Continue for state 9,
                                         *  rdGetOffDamageSpin_Start / rdGetOffDamageSpin_Continue for 0x10) */
    u8 free_ability_gobj : 1;           /* 0x20: the copy ability's interrupt frees ability_gobj at once instead of letting it fade
                                         *  (rdKirbyCopyFire_OnInterrupt): set by Rider_SetFreeAbilityGObj at a KO
                                         *  and a get-off */
    u8 in_visual_scene : 1;             /* 0x10: in the legendary-machine visual scene: set by rdKirbyVisualScene_Enter (which moves the GObj to p-link 0x20),
                                         *  cleared by Rider_ActionStateChange; dbRiderInfoPrint lists a p-link 0x20
                                         *  rider only while set */
    u8 var_in_heal_zone : 1;                /* 0x08: in the City's healing yaku (grGetLighthouseHeal gives a machine HP there): Rider_UpdateHealZoneCamFlash runs the
                                         *  camera effect 0x12 (Rider_ApplyCamFlash) meanwhile */
    u8 var_in_ufo_volume : 1;               /* 0x04: inside the City event UFO's volume (grIsPointInUFO): Rider_UpdateUfoCamFlash runs the camera effect 0x13
                                         *  (Rider_ApplyCamFlash) meanwhile */
    u8 : 1;
    u8 no_shadow : 1; /* 0x01: keeps the simple shadow off; cleared by every state change */
    /* 0x0825 */
    u8 shadow_active : 1;               /* 0x80: the simple-shadow volume has a floor under it this frame (set by Rider_UpdateShadowActive unless no_shadow /
                                         *  aboard / draw_switch.no_shadow, cleared when Rider_UpdateShadowSizeAndVis finds no
                                         *  face, and by Rider_CreateShadow); Rider_UpdateSimpleShadowRender shows it
                                         *  while set and in_view (= EmWork / VcWork / ItWork shadow_active) */
    u8 race_started : 1;                /* 0x40: set at the countdown's GO (gmracecommon phase 3 -> plStartRace -> RiderGObj_StartRace, with the machine's
                                         *  MachineGObj_StartRace); gates the get-off hold (Rider_CheckGetOffInput),
                                         *  the machine stat sync (Rider_UpdateRaceStats) and the CPU stuck / charge
                                         *  checks (cpu.c) */
    u8 var_block_copy_pickup : 1;         /* 0x20: blocks the copy-ability item pickup */
    u8 no_copy_pickup : 1;              /* 0x10: the rider kind takes no copy-ability item (Rider_CanPickUpCopy): set for Dedede and Meta Knight by their
                                         *  load_model */
    u8 var_block_powerup_pickup : 1;         /* 0x08: blocks the power-up item pickup */
    u8 no_powerup_pickup : 1;           /* 0x04: the same for the power-up items (Rider_CanPickUpPowerup) */
    u8 copy_shuffle : 1;                /* 0x02: the copy shuffle (the roulette) runs: set by rdKirbyCopyShuffle_Init, cleared by its OnDamage / OnInterrupt,
                                         *  the A press (rdKirby_TakeCopyShuffleAbility) and the run-out
                                         *  (Rider_FinishCopyShuffle); no new shuffle (Rider_CanStartCopyShuffle),
                                         *  push start (rdkirbypushstart.c) or pickups (Rider_CanPickUpCopy /
                                         *  Rider_CanPickUpPowerup) while set */
    u8 no_copy_shuffle : 1;             /* 0x01: the same for the copy shuffle (Rider_CanStartCopyShuffle); it also blocks the two pickups */
    /* 0x0826 */
    u8 coll_desc_dirty : 1;             /* 0x80: Rider_ActionStateChange re-points the hit object's segments at the parts (Rider_RefreshCollisionSegments, which
                                         *  clears it) while set; cleared at spawn */
    u8 ko : 1;                          /* 0x40: the machine was knocked out under the rider: set only by
                                         *  Rider_DieOnMachine (Rider_CheckToDieOnMachine on Rider_IsMachineKO: HP 0,
                                         *  the KO count plSetRiderKONum + 1, patches dropped), cleared by
                                         *  Rider_GiveRebirthMachine (rdDeathReturn_Anim) and rdKirbyGetOn_End;
                                         *  Destruction Derby counts mv.co.ko_timer down from it (Rider_UpdateKoTimer),
                                         *  the Wheel / Wing removals do not give the replaced machine back while set */
    u8 model2_visible : 1;              /* 0x20: set when the second model is loaded (Rider_LoadSecondModel), cleared at spawn; fn_rdKirby_GX draws
                                         *  model2_root while set */
    u8 colanim_on_machine : 1;          /* 0x10: Rider_ResolveTopColAnim resolved the colour anim on the machine (vcResolveColAnim) instead of the rider;
                                         *  Rider_ClearResolvedColAnim clears the current light context there and this
                                         *  flag */
    u8 free_move : 1;                   /* 0x08: set by rdFreeMove_Enter, cleared on every action change; a CPU player reads the pad instead of its CPU input
                                         *  while set (Rider_InputThink) */
    u8 is_demo : 1;                     /* 0x04: a demo player's rider (RdDesc.is_demo): always display channel 0 (Rider_UsesFullDetail), no get- off
                                         *  (can_get_off) */
    u8 is_boss : 1;                     /* 0x02: the VS King Dedede boss (RdDesc.is_boss): Dedede takes his second swing motion set, full_detail and the low-HP
                                         *  glows */
    u8 can_get_off : 1;                 /* 0x01: Kirby may get off the machine: set at spawn (Rider_InitState) when is_demo is clear and
                                         *  Rider_IsInCity (the City Trial rule); rdKirbyGetOff_CheckEnter /
                                         *  rdKirby_CanWalk take A then, Rider_LeaveMachine dismounts
                                         *  (rdKirby_GetOffMachine) instead of Rider_ExitMachine */
    /* 0x0827 */
    u8 attack_effect_stop : 1;          /* 0x80: set by the sword / hammer attacks' pre_hitlag_cb (rdKirbySwordAttack_PreHitlag,
                                         *  rdDededeHammerAttack_PreHitlag, rdMetaKnightSwordAttack_PreHitlag); their
                                         *  PostColl (Rider_StopAttackEffect) then holds attack_effect's anim and
                                         *  clears the flag */
    u8 full_detail : 1;                 /* 0x40: always display channel 0 (Rider_UsesFullDetail): set for the boss by rdDedede_Create; as
                                         *  VcWork.full_detail */
    u8 : 6;
    HitCapsule motion_capsule;                    /* 0x0828: the rider's motion capsule (Rider_ActivateHitSlot / collision_UpdateMotionDescFromModel) */
    RdKindVars kv;                      /* 0x08F0: per rider kind (RdKindVars: kv.kirby, kv.dedede, kv.metaknight) */
    s32 wheel_slot;                     /* 0x099C: the copy wheel's current slot in kinds (-1 = no wheel; Rider_GetCopyShuffleKind) */
    s32 wheel_step_timer;               /* 0x09A0: frames to the next slot (attr.kirby->wheel_step_time; rdKirbyCopyShuffle_Tick) */
    s32 wheel_timer;                    /* 0x09A4: frames the wheel still spins (attr.kirby->wheel_time; Rider_FinishCopyShuffle stops it at 0) */
    s32 wheel_sfx_timer;                /* 0x09A8: slots to the next tick sound 0x2004B (attr.kirby->wheel_sfx_steps) */
    s32 kind_count;                           /* 0x09AC: the random-ability roulette's kind count (rdKirbyCopyShuffle_KindTable[i].n: 11 or 29) */
    s32* kinds;                          /* 0x09B0: its kind list (rdKirbyCopyShuffle_KindTable[i].kinds; Rider_GetCopyShuffleKind) */
    Vec3 dismount_pos;                  /* 0x09B4: pos when Kirby got off (rdKirby_GetOffMachine); Rider_UpdateAwayFromDismount measures the walk away from it */
    /* 0x09C0 */
    u8 away_from_dismount : 1;          /* 0x80: Kirby walked attr remount_dist from dismount_pos (Rider_UpdateAwayFromDismount, the on-foot post-colls; cleared
                                         *  by the dismount rdKirby_GetOffMachine); fn_Rider_CanKirbyBoardMachine's
                                         *  get-on test needs it (Rider_CanRemount, with can_get_off) */
    u8 jump_queued : 1;                 /* 0x40: A pressed during the landing (rdKirbyWkLanding_Input); the jump follows when land_jump_timer runs out; cleared
                                         *  at the landing (Rider_ResetJumps) */
    u8 : 6;
    u8 pad9C1[0x9C4 - 0x9C1];
    s32 land_jump_timer;                /* 0x09C4: attr land_jump_delay at the landing (Rider_ResetJumps); counts down
                                         * once jump_queued, the jump at 0 (rdKirbyWkLanding_Input) */
    s32 jumps_used;                     /* 0x09C8: rdKirbyWkFly_Enter ++, Rider_ResetJumps resets it */
    /* 0x09CC */
    u8 full_jump : 1;                   /* 0x80: set by the landing (Rider_ResetJumps) and rdKirbySquat_Enter, cleared when A is let go in the squat or the land
                                         *  jump; rdKirbyJump_Enter jumps with attr full_jump_vel (else short_hop_vel,
                                         *  anim from frame 8) */
    u8 : 7;
    u8 pad9CD[0x9D0 - 0x9CD];
    u32 star_bump_id;                   /* 0x09D0: the star (gobj, as an id) Kirby last bumped while airborne (Rider_CheckMachineBump's checkHold; 0 at Rider_ResetJumps) */
    s32 star_bump_timer;                /* 0x09D4: attr star_bump_frames when a new star is bumped / at the landing;
                                         * counts down per bump frame once every jump is used, at 0 no_bump is set
                                         * (Rider_CheckMachineBump) */
    union {                             /* 0x09D8: per action: */
        s32 walk_tier;                  /* the walk / dash speed tier, the motion row (rdKirbyWalk_Enter: Rider_GetWalkTier;
                                         *  rdKirbyWalk_MotionTable / rdKirbyDash_MotionTable[walk_tier + lean], rdKirbyWalk_FrameTable) */
        s32 action_timer;               /* a countdown: attr rebirth_frames (rdKirbyWkRebirth_Enter), jump_effect_delay
                                         *  (rdKirbyJump_Enter), the GetOn flight frames (rdKirbyGetOn_Anim) */
    };
    union {                             /* 0x09DC: per-action scratch: a Vec3 (rdKirbyGetOn_PostColl) or a countdown + */
        Vec3 sit_pos;                   /*         a word (rdKirbyDash_UpdateLeanTimer, rdKirbyDash_Input, rdKirbySwimDash_Input).
                                         * sit_pos: the machine's seat (MachineGObj_GetRiderSitPos) at
                                         * rdKirbyGetOn_Enter's flight start and each rdKirbyGetOn_PostColl, which moves pos by its change */
        struct {
            s32 lean_timer;             /* 0x09DC: attr lean_min_frames when a lean starts (and at the walk / dash enters), counted down; the lean may end only
                                         *  at 0 (rdkirbywalk.c, rdkirbydash.c) */
            struct {
                u8 lean : 2;            /* 0x09E0: 0 none, 1 / 2 the lean side (updateTurn: cross(vel, stick).y past attr lean_angle); the walk / dash anim
                                         *  column added to walk_tier; cleared at the walk / dash / swim enters */
                u8 : 6;
            };
            u8 pad9E1[3];
            s32 dash_timer;             /* 0x09E4: attr dash_min_frames at the dash / swim-dash enters, counted down; the Walk / Swim CheckEnter may end the
                                         *  dash only at 0 */
        };
    };
    s32 swim_ripple_timer;              /* 0x09E8: counts down to the next swim ripple (rdKirbySwim_UpdateRipple; attr swim_ripple_interval) */
    u8 pad9EC[0x9F0 - 0x9EC];
    RdAbilityVars ability;              /* 0x09F0: per copy-ability state (RdAbilityVars) */
    RdActVars act;                      /* 0x0A20: per-action state of the actions 0x43..0x52 (RdActVars) */
    /* 0x0A30: Kirby's motion-set and ability bits (fn_rdKirby_LoadModel clears all but hat_loaded) */
    u8 hat_loaded : 1;                  /* 0x80: set by every copy-ability hat load (rdKirbyCopy<X>_LoadHat); fn_rdKirby_GX draws the hat only while set */
    u8 copy_motions : 1;                /* 0x40: Rider_SetCopyKind's flag (1 for the hat abilities, 0 for Wheel / Sleep), cleared when the ability ends
                                         *  (Rider_ClearCopyKind); rdKirby_GetMotionId maps the action's motion to the
                                         *  copy-ability rows while set (no idle wave, rdKirbyRun2_CheckEnter) */
    u8 inhaling : 1;                    /* 0x20: set by rdKirbyDrawStart_Enter / rdKirbyDraw_Enter, cleared on every action change (rdKirby_OnStateChange, the
                                         *  kind's on_state_change hook); rdKirby_DebugDraw draws the inhale
                                         *  axes while set (dbRiderDrawInhaleAxes) */
    u8 wing : 1;                        /* 0x10: the Wing ability (copy kind 10: Rider_SetCopyKind), cleared by Rider_ClearCopyKind; its motion rows
                                         *  (rdKirby_GetMotionId) and the run / fly / push variants */
    u8 on_bike : 1;                     /* 0x08: Kirby rides a machine whose is_bike is 1 (Rider_UpdateOnBike at boarding, cleared by Rider_ClearOnBike at the
                                         *  exit); rdKirby_GetMotionId maps the motions to the bike rows */
    u8 wheel_spinning : 1;              /* 0x04: the copy wheel is spinning (rdKirbyCopyShuffle_Init starts it, the stop / A press / damage / interrupt paths
                                         *  clear it with wheel_slot -1); rdKirby_GetCopyShuffleKind returns the
                                         *  slot's ability only then; the CPU presses A while set */
    u8 : 2;
    u8 padA31[0xA38 - 0xA31];
    RdMoveVars mv;                      /* 0x0A38: per-action state (RdMoveVars) */
    u8 draw_cycle_a;                    /* 0x0A98: the first debug draw mode, as LbDbgState.draw_cycle_a (dbRiderDrawCycleA cycles it 0..5 and ors dbRiderDrawCycleAFlags[it] into dbg_draw_flags) */
    u8 padA99[0xA9A - 0xA99];
    u8 draw_cycle_b;                    /* 0x0A9A: the second debug draw mode, as LbDbgState.draw_cycle_b (dbRiderDrawCycleB cycles it 0..13 and ors dbRiderDrawCycleBFlags[it] into dbg_draw_flags) */
    u8 padA9B[0xA9C - 0xA9B];
    union {                             /* 0x0A9C: the debug draw flags (dbWeaponSetDrawFlags(gobj, dbg_draw_flags)) */
        u16 dbg_draw_flags;
        struct {
    /* the last bit skips Rider_UsesFullDetail in Rider_GX (display channel 0) */
            u8 : 7;
            u8 var_force_full_detail : 1;        /* 0x01: display channel 0 without the full-detail test */
            DrawSwitch draw_switch;     /* Rider_GX's draw switches */
        };
    };
    u8 padA9E[0xAA0 - 0xA9E];
} RdWork; /* size 0xAA0 */

/* the rider takes no hits: the KO in Destruction Derby, or no_hit_coll itself */
static inline BOOL rdIsHitCollOff(RdWork* p)
{
    if (p->ko_no_hit_coll || p->no_hit_coll) {
        return TRUE;
    }
    return FALSE;
}

#endif
