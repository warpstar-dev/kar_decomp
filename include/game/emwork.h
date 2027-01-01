#ifndef GAME_EMWORK_H
#define GAME_EMWORK_H

/*
 * The enemy work block: the user data of an enemy GObj (gobj + 0x2C; GObj class 0x15, user-data kind 0x15),
 * 0xBC0 bytes from the HSD_ObjAlloc pool enemy_alloc_data, zeroed by Enemy_Create (enemy.c, the enemy create) and
 * seeded by Enemy_InitWork from the spawn description.  refs/kar_wj calls it EmAnim; the HAL string in
 * emcamera.c says "Enemy_Struct".  The kind's own data (`data`, emGetKindData(kind)) and the per-kind work
 * (`kind_work`, pool enemy_kind_work_alloc_data) are separate blocks.
 * field types come from every accessor-macro / raw access in the em units 0x801FB488..0x8021EFD8; names only where the code (or refs/kar_wj) says what a field
 * is, the rest keep their offset (xNNN).  0x5D4..0x887 is one block (Enemy_Create clears it alone): EmPass.
 * The tail 0xB48..0xBB7 is per enemy kind (empass.c; 0xBBB is common again): `kind_tail` holds one struct per group of units that
 * agree on it (kNNNNNNNN = the group's first unit).
 * the kind behind each group comes from the DOL (the per-kind records
 * emKindDescTable[kind] = state table + create hooks).  Kinds N, N+24 (and N+48, which shares N+24's record)
 * sit next to each other in .text and share a tail where both use one; a member is never used by another kind.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/flagbits.h"
#include "game/sfxid.h"
#include "game/hitcoll.h"
#include "game/lbarchive.h"
#include "game/lbcolanim.h"
#include "game/lbarealight.h"
#include "game/grcoursespline.h"

struct EfObj;

/*
 * enemy kinds, EmWork.kind / EmSpawnDesc.kind (< 0x4F, emKindDescTable[kind]). Words: the debug enemy
 * page's name table in DbCommon.dat (root "dbLoadCommonData" R8, printed as names[kind]),
 * upper-cased with the label's '_' kept; "----(Name)" entries (kinds the debug page does not spawn) give the name in
 * the brackets. Order checked against the kind records (emBroom_Create 0, emBront_Create 2,
 * emScarfy_Create 4 .. emDee_Create 23, kinds N / N+24 / N+48 in one group), the spawners: Cappy creates kind 7
 * (CappyHat, emcappy.c), Dayl kind 0x13 (Codayl, emdayl.c), grEventTac_Active 0x4C, grEventDynaBlade_Active 0x4D, the meteor
 * event 0x4E (greventmeteor.c), and EmSpawnDesc.spawn_param's 0x48..0x4A (the Vcl_* riders).
 */
typedef enum EmKind {
    EMKIND_BROOM = 0x00, /* 0x00 */
    EMKIND_BROOMDOWN,
    EMKIND_BRONT,
    EMKIND_BRONTSTAY,
    EMKIND_SCARFY, /* 0x04 */
    EMKIND_SWORD,
    EMKIND_CAPPY,
    EMKIND_CAPPYHAT, /* label "----(CappyHat)" */
    EMKIND_WHEELIE, /* 0x08 */
    EMKIND_ELEPHANT,
    EMKIND_NODDY,
    EMKIND_CHILLY,
    EMKIND_FLAPPY, /* 0x0C */
    EMKIND_PLASMA,
    EMKIND_GORDO,
    EMKIND_BOMBBONE,
    EMKIND_PICHICRI, /* 0x10 */
    EMKIND_PICHICRI_R,
    EMKIND_DAYL,
    EMKIND_CODAYL, /* label "----(Codayl)" */
    EMKIND_SHATURN, /* 0x14 */
    EMKIND_WALKY,
    EMKIND_DEETRUCK,
    EMKIND_DEE,
    EMKIND_BROOM_ST, /* 0x18 */
    EMKIND_BROOMDOWN_ST,
    EMKIND_BRONT_ST,
    EMKIND_BRONTSTAY_ST,
    EMKIND_SCARFY_ST, /* 0x1C */
    EMKIND_SWORD_ST,
    EMKIND_CAPPY_ST,
    EMKIND_CAPPYHAT_ST, /* label "----(CappyHat_St)" */
    EMKIND_WHEELIE_ST, /* 0x20 */
    EMKIND_ELEPHANT_ST,
    EMKIND_NODDY_ST,
    EMKIND_CHILLY_ST,
    EMKIND_FLAPPY_ST, /* 0x24 */
    EMKIND_PLASMA_ST,
    EMKIND_GORDO_ST,
    EMKIND_BOMBBONE_ST,
    EMKIND_PICHICRI_ST, /* 0x28 */
    EMKIND_PICHICRIR_ST,
    EMKIND_DAYL_ST,
    EMKIND_CODAYL_ST, /* label "----(Codayl_St)" */
    EMKIND_SHATURN_ST, /* 0x2C */
    EMKIND_WALKY_ST,
    EMKIND_DEETRUCK_ST,
    EMKIND_DEE_ST,
    EMKIND_BROOM_ST2, /* 0x30 */
    EMKIND_BROOMDOWN_ST2,
    EMKIND_BRONT_ST2,
    EMKIND_BRONTSTAY_ST2,
    EMKIND_SCARFY_ST2, /* 0x34 */
    EMKIND_SWORD_ST2,
    EMKIND_CAPPY_ST2,
    EMKIND_CAPPYHAT_ST2, /* label "----(CappyHat_St2)" */
    EMKIND_WHEELIE_ST2, /* 0x38 */
    EMKIND_ELEPHANT_ST2,
    EMKIND_NODDY_ST2,
    EMKIND_CHILLY_ST2,
    EMKIND_FLAPPY_ST2, /* 0x3C */
    EMKIND_PLASMA_ST2,
    EMKIND_GORDO_ST2,
    EMKIND_BOMBBONE_ST2,
    EMKIND_PICHICRI_ST2, /* 0x40 */
    EMKIND_PICHICRIR_ST2,
    EMKIND_DAYL_ST2,
    EMKIND_CODAYL_ST2, /* label "----(Codayl_St2)" */
    EMKIND_SHATURN_ST2, /* 0x44 */
    EMKIND_WALKY_ST2,
    EMKIND_DEETRUCK_ST2,
    EMKIND_DEE_ST2,
    EMKIND_VCL_BROOM, /* 0x48, label "----(Vcl_Broom)" */
    EMKIND_VCL_SWORD, /* label "----(Vcl_Sword)" */
    EMKIND_VCL_DEETRUCK, /* label "----(Vcl_DeeTruck)" */
    EMKIND_YAKU_GORDO,
    EMKIND_TAC, /* 0x4C */
    EMKIND_DYNA,
    EMKIND_METEO,
    EMKIND_NUM /* 0x4F */
} EmKind;

/* the kind groups of emscarfy.c / emsword.c (one struct per address range whose functions agree on the offsets and
 * access types; structural names). */
typedef struct EmTail_Broom {  /* kinds 0, 1 (create emBroom_Create) */
    s32 timer;                           /* 0x0B48: frames in state 0x10/0x11; past 300 the fall ends in the land state (fn_emBroomFall_Anim) and the land state in Enemy_EnterRemoved (fn_emBroomLand_Anim) */
} EmTail_Broom;

typedef struct EmTail_Scarfy {  /* emScarfy_OnFadeIn .. emScarfyStFlee_Enter: kinds 4, 28, 52 */
    s16 timer;                          /* 0x0B48: frames in state 0x11 (emScarfyChase_Anim: alt_model blinks while <= params blink_frames) */
    s16 state_frame;                    /* 0x0B4A: frames in state 0x11 (zeroed by emScarfyChase_Enter; past params chase_frames fn_emScarfyCountdown_Enter
                                         * starts state 0x12) and in state 0x13 (zeroed by emScarfyBomb_Enter; destroyed past 300, emScarfyBomb_Anim) */
    s16 phase;                          /* 0x0B4C: the step within the state, zeroed on entry: state 0x11
                                         * (emScarfyChase_Phys) 0 = keep pace, 1 = the player fell behind past params
                                         * var_lead_dist, attack (fn_emScarfyCountdown_Enter) once within
                                         * var_countdown_dist; state 0x12 (fn_emScarfyCountdown_Anim) counts finished
                                         * animation loops (EventActor_JObjCheck) */
    u16 alt_model;                      /* 0x0B4E: 0/1; emScarfy_UpdateModelDisp adds (alt_model & 1) * 3 to the lod column of its display table (lhz: u16) */
} EmTail_Scarfy;

typedef struct EmTail_Sword {  /* kind 5; fn_emSword_Resume, emSwordSpawn_Enter .. emSwordAttack_Anim (emsword.c,
                                   * Sword Knight: karchipelago enemy-ai-system.md, descriptor emSword_KindDesc) */
    s16 timer;                          /* 0x0B48: frames since the target lock (state 0x0F, up to params lock_frames) and in
                                         * state 0x10 (up to params attack_frames); zeroed by emSwordScan_Enter / emSwordChase_Enter */
    s16 state_frame;                    /* 0x0B4A: frames in state 0x0F (emSwordScan_Anim); no scan until past params scan_wait */
    s32 target;                         /* 0x0B4C: the locked player index (EnemyActor_PlayerAheadDist / EnemyActor_GetPlayerSideDist / Enemy_YawJointAtPlayer id); -1 = none */
    s16 behind[4];                      /* 0x0B50: last EnemyActor_PlayerAheadDist result per player (1 behind, 0 ahead, -1 no rider);
                                         * a player going from 1 to 0 within params range is locked (emSwordScan_Anim) */
    f32 aim_angle;                      /* 0x0B58: Enemy_YawJointAtPlayer's angle limit for joints[1]: 1 while seeking, +10 a frame up
                                         * to 180 in states 0x10 / 0x11 (emSwordChase_Anim, emSwordAttack_Anim) */
} EmTail_Sword;

typedef struct EmTail_Cappy {  /* kinds 6, 30, 54 (+ emCappy_TakeHat .. emCappy_OnCapture); emCappySpawn_Enter, emCappyWait_Enter, emCappyBare_Enter, emCappyWait_Anim, ... */
    s32 timer;                          /* 0x0B48: frames in state 15 (emCappyWait_Anim: >= params min_wait, then a chance% roll -> state 16);
                                         * state 16 reuses it as 0/1: joints[8] above 1.5 (emCappyLiftHat_Anim) */
    u8 padB4C[0xB4E - 0xB4C];
    s16 spawned;                        /* 0x0B4E: 1 once kind 7 was created at joints[8] (emCappy_TakeHat / emCappy_OnDamage) and in the bare / lose-hat states, 0 again from the wait enter of the state table with the hat; joints[8] hidden while set */
    f32 joint8_y;                       /* 0x0B50: joints[8]->translate.y this frame (the wait and lift-hat states) */
    f32 joint8_prev_y;                  /* 0x0B54: ... last frame (emCappy_TakeHat gives the spawn vel.y = joint8_y - joint8_prev_y) */
} EmTail_Cappy;

typedef struct EmTail_CappyHat {  /* kinds 7, 31, 55; emCappyHatFall_Enter, emCappyHatFall_Anim, emCappyHatFall_Phys, emCappyHat_Land, ... */
    s16 timer;                          /* 0x0B48 frames in state 0x0E; at params life_frames the enemy is removed (emCappyHatFall_Anim); landing sets 1000 */
    s16 landed;                         /* 0x0B4A counts landings (emCappyHat_Land, the Enemy_AirEnvColl ground callback); gravity stops once set */
    u8 padB4C[0xB4E - 0xB4C];
    s16 xB4E;                           /* 0x0B4E */
} EmTail_CappyHat;

typedef struct EmTail_Elephant {  /* kinds 9, 33, 57 (create emElephant_Create) */
    s32 timer;                          /* 0x0B48: frames in state 0x10 (zeroed when it starts; emElephantWalk_Anim: > params min_wait, then a chance% roll -> fn_emElephantAction_Enter) */
} EmTail_Elephant;

typedef struct EmTail_Gordo {  /* kinds 14, 38, 62 (create emGordo_Create, emGordoSt_Create) */
    s16 timer;                           /* 0x0B48: counts frames, or finished animation loops when params timer_per_frame is 0 (emGordoWait_Anim, emGordoStWait_Anim); at params roll_frames it restarts and roll_chance% starts the 0x10 state */
    s16 loops_left;                     /* 0x0B4A: the state-0x10 animation loops left (EventActor_JObjCheck): 3..6
                                         * (fn_emGordoFidget_Enter) or 0..3 (fn_emGordoStFidget_Enter) at the start; at
                                         * 0 the Gordo goes to state 0xF (fn_emGordoFidget_Anim,
                                         * fn_emGordoStFidget_Anim) */
} EmTail_Gordo;

typedef struct EmTail_Bombbone {  /* kinds 15, 39, 63 (create emBombbone_Create, emBombboneSt_Create) */
    s32 timer;                           /* 0x0B48: a frame counter; past 300 the GObj is freed (emBombboneBomb_Anim, emBombboneStBomb_Anim) */
    f32 wander_speed_step;              /* 0x0B4C: the idle_wander_speed step, 1 / params.wander_frames (emBombboneSpawn_Enter,
                                         * emBombboneWalk_Enter); emBombboneWalk_Phys bounces it between 0.001 and 1 */
} EmTail_Bombbone;

typedef struct EmTail_Pichicri {  /* kinds 16, 17; emPichicri_Create, emPichicriCircle_Phys */
    f32 turn_deg;                       /* 0x0B48: degrees dir turns about up per frame (emPichicriCircle_Phys), from params.radius and
                                         * speed (emPichicri_Create; negated for kind 0x11) */
    f32 speed;                          /* 0x0B4C: attr.speed; emPichicriCircle_Phys scales the velocity to it */
} EmTail_Pichicri;

typedef struct EmTail_Dayl {  /* kinds 18, 42, 66 (create emDayl_Create, emDaylSt_Create) */
    s32 timer;                           /* 0x0B48: a frame counter; past 900 (18) / 600 (42) the GObj is freed */
} EmTail_Dayl;

typedef struct EmTail_Codayl {  /* kinds 19, 43, 67; emCodaylRise_Enter, emCodaylRise_Anim, emCodaylSwing_Enter, emCodaylSwing_Anim, ... */
    s16 timer;                          /* 0x0B48: frames in states 0x10 / 0x11 (zeroed when they start; past params
                                         * swing_frames / fall_frames they end: emCodaylSwing_Anim ->
                                         * emCodaylFall_Enter, emCodaylFall_Anim -> Enemy_EnterRemoved) */
    s16 countdown;                      /* 0x0B4A: frames left of the 0xF rise (emCodaylRise_Enter: rise_speed /
                                         * rise_decel) and of each 0x10 swing (swing_speed / swing_accel, doubled after
                                         * the first; accel flips at 0) */
} EmTail_Codayl;

typedef struct EmTail_Shaturn {  /* kind 20; emShaturn_Create */
    f32 side_speed;                     /* 0x0B48: added to pass.side every frame and negated at 0.05 / 0.95
                                         * (emShaturnMove_Phys); +-params side_speed at random (emShaturn_Create,
                                         * emShaturnMove_Enter); EmTail_Dee.side_speed's idiom */
} EmTail_Shaturn;

typedef struct EmTail_DeeTruck {  /* kind 22; emDeeTruckFall_Enter, emDeeTruckFall_Phys, emDeeTruckFall_Coll, emDeeTruckLand_Phys */
    s32 air_frames;                     /* 0x0B48: frames since it left the ground (0 on the jump, emDeeTruckFall_Enter
                                         * / emDeeTruckLand_Phys; counted by emDeeTruckFall_Phys); landing below params
                                         * min_air_frames runs on, else the 0x13 / 0x14 states */
} EmTail_DeeTruck;

typedef struct EmTail_Dee {  /* kind 23; emDeeSpawn_Enter, emDeeWait_Enter, emDeeWait_PostColl, emDeeNotice_Enter, ... */
    s16 triggered;                      /* 0x0B48: 1 once the turn has started (emDeeNotice_Enter), or when it starts
                                         * off the path (pass.side outside 0..1, emDeeSpawn_Enter); emDeeWait_PostColl
                                         * only looks for riders while 0 */
    s16 turn_frame;                     /* 0x0B4A: frames into the turn, up to params turn_frames (emDeeSideStep_Anim, fn_emDeeTurnBack_Anim) */
    f32 turn_target;                    /* 0x0B4C: the turn's end angle, -pi/2 or pi/2 by the path side (pass.side_target) */
    f32 turn_angle;                     /* 0x0B50: turn_target * turn_frame / turn_frames; dir is saved_dir rotated about up
                                         * by it (emDeeSideStep_PostColl) or by +-pi/2 minus it (fn_emDeeTurnBack_PostColl) */
    f32 side_speed;                     /* 0x0B54: across the path: pass.side += side_speed / pass.width (emDeeSideStep_Phys) */
    f32 side_accel;                     /* 0x0B58: added to side_speed each frame (+-params side_accel) */
    Vec3 saved_dir;                     /* 0x0B5C: dir at the spawn / when the side step began; restored by emDeeWait_Enter,
                                         * emDeeSideStep_PostColl and the turn back (fn_emDeeTurnBack_*) */
} EmTail_Dee;

typedef struct EmTail_Tac {  /* kind 76; emtac.c (emTacSpawn_Enter .. emTacDamage_Anim); emTacCircle_Phys and
                                   * emTacCircleStop_Phys circle around the point center (angle, step angle_step) */
    s16 hit_count;                      /* 0x0B48: hits taken (emTac_OnDamage, the damage hook), compared with params->count_limit
                                         * (EmTail_Dyna.hit_count's idiom) */
    s16 xB4A;                           /* 0x0B4A: write-only (HSD_Randi(2) at spawn) */
    Vec3 center;                        /* 0x0B4C: the circle's centre (the position on entry) */
    f32 angle;                          /* 0x0B58: wrapped to [0, 2 pi) */
    f32 angle_step;                     /* 0x0B5C: +/- per frame (random sign) */
    s16 frames;                         /* 0x0B60: counted by the collision hooks of the wait, circle, notice and run states, up to EmWork.spawn_param (EmTail_Dyna.frames) */
    s16 state_frame;                    /* 0x0B62: per-state counter: counts down from 8..12 in state 0x12 (emTacCircle_Anim), up from 0
                                         * in states 0x15 / 0x17 (the item drop and effect intervals) */
} EmTail_Tac;

typedef struct EmTail_Dyna {  /* kind 77 (create emDyna_Create .. DynaBlade_ThrowItems, states 0x0E..0x15) */
    Vec3 home_pos;                      /* 0x0B48: the position at the post-create hook (emDynaSpawn_Enter); .y is the
                                         * height emDynaDescend_Coll lands on and emDynaFlyAway_Coll / emDyna_UpdateShadowAt compare with */
    s16 hit_count;                      /* 0x0B54: hits taken (emDyna_OnDamage), compared with params->count_limit */
    s16 frames;                         /* 0x0B56: frames since the drop (emDynaDescend_Enter), up to EmWork.spawn_param */
    s16 var_stay_frames;                           /* 0x0B58: counts up to params->var_max_stay_frames */
    s16 xB5A;                           /* 0x0B5A: write-only */
    Vec3 joint_pos;                     /* 0x0B5C: joint 1's translate * scale (emDynaLeave_Anim), added to pos on exit */
    Vec3 joint_pos_prev;                /* 0x0B68: last frame's joint_pos */
    Vec3 joint_vel;                     /* 0x0B74: joint_pos - joint_pos_prev, the exit velocity */
    Vec3 joint_vel_prev;                /* 0x0B80: last frame's joint_vel */
    Vec3 joint_accel;                   /* 0x0B8C: joint_vel - joint_vel_prev */
    s16 state_frame;                    /* 0x0B98: frames in state 0x10 (the shock at 5, emDynaLand_Anim) */
    s16 exit_mode;                           /* 0x0B9A: the exit mode (0: Enemy_ApplyColAnim 0x1F) */
    struct LbAreaLight* area_light;           /* 0x0B9C: an area light (lbarealight_CreateLine, lbarealight.h type 2, made in the create emDyna_Create; lbarealight_FreeLine) */
    f32 volume_scale;                   /* 0x0BA0: emDyna_UpdateShadowAt: the volume's extents, -1 = out of range */
    f32 var_shadow_dist;                           /* 0x0BA4: emDyna_UpdateShadowAt; write-only */
    Vec3 var_shadow_pos;                          /* 0x0BA8: emDyna_UpdateShadowAt; write-only */
} EmTail_Dyna;

struct HSD_GObj;
typedef struct EmTail_Meteo {  /* kind 78 (emMeteo_Create .. emMeteo_ThrowItems) */
    s16 xB48;                           /* 0x0B48 */
    s16 timer;                          /* 0x0B4A: counts frames: 0..7 while falling (emMeteoFall_Coll plays
                                         * Enemy_RequestEffect at 2 and 6), up to params impact_frames in state 16
                                         * (emMeteoHit_Coll), xC + x10 in state 17 (emMeteoLanding_Anim); reset
                                         * per state */
    s16 in_bounds;                      /* 0x0B4C: set once the falling meteor enters the impact box (emMeteoFall_Coll:
                                         * XZ box + height limit), which turns its collision on; then the hit test runs;
                                         * 0 at the post-create hook */
    s16 sfx_played;                     /* 0x0B4E: set once pos.y drops below 400 and the falling sound 0x13001A played
                                         * (Enemy_PlaySFXWithVolume, emMeteoFall_Anim); 0 in Meteor_BehaviorInit */
    Vec3 start_pos;                          /* 0x0B50: the position at the post-create hook (emMeteoSpawn_Enter); Meteor_BehaviorInit / emMeteo_UpdateShadow measure from it */
    f32 height;                         /* 0x0B5C: the drop height (grEventMeteor_GetFallParam output): Meteor_BehaviorInit starts it height above start_pos
                                         * (along up when angled); emMeteo_UpdateShadow scales the shadow volume over 0.8 * height */
    u64 effect_key;                           /* 0x0B60: an effect key (efRequest / efIsEffectKeyActive, emmeteo.c) */
    Vec3 model_scale;                          /* 0x0B68: the model scale factors (emMeteoLandEffect_Think: JObj scale = model_scale * attr->effect_scale * scale * hold_scale) */
    struct LbAreaLight* area_light;           /* 0x0B74: an area light (lbarealight lbarealight_SetSpherePos / lbarealight_SetSphereRadius, emMeteo_UpdateShadow) */
    struct HSD_GObj* xB78;              /* 0x0B78: freed with HSD_GObjFree (emmeteo.c) */
} EmTail_Meteo;

struct EmWork;
struct MpColl; /* game/mpcoll.h */
struct HSD_GObj;
struct HSD_JObj;
/* an enemy state callback (EmStateCallbacks, the per-proc hooks of EmWork). */
typedef void (*EmWorkFn)(struct EmWork*);
/* EmWork.var_default_damage_cb / damage_cb, the damage hook: Enemy_DmgApply (the damage proc) runs damage_cb with the
 * HitObject's damage when the enemy was hit this frame, or EnemyKnockback_Default (the common knock-back) if damage_cb
 * is NULL; the kind creates set var_default_damage_cb and damage_cb to one function. */
typedef void (*EmDamageFn)(struct EmWork*, HitDamage* damage);

/* the four per-state callbacks Enemy_ActionStateChange copies from the state row into EmWork 0xAB8.  Each runs
 * from one of the enemy GObj procs Enemy_Create registers (enemy.c): anim from Enemy_AnimThink (proc 1, after the
 * animation update), phys from Enemy_PhysicsThink (proc 4, before velocity is added to pos), coll from Enemy_EnvColl
 * (proc 5) and postcoll from Enemy_PostColl (proc 6).  The rider registers Rider_Phys / Rider_EnvColl at the same
 * proc slots 4 / 5 (RdStateCallbacks, rdwork.h); the names follow it. */
typedef struct EmStateCallbacks {
    EmWorkFn anim;                      /* +0x0 */
    EmWorkFn phys;                      /* +0x4 */
    EmWorkFn coll;                      /* +0x8 */
    EmWorkFn postcoll;                  /* +0xC */
} EmStateCallbacks;

/* one row of an enemy state table (0x14 bytes): states < 0xE index EmWork.states_common, the rest
 * EmWork.states_kind[state - 0xE] (Enemy_ActionStateChange). */
typedef struct EmStateDesc {
    s32 anim;                           /* +0x0: the anim id stored in EmWork.anim; -1 = none */
    EmStateCallbacks cb;                /* +0x4 */
} EmStateDesc;

/* a kind's record, emKindDescTable[kind] (0x4F words): its state rows and the hooks the enemy core (enemy.c) and
 * Enemy_InitParam / Enemy_ReloadParam run. */
typedef struct EmKindDesc {
    EmStateDesc* states;                /* 0x00: the kind's own state rows (-> EmWork.states_kind, Enemy_InitWork) */
    void (*setup)(void);                /* 0x04: run once by Enemy_Setup (the enemy setup) when set */
    EmWorkFn create;                    /* 0x08: Enemy_Create, after the joints are built (emBroom_Create ...) */
    EmWorkFn copy_attr;                 /* 0x0C: the kind's attribute copy (em<Kind>_CopyAttr: data->params into kind_work), run by Enemy_InitParam right after
                                         *  the common attr copy, as RdKindDesc.copy_attr */
    EmWorkFn reload_param; /* 0x10: Enemy_ReloadParam runs it after copy_attr (em<Kind>_ReloadParam), as RdKindDesc.reload_param */
    EmWorkFn free;                      /* 0x14: the GObj user-data destructor Enemy_UserDataDtor (emBroom_Free ...) */
    EmWorkFn postcreate;                /* 0x18: the end of Enemy_Create */
    EmWorkFn capture;                   /* 0x1C: run only by EventActor_OnCapture when a rider inhales the enemy (em<Kind>_OnCapture) */
    EmDamageFn x20;                     /* 0x20: NULL except in emCodayl_KindDesc, which puts its damage hook (its EmWork.damage_cb) here; no reader */
    EmWorkFn var_resume; /* 0x24: fn_em<Kind>_Resume, which 11 of the creates also store in EmWork 0xADC..0xAE4; the member itself has no reader */
} EmKindDesc;                           /* 0x28 (the DOL descs are 10 words; 0x2C symbols end a TU's 8-byte pad) */
extern EmKindDesc* emKindDescTable[]; /* [kind] (0x4F) */
/* the kinds' records, in the table's order (each defined in its kind's file) */
extern EmKindDesc emBroom_KindDesc;
extern EmKindDesc emBront_KindDesc;
extern EmKindDesc emScarfy_KindDesc;
extern EmKindDesc emSword_KindDesc;
extern EmKindDesc emCappy_KindDesc;
extern EmKindDesc emCappyHat_KindDesc;
extern EmKindDesc emWheelie_KindDesc;
extern EmKindDesc emElephant_KindDesc;
extern EmKindDesc emNoddy_KindDesc;
extern EmKindDesc emChilly_KindDesc;
extern EmKindDesc emFlappy_KindDesc;
extern EmKindDesc emPlasma_KindDesc;
extern EmKindDesc emGordo_KindDesc;
extern EmKindDesc emBombbone_KindDesc;
extern EmKindDesc emPichicri_KindDesc;
extern EmKindDesc emDayl_KindDesc;
extern EmKindDesc emCodayl_KindDesc;
extern EmKindDesc emShaturn_KindDesc;
extern EmKindDesc emWalky_KindDesc;
extern EmKindDesc emDeeTruck_KindDesc;
extern EmKindDesc emDee_KindDesc;
extern EmKindDesc emBroomSt_KindDesc;
extern EmKindDesc emBrontSt_KindDesc;
extern EmKindDesc emScarfySt_KindDesc;
extern EmKindDesc emSwordSt_KindDesc;
extern EmKindDesc emCappySt_KindDesc;
extern EmKindDesc emWheelieSt_KindDesc;
extern EmKindDesc emElephantSt_KindDesc;
extern EmKindDesc emNoddySt_KindDesc;
extern EmKindDesc emChillySt_KindDesc;
extern EmKindDesc emFlappySt_KindDesc;
extern EmKindDesc emPlasmaSt_KindDesc;
extern EmKindDesc emGordoSt_KindDesc;
extern EmKindDesc emBombboneSt_KindDesc;
extern EmKindDesc emPichicriSt_KindDesc;
extern EmKindDesc emDaylSt_KindDesc;
extern EmKindDesc emShaturnSt_KindDesc;
extern EmKindDesc emWalkySt_KindDesc;
extern EmKindDesc emDeeTruckSt_KindDesc;
extern EmKindDesc emDeeSt_KindDesc;
extern EmKindDesc emVclBroom_KindDesc;
extern EmKindDesc emVclSword_KindDesc;
extern EmKindDesc emVclDeeTruck_KindDesc;
extern EmKindDesc emYakuGordo_KindDesc;
extern EmKindDesc emTac_KindDesc;
extern EmKindDesc emDyna_KindDesc;
extern EmKindDesc emMeteo_KindDesc;

/* the kind's data (EmWork.data = emGetKindData(kind)): the ItData layout. */
typedef struct EmAttr {
    f32 base_scale;                     /* 0x00: -> EmWork.base_scale (Enemy_Create); karchipelago docs param_base_scale */
    f32 effect_scale;                             /* 0x04: times scale for the effect scales (Enemy_RequestEffect, emDynaLand_Anim) */
    s32 copy_kind;                           /* 0x08: the copy ability the enemy gives (Enemy_GetCopyKind returns it; Kirby inhaling it takes kv.kirby.draw.ability from it; -1 none) */
    f32 cam_sphere_radius;              /* 0x0C: the sphere camCalcProjectedSize measures for the LOD (Enemy_UpdateLod)
                                         * and the in-view test (Enemy_IsInView); RdWork / VcParam cam_sphere_radius */
    f32 lod_dist0;                            /* 0x10: Enemy_UpdateLod: camCalcProjectedSize (the size on the screen) > lod_dist0 -> level 0 */
    f32 lod_dist1;                            /* 0x14: Enemy_UpdateLod: camCalcProjectedSize > lod_dist1 -> level 1, else 2 */
    f32 sphere_radius;                            /* 0x18: the env-collision sphere radius, times EmWork.coll_scale (Enemy_InitEnvSphere) */
    Vec3 sphere_offset;                           /* 0x1C: the env-collision sphere offset (Enemy_InitEnvSphere) */
    f32 speed;                          /* 0x28: (EmWork 0x390) the base speed: Enemy_Create copies it to movement_speed (enemy.c);
                                         * launches set vel = dir * speed (emSwordStFlee_Enter, emscarfy.c, ...) */
    f32 speed_max;                      /* 0x2C: -> EmWork.speed_max (Enemy_InitWork, EnemyPath_StartMove, EnemyPath_UpdateSpeed) */
    f32 speed_rand;                     /* 0x30: the random speed bonus range: EmWork.speed_rand = it * HSD_Randf() (EnemyPath_StartMove) */
    f32 speed_accel;                    /* 0x34: -> EmWork.speed_accel (Enemy_InitWork, EnemyPath_StartMove, EnemyPath_UpdateSpeed) */
    u8 pad38[0x3C - 0x38];
    f32 gravity;                        /* 0x3C: (EmWork 0x3A4) karchipelago docs param_gravity; air states: accel = gravity_dir * gravity */
    f32 max_fall_speed;                 /* 0x40: the speed along gravity_dir the fall is capped at (Enemy_ClampFallSpeed
                                         * from the air / super-jump phys, emcappyhat.c vel.y >= -|it|; Dyna Blade drops
                                         * at it, emDynaDescend_Enter) */
    u8 pad44[0x48 - 0x44];
    s32 hp_threshold;                   /* 0x48: (EmWork 0x3B0) karchipelago docs param_hp_threshold; compared with damage (proc 9) / damage_total */
    u8 pad4C[0x50 - 0x4C];
    s32 var_gimmick_mode;                            /* 0x50: (EmWork 0x3B8) */
    s32 var_orient_mode;                /* 0x54: 1 along the path, 2 along the velocity, 3 up = -gravity */
    f32 ground_offset;                  /* 0x58: (EmWork 0x3C0) the height kept above the ground: the creates pass it to
                                         * Enemy_SnapToGround and copy it to EmWork.ground_offset */
    f32 wander_speed_min;               /* 0x5C: Enemy_UpdateWanderSpeed's range for the random idle_wander_speed target (EnemyPath_GroundMove, EnemyPath_AirMove) */
    f32 wander_speed_max;               /* 0x60: */
    f32 wander_frames;                  /* 0x64: the frames Enemy_UpdateWanderSpeed eases idle_wander_speed to each new target over; -> wander_timer (empass.c) */
    f32 pitch_max;                            /* 0x68: (EmWork 0x3D0) the max turn (deg) EnemyPath_GroundMove limits the slope pitch to */
    f32 pitch_rate;                            /* 0x6C: (EmWork 0x3D4) the slerp rate of that pitch (clamped to 1) */
    f32 pitch_ref;                            /* 0x70: (EmWork 0x3D8) the pitch_max reference (deg): EnemyPath_GetHistPitch's pitch is scaled by pitch_max / pitch_ref */
    s32 death_effect;                   /* 0x74: (EmWork 0x3DC) -> EmWork.death_effect (Enemy_InitWork) */
    SfxId death_sfx;                    /* 0x78: (EmWork 0x3E0) -> EmWork.death_sfx (Enemy_InitWork) */
    u8 pad7C[0x80 - 0x7C];
    s32 marker_joint;                   /* 0x80: the joint the HUD ability marker sits over (Enemy_GetMarkerPos, read by ifenemyability.c's enemy-ability indicator) */
    f32 marker_height;                  /* 0x84: the marker's height above that joint: y += 0.1 * it * scale (1.75 times it above pos without the joint) */
    u8 pad88[0x90 - 0x88];
    f32 size;                           /* 0x90: the enemy's size: an inhaled enemy with size * scale over emCommonData
                                         * hold_scale_limit shrinks to it (EventActor_OnCapture: hold_scale_min); the
                                         * effect kinds 7 and 18 scale by size / 15 (Enemy_RequestEffect); the meteor's
                                         * impact speed (Meteor_HitTransition) */
    s32 motion_mode;                            /* 0x94: a motion mode (Enemy_InitWork, EnemyActor_FlyMovement): 1 circles, 2 drifts about pos_initial (both use fly_radius / fly_speed), else none */
    f32 fly_radius;                     /* 0x98: motion_mode 1: the circle radius about pos_initial; mode 2: the
                                         * farthest orbit_offset may go before it turns back (EnemyActor_FlyMovement) */
    f32 fly_speed;                      /* 0x9C: the fly speed: mode 1 move_step = 2pi / (2pi * fly_radius / fly_speed), mode 2 move_step = it (Enemy_InitWork) */
    f32 hit_iframes_mult;               /* 0xA0: Enemy_ApplyKnockback scales EmCommonData.hit_iframes[tier] by it (karchipelago docs: the actor's post-hit
                                           intangibility multiplier; Enemy_InitParam copies the 0xA4-byte block into
                                           EmWork.attr) */
} EmAttr;
/* the model's display groups (refs/kar_wj names): per channel ch (0..2) count[ch] groups, each a list of DObj index
 * sets into EmWork.dobjs.list whose DObjs Enemy_HideDisplayGroupChannel hides (cf. the rider's RdDispEntry / RdDispSet,
 * which keep the count in front of each channel table instead). */
typedef struct EmPartsIndexList {
    s32 count;
    u8* indices;
} EmPartsIndexList;
typedef struct EmPartsGroup {
    s32 count;
    EmPartsIndexList* lists;
} EmPartsGroup;
typedef struct EmPartsConfig {
    s32 count[3];
    EmPartsGroup* groups[3];
} EmPartsConfig;
typedef struct EmModelDesc {
    struct HSD_Joint* joint;            /* 0x0: the model joint desc: EmWork.joint_desc (Enemy_Create) */
    u32 count;                          /* 0x4: the joint count (Enemy_GetJointAnimEndFrame, Enemy_GetCenter) */
    EmPartsConfig parts;                /* 0x8: the display groups (Enemy_InitDisplayGroups: EmWork.groups.cfg = &parts) */
} EmModelDesc;
/* EmWork 0x2B8: the model's DObj list (list: HSD_ObjAlloc(enemy_dobj_list_alloc_data), Enemy_AllocModelLists; = the rider's RdModelDObjs) */
typedef struct EmModelDObjs {
    s32 x0;
    struct HSD_DObj** list;
} EmModelDObjs;
/* EmWork 0x414: the display-group block Enemy_HideDisplayGroupChannel walks (cfg = &data->model->parts; vis[ch] cleared
 * once channel ch is hidden; cf. the rider's RdModelGroups) */
typedef struct EmModelGroups {
    EmPartsConfig* cfg;
    u8 vis[3];
} EmModelGroups;
/* EmWork.disp_group[group]: req = the requested state, cur = the state applied (Enemy_SetDisplayGroupState stores it and
 * re-runs the channels); Enemy_InitDisplayGroups starts them at req -1, cur -2 (cf. the rider's RdDispGroupState) */
typedef struct EmPartState {
    s16 req;
    s16 cur;
} EmPartState;
/* one hurt segment: the joint index and the segment desc clobject_SetSegmentDesc copies (= ItHurtDesc) */
typedef struct EmHurtDesc {
    s32 joint;                          /* 0x00: EmWork.joints index */
    HitDesc desc;                       /* 0x04 */
} EmHurtDesc; /* size 0x18 */
typedef struct EmHurtTable {
    EmHurtDesc* descs;                  /* 0x0 */
    s32 count;                          /* 0x4: the hurt segment count (Enemy_InitHurtData's collision handle size) */
} EmHurtTable;
/* EmData.params, the kind's own parameter block, per kind record; each type is named
 * after the kind's archive / data root (DOL enemy_dat_resource_table: EmBroomData.dat / emBroomDataGroup ...); kinds
 * in a later slot of the same archive (emKindArchiveTable[kind].type) add their first kind.  The size is the kind's
 * emKindWorkSizeTable entry (copy_attr / reload_param copy the block into kind_work); unread words are s32 (copied lwz/stw). */
typedef struct EmBroomParams {  /* kinds 0, 1 */
    s32 x0;                             /* 0x00 */
    s32 x4;                             /* 0x04 */
    s32 x8;                             /* 0x08 */
    s32 xC;                             /* 0x0C */
    s32 x10;                            /* 0x10 */
    s32 x14;                            /* 0x14 */
} EmBroomParams; /* size 0x18 */
typedef struct EmBroomStParams {  /* kinds 24, 25, 48, 49 */
    s32 x0;                             /* 0x00 */
    s32 x4;                             /* 0x04 */
    s32 x8;                             /* 0x08 */
    s32 xC;                             /* 0x0C */
    s32 x10;                            /* 0x10 */
    s32 x14;                            /* 0x14 */
} EmBroomStParams; /* size 0x18 */
typedef struct EmVclBroomParams {  /* kinds 72 (emKindWorkSizeTable: 0; copy_attr / reload_param still copy one word) */
    s32 x0;                             /* 0x00 */
} EmVclBroomParams; /* size 0x4 */
typedef struct EmBrontParams {  /* kinds 2, 3 */
    f32 search_dist;                    /* 0x00: the player search radius, EnemyActor_FindDiveTarget maxDist (emBrontWait_Anim) */
    s32 x4;                             /* 0x04 */
    s32 x8;                             /* 0x08 */
} EmBrontParams; /* size 0xC */
typedef struct EmBrontStParams {  /* kinds 26, 27, 50, 51 */
    f32 search_dist;                    /* 0x00: the player search radius, EnemyActor_FindNearestPlayerWithin best (emBrontStWait_PostColl) */
    s32 x4;                             /* 0x04 */
    s32 x8;                             /* 0x08 */
} EmBrontStParams; /* size 0xC */
typedef struct EmScarfyParams {  /* kinds 4 */
    f32 wander_speed_max;                             /* 0x00: the idle_wander_speed cap (emScarfyChase_Phys) */
    f32 wander_speed_step;                             /* 0x04: the idle_wander_speed step */
    s32 chase_frames;                   /* 0x08: frames in state 0x11 (kind_tail.scarfy.state_frame) before fn_emScarfyCountdown_Enter */
    f32 var_lead_dist;                  /* 0x0C: once Scarfy leads the player by this it slows down (phase 1); nearer than this it dodges sideways */
    f32 side_speed;                     /* 0x10: pass.side moves side_speed / pass.width a frame while steering (emScarfyChase_Phys) */
    f32 var_countdown_dist;             /* 0x14: in phase 1 the countdown starts when the player is this near */
    f32 bomb_dist;                           /* 0x18: while inhaled, the Scarfy enters its bomb state (emScarfyBomb_Enter) once the inhaling player is closer than it */
    s32 blink_frames;                   /* 0x1C: frames of alt_model blinking after state 0x11 starts (emScarfyChase_Anim), then alt_model stays 1 */
    s32 blink_period;                   /* 0x20: the blink period; alt_model is 1 while blink_period * timer / blink_frames >= timer % blink_period */
} EmScarfyParams; /* size 0x24 */
typedef struct EmScarfyStParams {  /* kinds 28, 52 */
    s32 x0;                             /* 0x00 */
    s32 x4;                             /* 0x04 */
} EmScarfyStParams; /* size 0x8 */
typedef struct EmSwordParams {  /* kinds 5 (emsword.c) */
    f32 range;                          /* 0x00: a player must cross in front closer than this to be locked (emSwordScan_Anim) */
    s32 lock_frames;                    /* 0x04: frames from the lock to the attack (emSwordScan_Anim -> emSwordChase_Enter) */
    f32 wander_speed_max;               /* 0x08: the idle_wander_speed cap in state 0x10 (emSwordChase_Phys); also its anim rate (emSwordChase_Enter) */
    f32 wander_speed_step;                             /* 0x0C: the idle_wander_speed step (emSwordAttack_Anim) */
    s32 attack_frames;                  /* 0x10: frames in state 0x10 before emSwordScan_Enter (emSwordChase_Phys) */
    f32 var_lead_dist;                  /* 0x14: a distance along dir (EnemyActor_PlayerAheadDist) while the target is behind: within 30 degrees behind, it slows down beyond this and attacks nearer (emSwordAttack_Enter); outside that cone it steers away from the target nearer than this, into its line beyond */
    f32 side_speed;                     /* 0x18: pass.side moves side_speed / pass.width a frame while steering (emSwordChase_Phys) */
    s32 scan_wait;                      /* 0x1C: frames in state 0x0F before the players are scanned (emSwordScan_Anim) */
} EmSwordParams; /* size 0x20 */
typedef struct EmSwordStParams {  /* kinds 29, 53 */
    s32 x0;                             /* 0x00 */
} EmSwordStParams; /* size 0x4 */
typedef struct EmVclSwordParams {  /* kinds 73 (emKindWorkSizeTable: 0; copy_attr / reload_param still copy one word) */
    s32 x0;                             /* 0x00 */
} EmVclSwordParams; /* size 0x4 */
typedef struct EmCappyParams {  /* kinds 6 */
    s32 min_wait;                       /* 0x00: EmTail_Cappy.timer must reach this before the roll (emCappyWait_Anim) */
    s32 chance;                         /* 0x04: HSD_Randi(100) < chance -> state 16 */
} EmCappyParams; /* size 0x8 */
typedef struct EmCappyStParams {  /* kinds 30, 54 */
    s32 min_wait;                       /* 0x00: EmTail_Cappy.timer must reach this before the roll (emCappyStWait_Anim) */
    s32 chance;                         /* 0x04: HSD_Randi(100) < chance -> state 16 */
} EmCappyStParams; /* size 0x8 */
typedef struct EmCappyHatParams {  /* kinds 7, 31, 55 */
    s32 life_frames;                    /* 0x00: frames in state 0xE before it dies (emCappyHatFall_Anim: kind_tail timer >= it -> Enemy_EnterRemoved) */
} EmCappyHatParams; /* size 0x4 */
typedef struct EmWheelieParams {  /* kinds 8 */
    s32 x0;                             /* 0x00 */
} EmWheelieParams; /* size 0x4 */
typedef struct EmWheelieStParams {  /* kinds 32, 56 */
    s32 x0;                             /* 0x00 */
} EmWheelieStParams; /* size 0x4 */
typedef struct EmElephantParams {  /* kinds 9 */
    f32 search_dist;                    /* 0x00: the player search radius (EnemyActor_FindDiveTarget emElephantWait_Anim
                                         * / EnemyActor_FindNearestPlayerWithin emelephant.c), as
                                         * EmBrontParams.search_dist */
    s32 min_wait;                       /* 0x04: EmTail_Elephant.timer must pass this before the roll (emElephantWalk_Anim) */
    s32 chance;                         /* 0x08: HSD_Randi(100) < chance -> fn_emElephantAction_Enter */
} EmElephantParams; /* size 0xC */
typedef struct EmElephantStParams {  /* kinds 33, 57 */
    f32 search_dist;                    /* 0x00: the player search radius (EnemyActor_FindDiveTarget emElephantWait_Anim
                                         * / EnemyActor_FindNearestPlayerWithin emelephant.c), as
                                         * EmBrontParams.search_dist */
} EmElephantStParams; /* size 0x4 */
typedef struct EmNoddyParams {  /* kinds 10 */
    s32 x0;                             /* 0x00 */
    s32 x4;                             /* 0x04 */
    s32 x8;                             /* 0x08 */
} EmNoddyParams; /* size 0xC */
typedef struct EmNoddyStParams {  /* kinds 34, 58 */
    s32 x0;                             /* 0x00 */
} EmNoddyStParams; /* size 0x4 */
typedef struct EmChillyParams {  /* kinds 11 */
    s32 x0;                             /* 0x00 */
} EmChillyParams; /* size 0x4 */
typedef struct EmChillyStParams {  /* kinds 35, 59 */
    s32 x0;                             /* 0x00 */
} EmChillyStParams; /* size 0x4 */
typedef struct EmFlappyParams {  /* kinds 12 */
    s32 x0;                             /* 0x00 */
} EmFlappyParams; /* size 0x4 */
typedef struct EmFlappyStParams {  /* kinds 36, 60 */
    s32 x0;                             /* 0x00 */
} EmFlappyStParams; /* size 0x4 */
typedef struct EmPlasmaParams {  /* kinds 13 */
    s32 x0;                             /* 0x00 */
} EmPlasmaParams; /* size 0x4 */
typedef struct EmPlasmaStParams {  /* kinds 37, 61 */
    s32 x0;                             /* 0x00 */
} EmPlasmaStParams; /* size 0x4 */
typedef struct EmGordoParams {  /* kinds 14 */
    s32 timer_per_frame;                /* 0x00: nonzero: kind_tail.gordo.timer counts every frame; 0: only on frames
                                         * EventActor_JObjCheck is set (emGordoWait_Anim, emGordoStWait_Anim) */
    s32 roll_frames;                    /* 0x04 idle frames between two attack rolls (timer >= it -> roll, timer = 0) */
    s32 roll_chance;                    /* 0x08 percent: HSD_Randi(100) < it starts state 0x10 */
} EmGordoParams; /* size 0xC */
typedef struct EmGordoStParams {  /* kinds 38, 62 */
    s32 timer_per_frame;                /* 0x00: nonzero: kind_tail.gordo.timer counts every frame; 0: only on frames
                                         * EventActor_JObjCheck is set (emGordoWait_Anim, emGordoStWait_Anim) */
    s32 roll_frames;                    /* 0x04 idle frames between two attack rolls (timer >= it -> roll, timer = 0) */
    s32 roll_chance;                    /* 0x08 percent: HSD_Randi(100) < it starts state 0x10 */
} EmGordoStParams; /* size 0xC */
typedef struct EmYakuGordoParams {  /* kinds 75 (emKindWorkSizeTable: 0; copy_attr / reload_param still copy one word) */
    s32 x0;                             /* 0x00 */
} EmYakuGordoParams; /* size 0x4 */
typedef struct EmBombboneParams {  /* kinds 15 */
    s32 chance;                             /* 0x00: the percent chance of EnemyPath_FollowUpdate(p, 1) at emBombboneSpawn_Enter */
    f32 wander_frames;                  /* 0x04: EmTail_Bombbone.wander_speed_step = 1 / wander_frames (emBombboneSpawn_Enter, emBombboneWalk_Enter) */
} EmBombboneParams; /* size 0x8 */
typedef struct EmBombboneStParams {  /* kinds 39, 63 */
    s32 x0;                             /* 0x00 */
} EmBombboneStParams; /* size 0x4 */
typedef struct EmPichicriParams {  /* kinds 16, 17 */
    f32 radius;                         /* 0x00: the circle it flies: emPichicri_Create moves pos sideways by it and derives
                                         * turn_deg from it */
} EmPichicriParams; /* size 0x4 */
typedef struct EmPichicriStParams {  /* kinds 40, 41, 64, 65 */
    s32 x0;                             /* 0x00 */
} EmPichicriStParams; /* size 0x4 */
typedef struct EmDaylParams {  /* kinds 18 */
    s32 spawn_count;                    /* 0x00: kind-0x13 enemies the Dayl releases, spread evenly about up (emdayl.c: spawn_count + HSD_Randi(spawn_count_rand)) */
    s32 spawn_count_rand;               /* 0x04: a random 0..it-1 added to spawn_count (0: none) */
} EmDaylParams; /* size 0x8 */
typedef struct EmDaylStParams {  /* kinds 42, 66 */
    s32 spawn_count;                    /* 0x00: kind-0x13 enemies the Dayl releases, spread evenly about up (emdayl.c: spawn_count + HSD_Randi(spawn_count_rand)) */
    s32 spawn_count_rand;               /* 0x04: a random 0..it-1 added to spawn_count (0: none) */
} EmDaylStParams; /* size 0x8 */
typedef struct EmCodaylParams {  /* kinds 19, 43, 67 */
    f32 rise_fwd_speed;                 /* 0x00: the forward speed at the start of the 0xF rise, eased to 0 over it (emCodaylRise_Enter; times coll_scale) */
    f32 rise_speed;                     /* 0x04: the up speed at the start of the rise */
    f32 rise_decel;                     /* 0x08: the rise's accel along -up; the rise lasts rise_speed / rise_decel frames */
    f32 swing_accel;                    /* 0x0C: state 0x10's accel along -up, flipped every 2 * swing_speed / swing_accel frames (emCodaylSwing_Enter, emCodaylSwing_Anim) */
    f32 swing_speed;                    /* 0x10: the swing's peak speed: the first half swing lasts swing_speed / swing_accel frames */
    s32 swing_frames;                   /* 0x14: state 0x10's length (emCodaylSwing_Anim -> emCodaylFall_Enter) */
    s32 fall_frames;                    /* 0x18: state 0x11's length (emCodaylFall_Anim -> Enemy_EnterRemoved) */
    f32 fall_gravity_min;               /* 0x1C: state 0x11's accel: -attr.gravity * a random value in
                                         * [fall_gravity_min, fall_gravity_max] along the world up
                                         * (emCodaylFall_Enter) */
    f32 fall_gravity_max;               /* 0x20: */
} EmCodaylParams; /* size 0x24 */
typedef struct EmShaturnParams {  /* kinds 20 */
    f32 side_speed;                     /* 0x00: -> EmTail_Shaturn.side_speed with a random sign (emShaturn_Create, emShaturnMove_Enter) */
} EmShaturnParams; /* size 0x4 */
typedef struct EmShaturnStParams {  /* kinds 44, 68 */
    s32 x0;                             /* 0x00 */
} EmShaturnStParams; /* size 0x4 */
typedef struct EmWalkyParams {  /* kinds 21 */
    s32 x0;                             /* 0x00 */
} EmWalkyParams; /* size 0x4 */
typedef struct EmWalkyStParams {  /* kinds 45, 69 */
    s32 x0;                             /* 0x00 */
} EmWalkyStParams; /* size 0x4 */
typedef struct EmDeeTruckParams {  /* kinds 22 */
    s32 min_air_frames;                 /* 0x00: a landing after fewer air frames (kind_tail.deetruck.air_frames)
                                         * carries on in state 0xF; at least this many picks emDeeTruckLand_Enter /
                                         * emDeeTruckLandAlt_Enter at random (emDeeTruckFall_Phys,
                                         * emDeeTruckFall_Coll) */
} EmDeeTruckParams; /* size 0x4 */
typedef struct EmDeeTruckStParams {  /* kinds 46, 70 */
    s32 x0;                             /* 0x00 */
} EmDeeTruckStParams; /* size 0x4 */
typedef struct EmVclDeeTruckParams {  /* kinds 74 (emKindWorkSizeTable: 0; copy_attr / reload_param still copy one word) */
    s32 x0;                             /* 0x00 */
} EmVclDeeTruckParams; /* size 0x4 */
typedef struct EmDeeParams {  /* kinds 23 */
    f32 detect_dist;                    /* 0x00: EnemyActor_FindNearestPlayerAhead's maxd (a rider within it, 90 degrees ahead, sets it off) */
    f32 side_accel;                     /* 0x04: -> kind_tail.dee.side_accel */
    f32 side_speed_max;                 /* 0x08: kind_tail.dee.side_speed is clamped to +-this */
    s32 turn_frames;                    /* 0x0C: the turn's length in frames */
} EmDeeParams; /* size 0x10 */
typedef struct EmDeeStParams {  /* kinds 47, 71 */
    s32 x0;                             /* 0x00 */
} EmDeeStParams; /* size 0x4 */
typedef struct EmTacParams {  /* kinds 76 */
    s32 count_limit;                             /* 0x00: a count limit (<= 0: compare damage_total with attr.hp_threshold instead) */
    f32 radius;                         /* 0x04: the circle's radius (pos = center + radius * sin / cos(angle), emTacCircle_Phys) */
    f32 circle_speed;                   /* 0x08: speed along the circle: angle_step = 2 pi / (2 pi radius / circle_speed) */
    f32 detect_dist;                    /* 0x0C: EnemyActor_FindPlayerInRangeFwd's maxDist (a rider within it, 60 degrees ahead, starts state 0x14) */
    f32 run_speed;                      /* 0x10: vel = dir * run_speed (states 0x15, emTacRun_Phys / emTacRun_Coll) */
    f32 fade_height;                    /* 0x14: above it state 0x17 starts the fade-out (emTacEscape_Phys: Enemy_StartFadeOut) */
    f32 accel_y;                        /* 0x18: accel.y on entering state 0x17 (emTacEscape_Enter); 10 * it after drop_frames */
    s32 effect_interval;                /* 0x1C: state 0x17 requests effect 0x4E63 when state_frame % it == 1 */
    s32 drop_frames;                    /* 0x20: state 0x17 may drop items while state_frame < it */
    s32 drop_interval;                  /* 0x24: ... on frames where state_frame % it == 1 */
    s32 drop_chance;                    /* 0x28: ... with chance 1 / it (HSD_Randi(it) == 0) */
    s32 hit_drop_count;                 /* 0x2C: items dropped per hit (emTac_OnDamage -> Tac_ScatterItems) */
} EmTacParams; /* size 0x30 */
typedef struct EmDynaParams {  /* kinds 77 */
    s32 count_limit;                             /* 0x00: a count limit (<= 0: compare damage_total with attr.hp_threshold instead) */
    f32 height;                         /* 0x04: above home_pos: the drop start (emDynaDescend_Enter), the exit check (emDynaFlyAway_Coll); 0.8 of it is the distance the shadow grows over (emDyna_UpdateShadowAt) */
    s32 hit_items_min;                  /* 0x08: DynaBlade_ThrowItems mode 0 (a hit): the random item count range [min, max] when no count is given */
    s32 hit_items_max;                  /* 0x0C: */
    f32 hit_items_damage;               /* 0x10: a hit taking at least this much throws items (emDyna_OnDamage) */
    f32 shock_radius;                   /* 0x14: players nearer than this get EnemyActor_RumblePlayer (emDynaLand_Anim) */
    s32 colanim_life;                   /* 0x18: the colour animation's life (Enemy_ApplyColAnim 0x1E / 0x1F / 0x20: lbcolanim_Apply's life) */
    s32 exit_items_min;                 /* 0x1C: DynaBlade_ThrowItems mode 1 (the exit, emDynaFlyAway_Enter): the item count range when not defeated */
    s32 exit_items_max;                 /* 0x20: */
    s32 defeat_items_min;               /* 0x24: ... and when defeated (count_limit hits, or damage_total over attr.hp_threshold) */
    s32 defeat_items_max;               /* 0x28: */
    s32 var_max_stay_frames;                            /* 0x2C */
    LbAreaLightDesc light;                /* 0x30: the type-2 (segment) area light emDyna_Create makes (lbarealight_CreateLine) */
} EmDynaParams; /* size 0x80 */
typedef struct EmMeteoParams {  /* kinds 78 */
    f32 effect_scale;                   /* 0x00: the scale of the effects the meteor spawns (Enemy_RequestEffect f: size =
                                         * EmWork.scale * f; emMeteoFall_Coll, Meteor_Landing) */
    f32 fall_speed_scale;                             /* 0x04: the fall speed scale (Meteor_HitTransition: vel = dir * fall_speed_scale * 0.1 * attr->size * scale / impact_frames) */
    s32 impact_frames;                  /* 0x08: the length of state 16 (emMeteoHit_Coll: timer > impact_frames -> Meteor_Landing); also the
                                         * colour-anim length and the speed divisor in Meteor_HitTransition */
    s32 xC;                             /* 0x0C */
    s32 x10;                            /* 0x10: xC + x10: compared with EmTail_Meteo.timer (emMeteoLanding_Anim) */
    s32 var_item_angle;                            /* 0x14: the angle in degrees the spawned items are thrown up at (emMeteo_ThrowItems) */
    f32 item_speed_add;                            /* 0x18: the spawned items' speed is this + 0.05 * coll_scale (emMeteo_ThrowItems) */
    f32 model_scale;                    /* 0x1C: the start value of EmTail_Meteo.model_scale (Meteor_BehaviorInit, Meteor_HitTransition, Meteor_Landing) */
    f32 rumble_dist;                    /* 0x20: riders closer than this rumble at the landing (Meteor_Landing: EnemyActor_DistToPlayer <
                                         * rumble_dist -> EnemyActor_RumblePlayer) */
    LbAreaLightSphereDesc light0;         /* 0x24: the area light of Meteor_CreateAreaLight flag 0 (lbarealight_CreateSphere) */
    LbAreaLightSphereDesc light1;         /* 0x68: the same for flag != 0 */
} EmMeteoParams; /* size 0xAC */
typedef union EmParams {
    void* raw;
    EmBroomParams* broom;
    EmBroomStParams* broomSt;
    EmVclBroomParams* vclBroom;
    EmBrontParams* bront;
    EmBrontStParams* brontSt;
    EmScarfyParams* scarfy;
    EmScarfyStParams* scarfySt;
    EmSwordParams* sword;
    EmSwordStParams* swordSt;
    EmVclSwordParams* vclSword;
    EmCappyParams* cappy;
    EmCappyStParams* cappySt;
    EmCappyHatParams* cappyHat;
    EmWheelieParams* wheelie;
    EmWheelieStParams* wheelieSt;
    EmElephantParams* elephant;
    EmElephantStParams* elephantSt;
    EmNoddyParams* noddy;
    EmNoddyStParams* noddySt;
    EmChillyParams* chilly;
    EmChillyStParams* chillySt;
    EmFlappyParams* flappy;
    EmFlappyStParams* flappySt;
    EmPlasmaParams* plasma;
    EmPlasmaStParams* plasmaSt;
    EmGordoParams* gordo;
    EmGordoStParams* gordoSt;
    EmYakuGordoParams* yakuGordo;
    EmBombboneParams* bombbone;
    EmBombboneStParams* bombboneSt;
    EmPichicriParams* pichicri;
    EmPichicriStParams* pichicriSt;
    EmDaylParams* dayl;
    EmDaylStParams* daylSt;
    EmCodaylParams* codayl;
    EmShaturnParams* shaturn;
    EmShaturnStParams* shaturnSt;
    EmWalkyParams* walky;
    EmWalkyStParams* walkySt;
    EmDeeTruckParams* deeTruck;
    EmDeeTruckStParams* deeTruckSt;
    EmVclDeeTruckParams* vclDeeTruck;
    EmDeeParams* dee;
    EmDeeStParams* deeSt;
    EmTacParams* tac;
    EmDynaParams* dyna;
    EmMeteoParams* meteo;
} EmParams;

/* a motion row of EmData.anims (0x10; EmWork.anim_row = &data->anims[EmWork.anim]), like the machine's VcKindAnim */
typedef struct EmKindAnim {
    struct HSD_AnimJoint* joint_anim;           /* 0x0: the joint animation (Enemy_ActionStateChange tests it with root_motion) */
    struct HSD_MatAnimJoint* matanim_joint; /* 0x4: the material animation: HSD_JObjAddAnimAll(jobj, joint_anim, it, 0)
                                         * (emanim.c); with one the AObj rate mask is 0xFFFF, else 0xFB7F
                                         * (Enemy_SetJointAnimRate, EnemyKnockback_UpdateAnimRate); = ItAnimRow /
                                         * WnAnimRow.matanim_joint */
    u32* cmds;                          /* 0x8: the frame commands (Enemy_SetFrameCommandStream -> EmWork.script.cur) */
    u8 root_motion : 1;                 /* 0xC: b80: joint 1 drives the root: EmWork root_offset / prev_root_offset / local_move from its translate (emanim.c),
                                         *  reset when the row starts (Enemy_ActionStateChange, Item_ActionStateChange)
                                         *  */
    u8 loop : 1;                        /* b40: the AObjs loop (JObj_SetAllAOBJLoopByFlags: wnBindJobjAnimation, Item_BindJobjAnimation, emanim.c) */
    u8 wrap_ofs : 1;                    /* b20: a wrapped frame adds the loop to anim_frame_ofs (wnAdvanceAnim, itanim.c, emanim.c) */
    u8 rest : 5;
    u8 padD[3];
} EmKindAnim;
/* EmData.trigger: as HitTriggerSrc, without a shape. */
typedef struct EmTriggerDesc {
    s32 joint;                          /* 0x00: EmWork.joints index */
    f32 radius;                         /* 0x04 */
    Vec3 offset;                        /* 0x08 */
} EmTriggerDesc;
typedef struct EmData {
    EmAttr* attr;                       /* 0x00 */
    EmParams params;                    /* 0x04: the kind's own parameter block (EmParams member per kind; copy_attr / reload_param copy it into kind_work) */
    EmModelDesc* model;                 /* 0x08 */
    EmKindAnim* anims;                  /* 0x0C: the motion rows: EmWork.anim_row = &anims[anim] */
    EmHurtTable* hurt;                  /* 0x10 */
    EmTriggerDesc* trigger;             /* 0x14: the attack trigger desc (NULL: none) loaded into EmWork.trigger (Enemy_InitTrigger, Enemy_UpdateTrigger) */
} EmData;

/* the spawn description Enemy_Create takes (0x60; Enemy_InitWork seeds EmWork from it, Enemy_CreateLinkedEnemy builds
 * one for the kind-0x48..0x4A riders of an enemy). */
typedef struct EmSpawnDesc {
    s32 kind;                           /* 0x00: -> EmWork.kind (< 0x4F) */
    Vec3 pos;                           /* 0x04: -> EmWork.prev_pos / pos / pos_initial */
    Vec3 dir;                           /* 0x10: -> EmWork.dir_initial, move_dir; Enemy_SetOrientation's dir */
    Vec3 up;                            /* 0x1C: -> EmWork.up_initial; Enemy_SetOrientation's up */
    f32 scale;                          /* 0x28: -> EmWork.spawn_scale / coll_scale (a factor of EmWork.scale = global_scale * base_scale * human_num_scale * spawn_scale; karchipelago docs scale) */
    s32 spawn_index;                    /* 0x2C: -> EmWork.spawn_index: the zone generator's running spawn number (grZGeneWork->spawn_count
                                         * before its ++, grzgene.c), -1 for standalone spawns (riders, events, children); karchipelago docs spawn_index */
    s32 spawn_slot;                     /* 0x30: -> EmWork.spawn_slot: the grzgene.h generator slot that spawned it (grZGeneSpawnEnemy ..), -1 = none */
    s32 spawn_tag;                      /* 0x34: -> EmWork.spawn_tag */
    s32 lifetime;                       /* 0x38: -> EmWork.lifetime (unless spawn_index is -1); 2000000000 from the event spawners (karchipelago docs lifetime) */
    s32 spawn_param;                    /* 0x3C: the kind's spawn word: kinds 0x48..0x4A the parent enemy GObj (->
                                         *  EmWork.parent); kinds < 0x18 also take var_upright / wander_timer from its
                                         *  bits; all but 0x48..0x4A keep it in EmWork.spawn_param */
    s32 ground_or_air;                  /* 0x40: -> EmWork.ground_or_air */
    Vec3 bound_center;                  /* 0x44: -> EmWork.bound_center (when bound_radius != -1) */
    f32 bound_radius;                   /* 0x50: -> EmWork.bound_radius; -1 = none */
    CoursePos course_pos;                      /* 0x54: the course position (the zone spawners copy their entry's; -> EmWork.course_pos) */
} EmSpawnDesc; /* size 0x60 */

/* one saved joint aim (EmWork.aim[2]): the joint turned by Enemy_AimJointAt / Enemy_YawJointAt and the dir / up pair
 * it was given (JObj_SetOrientationMtx(jobj, dir, up, scale, pos)); Enemy_RestoreJointAim copies them back into
 * EmWork.dir / up. */
typedef struct EmAimSave {
    struct HSD_JObj* jobj;
    Vec3 dir;
    Vec3 up;
} EmAimSave; /* size 0x1C */

/* EmWork 0x5D4..0x887, the course-path follow state of empass.c (0x802070B8..0x8020B490): Enemy_Create clears it alone
 * (memset 0x2B4), EnemyPath_PickNextSpline / Enemy_RecordPassHistory / EnemyPath_GetHistPitch address it from their own base.  Offsets are the struct's (EmWork's
 * in the comments). */
typedef struct EmPassHist {
    Vec3 up;                            /* hist sample */
    Vec3 travel_dir; /* hist sample */
} EmPassHist;

typedef struct EmPass {
    struct HSD_Spline* spline;              /* 0x000 (0x5D4): the course spline it follows (grGetLeftRangeSpline / grGetRightRangeSpline by spline_idx, splArcLengthPoint) */
    struct HSD_Spline* opp_spline;              /* 0x004 (0x5D8): the spline on the other side (grGetRightRangeSpline / grGetLeftRangeSpline) */
    s32 spline_idx;                             /* 0x008 (0x5DC): the spline index */
    s32 picked;                             /* 0x00C (0x5E0): the picked next_side entry (EnemyPath_PickNextSpline) */
    s32 prev_spline_idx;                /* 0x010 (0x5E4): spline_idx before the last switch (EnemyPath_PickNextSpline,
                                         * emRailRun_Phys; EnemyPath_FollowUpdate takes its splines, EnemyPath_Advance
                                         * compares it with spline_idx) */
    u8 pad14[0x18 - 0x14];
    s32 hist_idx;                       /* 0x018 (0x5EC): the next hist slot (Enemy_RecordPassHistory; EnemyPath_GetHistPitch reads n back) */
    s32 hist_timer;                     /* 0x01C (0x5F0): frames since the last hist sample */
    s32 hist_period;                    /* 0x020 (0x5F4): frames between samples (4, at most 8) */
    s32 dir;                            /* 0x024 (0x5F8): the direction along the spline, 1 or -1 */
    f32 spline_param;                            /* 0x028 (0x5FC): the spline parameter */
    s32 next_num;                            /* 0x02C (0x600): the number of next_idx / next_side entries (EnemyPath_CollectNextSplines) */
    s32 next_idx[10];                        /* 0x030 (0x604): the next spline indices (EnemyPath_CollectNextSplines) */
    s32 next_side[10];                        /* 0x058 (0x62C): their sides: 0 -> direction 1, else -1 (EnemyPath_PickNextSpline) */
    s32 new_dir;                            /* 0x080 (0x654): the new direction (EnemyPath_PickNextSpline) */
    Vec3 up;                            /* 0x084 (0x658): the up axis: crossed with the travel direction (lbvector_CrossNormalize,
                                         * empass.c), heights are dot products with it; passed on to Enemy_RaycastDown (EnemyPath_InitPos) */
    Vec3 travel_dir;                    /* 0x090 (0x664): the normalised step along the spline (the point one step ahead
                                         * in dir minus spline_pt; the enemy dir when that is zero), EnemyPath_Attach */
    Vec3 side_dir;                      /* 0x09C (0x670): EnemyPath_Attach: the normalised offset between its two spline
                                         * points, after EnemyPath_CalcUp; spline_pt - opp_spline_pt: the across-path
                                         * axis (EnemyPath_Advance places side * width along -side_dir) */
    Vec3 pitch_up;                      /* 0x0A8 (0x67C): the up slerped by attr pitch_rate toward up turned by the hist
                                         * pitch (EnemyPath_GetHistPitch) about travel_dir, while pitch_follow
                                         * (EnemyPath_GroundMove); = EmWork.up at Enemy_ClearPassHistory */
    EmPassHist hist[16];                /* 0x0B4 (0x688): a ring of (up, travel_dir) samples (Enemy_RecordPassHistory; cleared by Enemy_ClearPassHistory) */
    Vec3 spline_pt;                     /* 0x234 (0x808): splArcLengthPoint(spline, spline_param) (empass.c) */
    Vec3 opp_spline_pt;                 /* 0x240 (0x814): splArcLengthPoint(opp_spline, spline_param) */
    Vec3 var_side_pt;                       /* 0x24C: the point side of the way from spline_pt to opp_spline_pt (EnemyPath_Attach: their lerp); no reader */
    Vec3 path_pos;                      /* 0x258 (0x82C): the path point under the enemy: EnemyPath_Advance of local_pos
                                         * at height 0 (EnemyPath_GroundMove, EnemyPath_AirMove); pos at
                                         * EnemyPath_StartMove; the ground height in local_pos.y is measured from it */
    Vec3 local_pos;                     /* 0x264 (0x838): the enemy in path coordinates: x across from spline_pt (side *
                                         * width), y the height along up (EnemyPath_Attach); EnemyPath_Advance maps (x,
                                         * y) back to a world point */
    Vec3 follow_ground;                          /* 0x270 (0x844): EnemyPath_GroundMove: non-zero -> move toward it over the ground (fn_EnemyPath_MoveToReturnPoint) */
    u8 pad27C[0x28C - 0x27C];
    f32 width;                          /* 0x28C (0x860): the path width: the distance between spline_pt and opp_spline_pt (EnemyPath_PlaceAtSide), across the travel direction (EnemyPath_Attach) */
    f32 side_target;                    /* 0x290 (0x864): the side value side eases toward (side += (side_target - side) * 0.2, EnemyPath_Advance) */
    f32 side;                           /* 0x294 (0x868): the position across the path, 0 = spline_pt .. 1 =
                                         * opp_spline_pt (var_side_pt = their lerp by it); offset across / width,
                                         * clamped to 0.0001..0.9999 (EnemyPath_Attach) */
    u8 pad298[0x29C - 0x298];
    f32 var_vel_turn;                   /* 0x29C: degrees the ground move turns the velocity by */
    u8 pad2A0[0x2A4 - 0x2A0];
    f32 gravity;                        /* 0x2A4 (0x878): attr.gravity when the path starts (EnemyPath_Attach): accel =
                                         * gravity_dir * it as the enemy leaves the path, a rail end or a super jump
                                         * (EnemyPath_GroundMove, EnemyPath_CheckLandBounce, emRailRun_Phys,
                                         * emSuperJump_Anim) */
    s32 var_moving;                     /* 0x2A8: 1 from the walk / fly / chase / knockback enters, 0 from the spawn and wait ones; no reader */
    s32 fall_frames;                    /* 0x2AC (0x880): frames since the path was left, counted to 2:
                                         * EnemyPath_CheckLand / EnemyPath_CheckLandBounce skip the landing probe until
                                         * then (ground_face -1); 0 when EnemyPath_GroundMove leaves the path, on
                                         * landing or at the start of a rail (emRailRun_Enter) */
    u8 pad2B0[0x2B4 - 0x2B0];
} EmPass; /* size 0x2B4 */

/* EmWork's sound state */
typedef struct EmWorkSfx {
    s32 slot[2];            /* 0x00 per sound slot, from lbaudio_AllocEnemySingleTrack (Enemy_InitAudio); 0 = no slot (Enemy_PlaySFX) */
    s32 handles[2];         /* 0x08 per sound slot, the last Enemy_PlaySFX / Enemy_PlaySFXWithVolume result (-1 = none) */
    s32 emitter;            /* 0x10 the audio emitter (Enemy_InitAudio: lbaudio_AllocEnemyEmitter(spawn_index); -1 = none, Enemy_PlaySFX plays
                             * slot[i] on it; Enemy_UpdateAudioEmitter places it; = RdWork / VcWork.emitter) */
} EmWorkSfx;

typedef struct EmWork {
    struct HSD_GObj* gobj;              /* 0x0000: the enemy GObj (Enemy_InitWork) */
    struct HSD_GObj* linked_enemy;                /* 0x0004: a linked enemy GObj; its user data is an EmWork (emDeeTruckDrive_Enter, emDeeTruckStSpawn_Anim) */
    struct HSD_GObj* parent;            /* 0x0008: the spawning enemy's GObj (kinds 0x48..0x4A: EmSpawnDesc.spawn_param, Enemy_InitWork; the
                                         * spawner points its linked_enemy child back here); Enemy_GetFrameRate reads its frame_rate */
    s32 kind;                           /* 0x000C: enemy kind: desc->kind, < 0x4F (Enemy_Create); indexes emKindDescTable / emKindWorkSizeTable */
    struct HSD_Joint* joint_desc;              /* 0x0010: the model joint desc (data->model->joint, Enemy_Create), loaded by HSD_JObjLoadJoint */
    EmData* data;                       /* 0x0014: the kind's data: emGetKindData(kind) (Enemy_InitWork) */
    u8 pad18[0x20 - 0x18];
    s32 spawn_slot;                     /* 0x0020: EmSpawnDesc.spawn_slot: the zako generator slot (Enemy_GetSpawnSlot returns it), -1 = none */
    s32 spawn_tag;                      /* 0x0024: EmSpawnDesc.spawn_tag (Enemy_Create): 0 from the game's spawners
                                         * (zone generator grzgene.c, the events, greventmeteor.c), -1 from the debug menu
                                         * (dbenemy.c), whose clear button destroys every enemy with -1; children take
                                         * their parent's (emCappy_TakeHat, emdayl.c) */
    s32 spawn_index;                    /* 0x0028: EmSpawnDesc.spawn_index (Enemy_InitWork); the audio group instance (Enemy_InitAudio -> lbaudio_AllocEnemyEmitter) */
    s32 lifetime;                       /* 0x002C: EmSpawnDesc.lifetime (-1 when spawn_index is -1): counted down by Enemy_CullThink while cone_state is 2 and
                                         * the enemy is over 200 from every active checker; below 0 the enemy is destroyed */
    s32 spawn_param;                    /* 0x0030: EmSpawnDesc.spawn_param (Enemy_InitWork; 0 for the rider kinds), decoded per kind: Tac / Dyna frame limit,
                                         *  bit 4 (embront.c), Meteo packed height / angle / count */
    s32 state;                          /* 0x0034: the action state id (Enemy_ActionStateChange) */
    s32 x38;                            /* 0x0038: write-only (0xE at create, enemy.c) */
    s32 anim;                           /* 0x003C: the state row's anim id (EmStateDesc.anim; -1 = none; hoshi state_idx) */
    EmStateDesc* states_common;         /* 0x0040: state rows 0..0xD (Enemy_ActionStateChange) */
    EmStateDesc* states_kind;           /* 0x0044: the kind's own state rows, ids from 0xE */
    EmKindAnim* anim_row;                    /* 0x0048: the motion row: &data->anims[anim] (Enemy_ActionStateChange) */
    Script script;                      /* 0x004C: the motion's frame-command script (Enemy_SetFrameCommandStream starts
                                         * it at anim_row->cmds, Enemy_RunFrameCommands runs it at frame + frame_ofs,
                                         * stepped by frame_rate) */
    u8 pad60[0x70 - 0x60];
    LightCtx colanim;                   /* 0x0070: the enemy's colour-anim context (lbcolanim: Enemy_ApplyColAnim on s[0]; Enemy_GetTopColAnimSlot =
                                         * lbcolanim_GetTopSlot(&colanim); Enemy_InitWork clears colanim.lobj) */
    f32 frame;                           /* 0x02A8: the motion frame (Enemy_RunFrameCommands) */
    f32 frame_ofs;                           /* 0x02AC: added to frame for the script frame (Enemy_RunFrameCommands) */
    f32 frame_rate;                           /* 0x02B0: the frame step (Enemy_RunFrameCommands) */
    struct HSD_JObj** joints;           /* 0x02B4: the model joint table, HSD_JObj* per joint index (0x80-byte block from the HSD_ObjAlloc pool enemy_parts_alloc_data, Enemy_AllocModelLists) */
    EmModelDObjs dobjs;                 /* 0x02B8: the model DObj list (list from the pool enemy_dobj_list_alloc_data, Enemy_AllocModelLists) */
    u8 pad2C0[0x2C4 - 0x2C0];
    struct HSD_TObj** tobjs;            /* 0x02C4: the model's TObjs (emparts.c fills it beside dobjs.list, at most 0x3C); 0xF0-byte block from
                                         * the pool enemy_tobj_list_alloc_data (Enemy_AllocModelLists), cf. RdWork.tobjs */
    f32 human_num_scale;                /* 0x02C8: emCommonData->human_num_scale[] by gmGetHumanPlayerNum()'s human player count (1, 2, 3+; [0] in a net game), Enemy_InitWork */
    f32 spawn_scale;                    /* 0x02CC: EmSpawnDesc.scale (Enemy_InitWork); handed on to the child/rider descs it spawns (karchipelago docs spawn_scale) */
    f32 base_scale;                     /* 0x02D0: = attr base_scale (Enemy_Create; karchipelago docs "tier base scale") */
    f32 global_scale;                   /* 0x02D4: emCommonData->global_scale (Enemy_InitWork; karchipelago docs global_enemy_scale) */
    f32 scale;                           /* 0x02D8: global_scale * base_scale * human_num_scale * spawn_scale (Enemy_InitWork); the scale of the model (EventActor_SharedUpdate), its joint offsets, shadow and effects; the collision has coll_scale */
    f32 coll_scale;                     /* 0x02DC: the scale the hit / hurt object (clobject_ResetHandle,
                                         * clobject_Update, collision_UpdateMotionDescFromModel, the trigger draw) and
                                         * the env sphere (attr sphere_radius * it, Enemy_InitEnvSphere) use; =
                                         * spawn_scale (Enemy_Create, Enemy_InitWork) */
    Vec3 accel;                         /* 0x02E0: added to vel every frame (proc 4, Enemy_PhysicsThink) */
    Vec3 vel;                           /* 0x02EC: velocity: added to pos every frame (Enemy_PhysicsThink); dir * speed in the move states */
    Vec3 pos;                           /* 0x02F8: position (refs/kar_wj EmAnim.pos): desc pos via prev_pos (Enemy_InitWork) */
    Vec3 prev_pos;                      /* 0x0304: the position before this frame's move: Enemy_CullThink copies pos into it each frame; pos - prev_pos is the frame move (Enemy_RequestEffect); desc pos at create (hoshi pos_prev) */
    Vec3 pos_initial;                   /* 0x0310: the spawn position (desc pos at create; hoshi EnemyData.pos_initial), set to pos again as a Bront / Scarfy starts to hover (emBrontHover_Enter, emScarfyFloat_Enter) */
    Vec3 x31C;                          /* 0x031C */
    u8 pad328[0x334 - 0x328];
    Vec3 dir;                           /* 0x0334: refs/kar_wj EmAnim.dir: the forward axis: handed to JObj_SetOrientationMtx with up, scale and pos */
    Vec3 up;                            /* 0x0340: the up axis (refs/kar_wj EmAnim.scale; every user treats it as the up
                                         * vector: = -gravity_dir (empass.c), EmSpawnDesc.up at create, the 2nd (y
                                         * column) axis of JObj_SetOrientationMtx's basis (EventActor_SharedUpdate), the
                                         * axis dir is rotated about and crossed with (Enemy_SetOrientation), the sweep
                                         * axis of mpUpdateSweptSphereSegment) */
    Vec3 dir_initial;                   /* 0x034C: the spawn dir (EmSpawnDesc.dir at create, Enemy_InitWork; never rewritten): mode 1's orbit
                                         * rotates it about up_initial by orbit_angle (emupdate.c) */
    Vec3 up_initial;                    /* 0x0358: the spawn up (EmSpawnDesc.up at create), the orbit axis */
    f32 alpha;                          /* 0x0364: model alpha: faded to 1.0 / 0.001 and applied to every MObj (Enemy_FadeInProc / Enemy_FadeOutProc -> Enemy_ApplyAlpha) */
    EmAttr attr;                        /* 0x0368: the kind attributes, a copy of *data->attr (Enemy_InitParam / Enemy_ReloadParam copy the 0xA4 bytes) */
    EmParams kind_work;                 /* 0x040C: per-kind work, the kind's copy of data->params (the same EmParams member): HSD_ObjAlloc(enemy_kind_work_alloc_data) (Enemy_AllocKindWork); the pool block is the largest of the 0x4F per-kind sizes emKindWorkSizeTable (Enemy_InitKindWorkPool) */
    struct HitObject* coll;             /* 0x0410: collision object (clobject_ResetHandle in Enemy_Create) */
    EmModelGroups groups;               /* 0x0414: the display groups (Enemy_InitDisplayGroups, Enemy_SetDisplayGroupState, Enemy_ShowLodParts) */
    EmPartState disp_group[16];               /* 0x041C: per display group (Enemy_InitDisplayGroups, Enemy_SetDisplayGroupState) */
    HitCapsule trigger;                 /* 0x045C: the capsule a rider's inhale catches (tested against the rider's motion_capsule by Rider_TryStartInhale and Rider_InhaleCaptureScan): Enemy_InitTrigger loads it from data->trigger (joint, radius, offset), Enemy_UpdateTrigger updates it, Hit_DrawInhaleCapsule draws it */
    struct HSD_GObj* rider_gobj;              /* 0x0524: a rider GObj (EventActor_OnCapture stores it, RiderGObj_GetPly reads its player index; RiderGObj_CalcInhaledOffset / RiderGObj_GetInhaledPos take it); NULL at Enemy_Create, tested by EventActor_IsInhalable */
    s32 inhale_ply;                     /* 0x0528: the player index of the rider whose inhale reached this enemy (Enemy_OnInhale from the rider
                                         * inhale Rider_InhaleCaptureScan, RiderGObj_GetPly); -1 at create; Scarfy chases that player (emscarfy.c) */
    s32 inhaled_slot;                   /* 0x052C: the capturing Kirby's inhaled[] slot (EventActor_OnCapture's arg:
                                         * rdKirbyDraw_AddInhaled returns inhaled_count before the append); the mouth
                                         * point getters RiderGObj_CalcInhaledOffset / RiderGObj_GetInhaledPos take it;
                                         * -1 at create */
    s32 inhaled;                        /* 0x0530: set with inhale_ply (Enemy_OnInhale), 0 at create; Scarfy's state 0x0F leaves for 0x11 on it */
    struct HSD_GObj* yaku_gobj;              /* 0x0534: the gondola / cannon yaku GObj (fn_grFindCatchYaku, grGetYakuReferencePositionAndVectors) */
    Vec3 root_offset;                   /* 0x0538: the animated root joint's translate * scale (Enemy_AnimJoints, before it is reset to zero); added to pos when a move is applied (emmap.c / empass.c) */
    Vec3 prev_root_offset;              /* 0x0544: last frame's root_offset (local_move = root_offset - prev_root_offset, Enemy_AnimJoints) */
    Vec3 local_move;                          /* 0x0550: a move in the enemy's own frame: EnemyActor_FlyForward turns it by (up x dir, up, dir) into pos; kind 2 adds it to pos (embront.c) */
    Vec3 move_target;                   /* 0x055C: the point this frame's move ends at: the path follow sets it and vel
                                         * = move_target - pos (EnemyPath_GroundMove); the super jump moves vel = joint
                                         * point - move_target, then move_target = that point (emSuperJump_Phys;
                                         * emSuperJump_Coll destroys the enemy once pos is over 100 / 300 from it,
                                         * EnemyPath_IsNearGoal); = pos when a path / rail / jump ends
                                         * (EnemyPath_StartMove, emRailRun_Phys) */
    u8 pad568[0x574 - 0x568];
    Vec3 vel_dir;                          /* 0x0574: the normalised vel (EnemyPath_GroundMove, EnemyPath_AirMove) */
    Vec3 spawn_gravity_dir;                          /* 0x0580: gravity_dir at create (Enemy_InitWork) */
    s32 ply;                            /* 0x058C: a player index, -1 = none: the holding rider's (RiderGObj_GetPly,
                                         * EventActor_OnCapture) or the one a player search returned
                                         * (EnemyActor_FindDiveTarget emBrontWait_Anim / emElephantWait_Anim,
                                         * EnemyActor_FindNearestPlayerWithin emBrontStWait_PostColl /
                                         * emElephantStWait_Anim) */
    s32 super_jump_anim;                /* 0x0590: emSuperJump_Enter: the anim it plays, -1 (every kind at create) = the state row's own */
    struct MpColl* env_sphere;                /* 0x0594: the map-collision sphere (game/mpcoll.h; mpUpdateSweptSphereSegment / mpRunDefaultCollisionResponse / mpGetSphereOwnerPos each frame; its contacts.report is read by Enemy_KnockbackEnvColl / Enemy_GroundEnvCollOrFall) */
    s32 tilt_face;                      /* 0x0598: the face the landing probes (EnemyPath_CheckLand /
                                         * EnemyPath_CheckLandBounce) hit with their second ray, the down axis turned
                                         * 45 degrees about the across axis (Enemy_RaycastWall; -1 = none); pos is
                                         * pushed 0.2 off it; -1 at create and on landing; EnemyPath_AirMove skips the
                                         * air move while it is a face */
    s32 ground_face;                    /* 0x059C: the ground face id under the enemy: a down raycast's result
                                         * (EnvColl_Raycast, Enemy_RaycastGround, emmap.c / empass.c), -1 at create
                                         * (Enemy_InitWork); grGetFaceNormal(ground_face, &ground_normal)
                                         * (Enemy_GetGroundNormal), grGetCollisionFaceReflectFactor(ground_face) */
    u8 pad5A0[0x5AC - 0x5A0];
    Vec3 ground_pos;                    /* 0x05AC: that raycast's hit point (pos = ground_pos when ground_face is valid, emmap.c) */
    Vec3 ground_normal;                 /* 0x05B8: grGetFaceNormal(ground_face) (Enemy_GetGroundNormal) */
    f32 gravity;                        /* 0x05C4: grGetGravity(&pos, &gravity_dir) (Enemy_UpdateGravity), as ItWork / VcWork / RdWork gravity */
    Vec3 gravity_dir;                   /* 0x05C8: the stage gravity direction (emmap.c: grGetGravity(&pos, &gravity_dir)); air states set accel = gravity_dir * attr.gravity */
    EmPass pass;                        /* 0x05D4: the course-path follow state (empass.c); Enemy_Create clears it alone */
    s32 superjump_coll_delay;           /* 0x0888: frames emSuperJump_Coll waits before its landing / distance checks (8 at emSuperJump_Enter) */
    s32 rail_id;                        /* 0x088C: the rail being ridden: the id grGetRailPoint / grGetRailLength /
                                         * grGetRailThrustParam take, next_rails[grGetNextRail(rail_id)] at its end
                                         * (emRailRun_Phys); -1 = none (Enemy_Create), else the face id
                                         * mpGetSavedRailContact returns (emmap.c) */
    u8 pad890[0x894 - 0x890];
    s32 next_rails[3];                        /* 0x0894: the rail_id rail's next rail ids (grGetNextRails copies GrRailItem next_rail); rail_id = next_rails[grGetNextRail(rail_id)] (emRailRun_Phys) */
    u8 pad8A0[0x8A4 - 0x8A0];
    f32 rail_length;                    /* 0x08A4: the rail_id rail's spline length (grGetRailLength) */
    f32 rail_t;                         /* 0x08A8: the spline parameter along rail_id (0..1: times rail_length is the
                                         * distance; + rail_step per frame, emRailRun_Phys); mpGetSavedRailContact
                                         * returns it with the face */
    f32 rail_step;                      /* 0x08AC: rail_t's step per frame (attr.speed / rail_length; emRailRun_Phys adds it) */
    f32 var_rail_thrust;                /* 0x08B0: the rail's thrust at rail_t; the machines accelerate by it, no enemy reader */
    Vec3 rail_up;                       /* 0x08B4: the rail point's up: grGetRailPoint(rail_id, &rail_pos, &rail_dir, &rail_up, rail_t), Enemy_SetOrientation's up (emRailRun_Enter) */
    Vec3 rail_dir;                          /* 0x08C0: the rail point's dir: Enemy_SetOrientation(p, &rail_dir, &rail_up) */
    Vec3 rail_pos;                      /* 0x08CC: the rail point's position (grGetRailPoint) */
    Vec3 rail_ofs;                      /* 0x08D8: (pos - up * saved_ground_offset) - rail_pos when the rail is taken (emRailRun_Enter), faded out by rail_ofs_weight */
    f32 rail_ofs_weight;                /* 0x08E4: 1 when the rail is taken, -0.05 per frame to 0 (emRailRun_Phys) */
    s32 rail_cooldown;                  /* 0x08E8: frames before a rail can be taken again: 10 at the rail exit
                                         * (emRailRun_End), counted down in emmap.c, which clears rail_id at 0
                                         * and takes a rail only at <= 0 */
    s32 slide_timer;                    /* 0x08EC: karchipelago docs slide_timer (30 frames; friction 1 / slide_timer, emGondola_Phys) */
    Vec3 gondola_ofs;                   /* 0x08F0: pos - the gondola yaku point at the grab (emGondola_Enter);
                                         * emGondola_Phys moves the enemy to that point + gondola_ofs, shrinking it by 1
                                         * / slide_timer per frame */
    CoursePos course_pos;                     /* 0x08FC: the spawn desc's course position (Enemy_InitWork); no reader */
    s32 ground_or_air;                  /* 0x0908: 0 on the ground (Enemy_SnapToGround), 1 in the air (accel = gravity_dir * attr.gravity); EnemyActor_CombatMovement switches on EnemyPath_GroundMove / EnemyPath_AirMove */
    u8 pad90C[0x918 - 0x90C];
    EmAimSave aim[2];                  /* 0x0918: two joint aims (Enemy_AimJointAt / Enemy_YawJointAt save, Enemy_TurnJointBack eases, Enemy_RestoreJointAim restores dir / up and clears) */
    struct HSD_JObj* extra_jobj;              /* 0x0950: a JObj loaded by emSuperJump_Enter (HSD_JObjLoadJoint), animated by emSuperJump_Anim, unref'd by emSuperJump_End / Enemy_FreeExtraJObj */
    struct HSD_GObj* shadow_gobj;       /* 0x0954: the shadow GObj (SimpleShadow_CreateGObj(0), created on demand) */
    s32 visible;                        /* 0x0958 the joint tree's shown state: Enemy_SetVisible stores its flag with the JObj hidden bit (0x10) cleared / set,
                                           Enemy_Show / Enemy_Hide set 1 / 0; the shadow is only drawn
                                           while it is set (Enemy_UpdateShadowSizeAndVis, emMeteo_UpdateShadow) */
    f32 ground_offset;                  /* 0x095C: the height kept above the ground (emmap.c snaps pos to the hit point + up * it; Enemy_SnapToGround(p, ground_offset)); attr.ground_offset at create */
    f32 saved_ground_offset;            /* 0x0960: ground_offset saved while riding a rail (emRailRun_Enter saves it and sets 0.1), restored by emRailRun_End */
    f32 movement_speed;                 /* 0x0964: karchipelago docs movement_speed (EnemyPath_GroundMove returns at once when 0) */
    f32 speed_max;                      /* 0x0968: the course-path speed limit: attr.speed_max (+ speed_rand) over the
                                         * spline length (EnemyPath_StartMove, EnemyPath_UpdateSpeed clamps
                                         * |movement_speed| to it) */
    f32 speed_min;                      /* 0x096C: the course-path minimum speed: attr.speed (+ speed_rand) over the
                                         * spline length; movement_speed starts there (EnemyPath_StartMove) and
                                         * EnemyPath_UpdateSpeed keeps |movement_speed| above it */
    f32 speed_accel;                    /* 0x0970: attr.speed_accel over the spline length: added to movement_speed each frame (EnemyPath_UpdateSpeed) */
    f32 idle_wander_speed;              /* 0x0974: karchipelago docs idle_wander_speed (movement_speed = idle_wander_speed * scale) */
    f32 wander_speed_step;                           /* 0x0978: Enemy_UpdateWanderSpeed: idle_wander_speed's per-frame step toward a random value in [lo, hi], over wander_timer frames */
    f32 wander_timer;                   /* 0x097C: Enemy_UpdateWanderSpeed's frames left for wander_speed_step (set to
                                         * its frames argument when 0, counts down to 0); -1 turns the wander off
                                         * (Enemy_InitWork, Enemy_StopWander) */
    f32 speed_rand;                     /* 0x0980: attr.speed_rand * HSD_Randf(): added to the start / min / max speeds (EnemyPath_StartMove) */
    s32 x984;                           /* 0x0984: 0xFFFF0000 at create (Enemy_InitWork) */
    s32 x988;                           /* 0x0988: -1 at create (Enemy_InitWork) */
    u8 pad98C[0x994 - 0x98C];
    s32 damage;                         /* 0x0994: damage taken (Enemy_AddDamage adds the hit's taken amount, capped at
                                         * 9999); the hit collision only runs while it is below attr.hp_threshold
                                         * (Enemy_UpdateHitColl); reset every frame for kinds >= 0x4C (Enemy_CullThink),
                                         * which test damage_total instead (= ItWork / WnWork.damage) */
    s32 damage_total;                   /* 0x0998: damage taken, never reset (Enemy_AddDamage, cap 9999): the bosses
                                         * compare it with attr.hp_threshold (Tac, Dyna Blade, Meteo);
                                         * Enemy_GetDamageTotal / Enemy_SetDamageTotal carry it over to the next Dyna
                                         * Blade */
    s32 knockback_source_kind;          /* 0x099C: -1 at Enemy_Create; Enemy_ApplyKnockback / DynaBlade_ThrowItems switch on it (karchipelago docs name) */
    s32 var_frame_damage;               /* 0x09A0: zeroed only, at spawn and at the end of Enemy_DmgApply (ItWork.var_frame_damage) */
    u8 pad9A4[0x9A8 - 0x9A4];
    struct EmWork* saved;                /* 0x09A8: a saved copy of the work (Enemy_RestoreWork restores it, keeping the current motion vectors) */
    u8 pad9AC[0x9B8 - 0x9AC];
    f32 var_restore_anim_frame;         /* 0x09B8: the frame the saved animation is restored at */
    f32 var_restore_anim_rate;          /* 0x09BC: ... and its rate */
    s32 death_effect;                   /* 0x09C0: effect id efRequest'ed at the death (EnemyKnockback_DeathThink, emRemoved_Anim; then -1); karchipelago docs: death VFX */
    SfxId death_sfx;                    /* 0x09C4: sound id Enemy_PlaySFX'ed at the death (emRemoved_Anim, then -1); karchipelago docs: death SFX */
    s32 state_frames;                   /* 0x09C8: frames since the defeat (Enemy_EnterRemoved: 0, or -600 for kinds
                                         * 0x48..0x4A until their joint check) or knockback (Enemy_ApplyKnockback)
                                         * began, counted up by emRemoved_Anim (destroys past 120) and
                                         * EnemyKnockback_TickStun (an effect every 5) */
    Vec3 kb_dir;                        /* 0x09CC: the knockback direction, normalised (Enemy_ApplyKnockback); vel = kb_dir * kb_launch when the stun ends (EnemyKnockback_DeathThink) */
    f32 kb_launch;                      /* 0x09D8: = EmCommonData.kb_launch[tier] (Enemy_ApplyKnockback); the knockback launch speed (EnemyKnockback_DeathThink) */
    Vec3 stun_pos;                      /* 0x09DC: pos when the knockback starts (Enemy_ApplyKnockback); pos is held there while stun_frames >= 0, unless an attacking rider (rider_kind 0) carries it at rider_ofs from himself (EnemyKnockback_DeathThink) */
    Vec3 rider_pos;                          /* 0x09E8: a rider's position (plGetPosition(attacker_ply) / Rider_GetPos(rider), EnemyKnockback_DeathThink) */
    Vec3 rider_ofs;                     /* 0x09F4: pos - the hitting rider's pos (Enemy_ResolveDamage, 0 for other
                                         * sources): while knocked back by a rider the enemy is carried along, pos =
                                         * rider_pos + rider_ofs (EnemyKnockback_DeathThink) */
    Vec3 stun_shake;                    /* 0x0A00: added to pos and negated every stun frame (EnemyKnockback_DeathThink); (tier + 1) * a random-sign constant per axis (Enemy_ApplyKnockback) */
    struct HSD_GObj* rider;              /* 0x0A0C: the attacker's GObj: its rider when rider_kind is 0, a weapon when 5 (Rider_GetPos / GetVel / GetForward, RiderGObj_GetPly: emknockback.c, Enemy_ApplyKnockback) */
    s32 rider_kind;                     /* 0x0A10: the knockback_source_kind of the GObj in rider: Enemy_ResolveDamage copies the source kind and turns a
                                         *  machine (1) or a homing weapon of kinds 12 / 13 owned by a rider / machine
                                         *  (5) into its rider (0); the knockback code switches on it to read rider
                                         *  (emknockback.c, emmap.c, emdyna.c) */
    s32 attacker_ply;                   /* 0x0A14: the player whose hit last damaged the enemy (Enemy_ResolveDamage from the damage log's attacker, the same
                                         *  three getters as ItWork.attacker_ply; 5 = none); Enemy_DmgApply passes it to
                                         *  Enemy_StartAttackerAccelBonus, the held and knocked-back states follow / rumble
                                         *  that player (plGetPosition, EnemyActor_RumblePlayer) */
    s32 stun_frames;                    /* 0x0A18: = EmCommonData.stun_frames[tier] (Enemy_ApplyKnockback), counted down by EnemyKnockback_TickStun (karchipelago docs name) */
    s32 tier;                           /* 0x0A1C: the EmCommonData row (Enemy_ClassifyDamageTier(Enemy_ScaleDamage(..)), Enemy_ApplyKnockback); the docs' damage response tier */
    s32 var_avoid_kind;                           /* 0x0A20: write-only (1 / 2 with avoid_enemy by damage kind, Enemy_ResolveDamage) */
    struct HSD_GObj* avoid_enemy;              /* 0x0A24: an enemy GObj Enemy_ApplyKnockback moves away from (knockback_source_kind == 3) */
    s32 death_timer;                    /* 0x0A28: karchipelago docs death_timer (EnemyKnockback_DeathThink: frees the GObj past 30) */
    f32 anim_speed_scale;               /* 0x0A2C: karchipelago docs anim_speed_scale (EnemyKnockback_UpdateAnimRate: the AObj rate, decays to a floor) */
    u8 padA30[0xA3C - 0xA30];
    s32 ef_group[2];                    /* 0x0A3C: effect groups (Enemy_AllocEfGroups: efAllocGroup each; efRequest's group argument; Enemy_FreeEfGroups kills /
                                         *  frees them and stores -1), as VcWork.ef_group */
    u8 padA44[0xA48 - 0xA44];
    u64 var_effect_key;                 /* 0x0A48: only cleared, beside ef_group (Enemy_AllocEfGroups), as ItWork.effect_key */
    u8 padA50[0xA58 - 0xA50];
    EmWorkSfx sfx;                      /* 0x0A58: the sound slots and the emitter (Enemy_FreeAudio copies the start values of all five words at once) */
    u8 padA6C[0xA70 - 0xA6C];
    u64 effect_key;                     /* 0x0A70: an effect key (efRequest result: EventActor_SpawnEffect,
                                         * Meteor_HitTransition; removed with efDestroyByKey in emMeteoHit_Coll);
                                         * 0 at create (Enemy_InitWork) */
    s32 out_of_cone_frames;             /* 0x0A78: consecutive frames with cone_state 2 (Enemy_CullThink; 0 otherwise and for kinds >= 0x4C) */
    s32 fade_frames;                    /* 0x0A7C: frames of the alpha fade-out: alpha -= 1.0 / fade_frames per frame (Enemy_FadeOutProc; refs/kar_wj name) */
    Vec3 bound_center;                  /* 0x0A80: the centre of the area the enemy is kept in (EmSpawnDesc.bound_center, Enemy_InitWork) */
    f32 bound_radius;                   /* 0x0A8C: that area's radius: Enemy_StEnvColl pulls pos back onto the xz circle of this radius
                                         * around bound_center; -1 = unbounded (Enemy_GroundEnvColl / Enemy_AirEnvColl then use the env sphere, and
                                         * only unbounded enemies take a course path, EnemyPath_Init) */
    struct LbCbNode* cb_list;           /* 0x0A90: a game/lbcblist.h callback list (Enemy_AddCallback appends,
                                         * Enemy_RemoveCallback unlinks by key; the guided weapon registers on its
                                         * target, wnguided.c), run and freed by lbCbListRun (emanim.c); =
                                         * RdWork.cb_list */
    f32 move_step;                           /* 0x0A94: the attr->motion_mode motion step: an angle step (mode 1, orbit_angle += move_step) or a speed (mode 2) (Enemy_InitWork, EnemyActor_FlyMovement) */
    f32 orbit_angle;                           /* 0x0A98: mode 1: the angle about up_initial (EnemyActor_FlyMovement) */
    Vec3 orbit_offset;                          /* 0x0A9C: mode 2: the offset from pos_initial (EnemyActor_FlyMovement) */
    Vec3 move_dir;                          /* 0x0AA8: mode 2: the move direction; the desc dir at create (Enemy_InitWork, EnemyActor_FlyMovement) */
    EmWorkFn fadein_cb;                      /* 0x0AB4: run by Enemy_FadeInProc when the fade-in ends, instead of its state change (emScarfy_Create: emScarfy_OnFadeIn) */
    EmStateCallbacks cb;                /* 0x0AB8: the state's callbacks (Enemy_ActionStateChange copies the row's) */
    EmWorkFn per_type_cb;               /* 0x0AC8: run by proc 7 (Enemy_TriggerThink) before the collision update; cleared by every state change (karchipelago docs name) */
    EmDamageFn var_default_damage_cb;                    /* 0x0ACC: = damage_cb in the creates that set one; write-only */
    EmDamageFn damage_cb;                    /* 0x0AD0: the damage hook (Enemy_DmgApply; NULL: EnemyKnockback_Default) */
    EmWorkFn draw_cb;                      /* 0x0AD4: run by Enemy_GX in the draw passes; cleared by a state change without flag 0x10 */
    u8 padAD8[0xADC - 0xAD8];
    EmWorkFn var_superjump_end_cb;                      /* 0x0ADC: run by emSuperJump_End (NULL: EventActor_Destroy); the kind's EmKindDesc.var_resume (or the state enter it calls) in the 11 creates that set it; set together with rail_exit_cb and yaku_release_cb */
    EmWorkFn rail_exit_cb;                      /* 0x0AE0: run by emRailRun_End (NULL: EventActor_Destroy); emRailRun_End ends a rail ride (restores ground_offset from saved_ground_offset, clears rail_phase) */
    EmWorkFn yaku_release_cb;                      /* 0x0AE4: run by Enemy_ReleaseFromYaku (NULL: EventActor_Destroy); Enemy_ReleaseFromYaku is the gondola yaku letting the enemy go (gryakugondola.c: vel = v, yaku_gobj cleared) */
    u8 padAE8[0xAEC - 0xAE8];
    u8* custom_death_callback;          /* 0x0AEC: karchipelago docs name: run by EnemyKnockback_DeathThink on death instead of the default (emBombbone / emdayl.c creates) */
    u32 cmd_vars[4];                    /* 0x0AF0: the anim-script variables (EnemyScript_SetVariable stores the command's value in cmd_vars[idx], as
                                         *  RiderScript_SetVariable does for RdWork; Melee Fighter::cmd_vars) */
    ScriptSignals script_signals;       /* 0x0B00: zeroed whole by Enemy_Create; the script command EnemyScript_SetSignal sets frame_signal (with script_timer) / b20 */
    f32 script_timer;                   /* 0x0B04: the script timer when the frame command EnemyScript_SetSignal ran with arg 0 (it sets
                                         *  script_signals.frame_signal with it), as ItWork.script_timer /
                                         *  RdWork.script_timer */
    /* 0x0B08 */
    u8 hidden : 1;                      /* 0x80: set by EventActor_Hide (with EventActor_DisableRendering) and at spawn (enemy.c), cleared by
                                         *  EventActor_SetVisibility; Enemy_CanDespawn skips hidden actors (KAR mod
                                         *  docs: "invisible", bit 7 of +0xB08) */
    u8 fading_out : 1;                  /* 0x40: the fade-out runs: set only by Enemy_StartFadeOut (the fade-out start, with fade_frames); the Tac / Dyna
                                         *  escapes start it only while clear (emTacEscape_Phys, emdyna.c) */
    u8 coll_desc_dirty : 1;             /* 0x20: Enemy_ActionStateChange re-points the hurt object's segments at the joints (Enemy_RefreshCollisionSegments,
                                         *  which clears it) while set; cleared at spawn and by Enemy_InitHurtData; no
                                         *  setter in C (= RdWork / VcWork / ItWork / WnWork coll_desc_dirty) */
    u8 render_disabled : 1;             /* 0x10: set only by EventActor_DisableRendering, cleared by EventActor_EnableRendering, Enemy_Create,
                                         *  Enemy_ReleaseFromCannon / Enemy_ReleaseFromYaku;
                                         *  EventActor_IsInhalable returns 0 while set (KAR mod docs: "rendering
                                         *  disabled", bit 4 of +0xB08) */
    u8 in_cone : 2;                     /* 0x0C: pos is inside an active grzgene checker's forward cone (Enemy_CullThink: !Enemy_IsOutsideView,
                                         *  = !grZGeneIsPosOutOfView); 1 for kinds >= 0x4C */
    u8 cone_state : 2;                  /* 0x03: 1 inside a checker cone, 2 outside (Enemy_CullThink each frame; 0 at spawn): lifetime only runs out while 2 and
                                         *  over 200 from every active checker, the hit collision runs while 1
                                         *  (Enemy_UpdateHitColl), Enemy_CanDespawn frees an expired 2 */
    /* 0x0B09 */
    u8 prev_cone_state : 2;             /* 0xC0: last frame's cone_state (Enemy_CullThink copies it first); EnemyPath_GroundMove probes 50 instead of 10 down
                                         *  while it was 2 */
    u8 in_view : 1;                     /* 0x20: the GX pass 3 camera test (Enemy_GX: Enemy_IsInView, 1 at spawn); the draw passes skip the enemy while clear (=
                                         *  RdWork / VcWork in_view) */
    u8 lod : 2;                         /* 0x18: the model detail level Enemy_UpdateLod picks from the projected size on
                                         *  screen (0: above attr lod_dist0, 1: above lod_dist1, 2: smaller; 0 as well
                                         *  for a kind >= 0x4C with a player within 50), the visibility tables index by
                                         *  it; Enemy_UpdateShadowSizeAndVis switches on it */
    u8 ground_probed : 1;               /* 0x04: ground_face is this frame's: cleared each frame by Enemy_CullThink, set after the path code's ground ray
                                         *  (empass.c) and by the env-sphere probes on an Under contact (emmap.c);
                                         *  Enemy_GroundEnvColl casts its own ray only while clear (then clears it), the
                                         *  air probe runs its landing callback only while set */
    u8 ease_side : 1;                   /* 0x02: EnemyPath_Advance eases pass.side toward side_target (0.2 a frame); EnemyPath_StartMove / EnemyPath_SetEaseSide */
    u8 ease_ground_offset : 1;          /* 0x01: EnemyPath_Advance eases ground_offset toward Enemy_GetGroundOffset (0.2 a frame); EnemyPath_StartMove */
    /* 0x0B0A */
    u8 coll_response : 1;               /* 0x80: the env sphere runs mpRunDefaultCollisionResponse (mpresponse kinds 7 / 0x2F) instead of
                                         *  mpRunPassThroughCollisionResponse (0 / 0) (emmap.c
                                         *  Enemy_GroundEnvColl / Enemy_AirEnvColl; Enemy_UpdateEnvColl only runs
                                         *  with it), as ItWork coll_mode 1 vs 2; set when knocked back
                                         *  (Enemy_ApplyKnockback) and by the kinds' fall / launch code */
    u8 superjump_phase : 2;             /* 0x60: 0 none, 1 riding the super-jump joint (emSuperJump_Enter loads extra_jobj), 2 its anim ended and the enemy was
                                         *  launched (emSuperJump_Anim); emSuperJump_End clears it; no new super jump
                                         *  while set (emmap.c), EnemyPath_IsNearGoal allows 300 instead of 100
                                         *  */
    u8 rail_phase : 2;                  /* 0x18: 0 none, 1 riding rail_id (emRailRun_Enter; emRailRun_Phys steps rail_t only then), 2 ran off the last rail
                                         *  (emRailRun_Phys, then emRailRun_End clears it); no new rail while set
                                         *  (emmap.c) */
    u8 off_course : 1;                  /* 0x04: grFindNearestRangePosition found no course spline at pos (EnemyPath_FindNearestSpline, EnemyPath_GroundMove,
                                         *  EnemyPath_AttachOnLand keep pos); Enemy_CullThink destroys the enemy the
                                         *  next frame */
    u8 remove_request : 1;              /* 0x02: set by a frame command of the die / bomb animation (scripts); the
                                         *  state's Anim callback then destroys the enemy (Scarfy, Bombbone) or enters
                                         *  the removed state (Broom); cleared on entering the state */
    u8 b01 : 1;                         /* only set (Enemy_InitWork) */
    /* 0x0B0B */
    u8 : 1;
    u8 var_upright : 1;         /* 0x40: set at create */
    u8 shadow_placed : 1;               /* 0x20: Enemy_UpdateShadowSizeAndVis placed the shadow volume this frame (a ground hit within its reach under the
                                         *  enemy); 1 at spawn */
    u8 shadow_active : 1;               /* 0x10: set by EventActor_SetShadowActive, cleared by EventActor_ClearShadowActive; Enemy_UpdateShadowSizeAndVis
                                         *  recomputes it each frame (shadow_placed and visible) */
    u8 no_lock_on : 1;                  /* 0x08: the homing weapons skip it (Enemy_CanBeLockedOn returns !it; wnguided.c wnGuidedFindTarget's
                                         *  enemyInSightDist); set while dying (Enemy_EnterRemoved), captured
                                         *  (EventActor_OnCapture), knocked back (Enemy_ApplyKnockback), in a cannon /
                                         *  gondola, for kinds 0xE / 0x26 / 0x3E (Gordo) and 0x48..0x4E
                                         *  (Enemy_ActionStateChange) and at the dtor; cleared by Enemy_InitWork and at
                                         *  the super jump / rail exits (emSuperJump_End, emRailRun_End) */
    u8 pitch_follow : 1;                /* 0x04: EnemyPath_GroundMove pitches the enemy by the pass hist (pitch_up) and records it (Enemy_RecordPassHistory);
                                         *  set / cleared by EnemyPath_EnablePitch / EnemyPath_DisablePitch */
    u8 : 2;
    f32 hold_dist0;                           /* 0x0B0C: held by a rider (EventActor_OnCapture): the rider-point distance at the grab */
    f32 hold_dist;                           /* 0x0B10: the current distance (emCapture_PostColl) */
    f32 hold_scale;                           /* 0x0B14: the model scale (1 at create; emCapture_PostColl shrinks it to hold_scale_min as hold_dist / hold_dist0 falls to 0) */
    f32 hold_scale_min;                           /* 0x0B18: the smallest scale (EventActor_OnCapture) */
    s32 hold_scaling;                           /* 0x0B1C: 1 while the held scale runs (EventActor_OnCapture / emCapture_PostColl) */
    s32 inhale_timer;                   /* 0x0B20: frames since the grab; past 120 the GObj is freed (emCapture_Coll; karchipelago docs name) */
    s16 target_player_idx;              /* 0x0B24: karchipelago docs name: EnemyActor_FindNearestPlayer's nearest player (-1 = none) */
    s16 retarget_cooldown;              /* 0x0B26: karchipelago docs name: retarget_min + HSD_Randi(retarget_max - retarget_min) */
    f32 turn_blend;                     /* 0x0B28: 1 when the enemy is pushed back onto its bound sphere (emmap.c),
                                         * then -0.05 per frame: EnemyActor_TurnMovement faces lerp(turn_to_dir,
                                         * turn_from_dir, it); EnemyActor_FindNearestPlayer waits for 0 */
    Vec3 turn_from_dir;                 /* 0x0B2C: dir when turn_blend started (emmap.c; dir at spawn): the facing the turn eases out of */
    Vec3 turn_to_dir;                   /* 0x0B38: unit vector the turn ends on (EnemyActor_TurnMovement): away from the nearest player
                                         * (EnemyActor_FindNearestPlayer: pos - the player's), back into the bound sphere (emmap.c) or
                                         * dir at spawn. The karchipelago docs call it chase_direction, but no writer points it at a player. */
    u8 padB44[0xB48 - 0xB44];
    union {                             /* 0x0B48: per enemy kind */
        u8 raw[0x70];
        EmTail_Broom broom;
        EmTail_Scarfy scarfy;
        EmTail_Sword sword;
        EmTail_Cappy cappy;
        EmTail_CappyHat cappyHat;
        EmTail_Elephant elephant;
        EmTail_Gordo gordo;
        EmTail_Bombbone bombbone;
        EmTail_Pichicri pichicri;
        EmTail_Dayl dayl;
        EmTail_Codayl codayl;
        EmTail_Shaturn shaturn;
        EmTail_DeeTruck deetruck;
        EmTail_Dee dee;
        EmTail_Tac tac;
        EmTail_Dyna dyna;
        EmTail_Meteo meteo;
    } kind_tail;
    union {                             /* 0x0BB8: common to every kind */
        s32 dbg_draw_flags;                       /* the debug menu (dbEnemyInput) stores its draw-flag byte as the whole word */
        struct {
            u8 padBB8[0xBBB - 0xBB8];
            DrawSwitch draw_switch;     /* 0x0BBB: Enemy_GX's draw switches (model: set by Enemy_InitWork) */
        };
    };
    u8 padBBC[0xBC0 - 0xBBC];
} EmWork; /* size 0xBC0 */

/* the enemy state/motion helpers (enemy.c), as their callers declare them.  */
#ifdef __cplusplus
extern "C" {
#endif
struct HitDamage;
struct HSD_JObj;
void Enemy_ActionStateChange(EmWork* p, s32 state, f32 frame, s32 flags, f32 rate, f32 blend);
void Enemy_ClearAccelAndVelocity(EmWork* p);
void Enemy_RestoreJointAim(EmWork* p, struct HSD_JObj* jobj);
void EventActor_Hide(EmWork* p);
void EventActor_SetVisibility(EmWork* p);
void Enemy_FadeIn(EmWork* p);
s32 EventActor_JObjCheck(EmWork* em);
s32 Enemy_IsOutsideView(EmWork* p);
/* emlib.c: hides the joint trees of the enemy and of its linked enemy (linked_enemy), then
 * Game_HideEnemyAbility and visible = 0 (Enemy_Show is the show counterpart: Game_ShowEnemyAbility, visible = 1). */
void Enemy_Hide(struct HSD_GObj* gobj);
/* enemy joint helpers : Enemy_ShowJObj = HSD_JObjClearFlagsAll(jobj, 0x10) (show the tree), Enemy_HideJObj sets 0x10. */
void Enemy_ShowJObj(struct HSD_JObj* jobj);
void Enemy_HideJObj(struct HSD_JObj* jobj);
/* emmap.c; the callers ignore its s32 result. */
s32 Enemy_SnapToGround(EmWork* p, f32 t);  /* the definer returns 1 when the downward raycast found a ground face, else 0; no caller reads it */
/* emmap.c: update the env sphere and the ground face; Enemy_GroundEnvCollOrFall runs cb (ground_or_air = 1) when
 * no ground was found, Enemy_AirEnvCollOrLand runs cb (ground_or_air = 0) when one was (callers: emtac.c,
 * emTac). */
void Enemy_GroundEnvCollOrFall(EmWork* p, EmWorkFn cb);
void Enemy_AirEnvCollOrLand(EmWork* p, EmWorkFn cb);
/* more enemy helpers . */
void Enemy_SetJointAnimRate(EmWork* p, s32 i, f32 rate); /* joint i's anims at rate (the vehicle parts pass their parent's frame rate) */
void emVclDeeTruck_CopyParentState(EmWork* p);
/* the enemy common data: the first word of the emDataAll archive (emLoadCommon: emCommonData =
 * *stc_emDataAll).  Members by their readers; the 4-entry rows are indexed by EmWork.tier (Enemy_ApplyKnockback) and
 * Enemy_ClassifyDamageTier maps a value onto that index by tier_threshold. */
typedef struct EmCommonData {
    f32 global_scale;                   /* 0x00: -> EmWork.global_scale, a factor of every enemy's scale (Enemy_InitWork; karchipelago docs global_enemy_scale) */
    f32 damage_scale;                   /* 0x04: Enemy_ScaleDamage's factor (karchipelago docs name) */
    f32 tier_threshold[3];              /* 0x08: Enemy_ClassifyDamageTier: below [0] -> tier 0, [1] -> 1, [2] -> 2, else 3 (karchipelago docs name) */
    u8 pad14[0x30 - 0x14];
    s32 hit_iframes[4];                 /* 0x30: Enemy_ApplyKnockback: the post-hit intangibility base per tier (karchipelago docs name) */
    f32 hit_iframes_scale[4];           /* 0x40: Enemy_ApplyKnockback (by Enemy_GetPlayerNum(), not the tier; karchipelago docs name) */
    f32 kb_launch[4];                   /* 0x50: -> EmWork.kb_launch (Enemy_ApplyKnockback; karchipelago docs name) */
    f32 stun_frames[4];                 /* 0x60: -> EmWork.stun_frames (Enemy_ApplyKnockback; karchipelago docs name) */
    f32 human_num_scale[3];             /* 0x70: -> EmWork.human_num_scale, by gmGetHumanPlayerNum()'s human player count 1, 2, 3+ (Enemy_InitWork) */
    f32 hold_scale_limit;                            /* 0x7C: the held scale limit (EventActor_OnCapture) */
    f32 detect_range;                   /* 0x80: EnemyActor_FindNearestPlayer's acquisition radius (karchipelago docs name) */
    f32 wall_hit_rumble_dist;                /* 0x84: the enemy's bounce off a collision face (the SFX_emy_kabe_hit1..3 sounds): an attacking rider closer than it gets effect 1 and EnemyActor_RumblePlayer (as EmMeteoParams.rumble_dist) */
    f32 death_rumble_dist;                   /* 0x88: the enemy's death: an attacking rider (rider_kind 0) closer than it gets effect 2 and EnemyActor_RumblePlayer */
    f32 var_kb_up_dist;                            /* 0x8C: emknockback.c */
    f32 leash_range;                    /* 0x90: EnemyActor_FindNearestPlayerFOV's argument in the kinds' states (karchipelago docs name) */
    s32 retarget_min;                   /* 0x94: EnemyActor_FindNearestPlayer: EmWork.retarget_cooldown = retarget_min + HSD_Randi(retarget_max - retarget_min) (docs) */
    s32 retarget_max;                   /* 0x98 */
} EmCommonData;
extern EmCommonData* emCommonData;
/* the emDataAll archive's root (emLoadCommon loads it into stc_emDataAll) */
typedef struct EmDataAll {
    EmCommonData* common;               /* 0x0: -> emCommonData (emLoadCommon) */
    ScriptEntry* colanims;              /* 0x4: the common colour-anim scripts (Enemy_ApplyColAnim: lbcolanim_Apply) */
    u32** cmds;                         /* 0x8: 8 frame-command scripts emLoadEnemyData stores into EmData.anims[0..7].cmds of
                                           every loaded archive's slot 0, 1 and 4 kinds */
} EmDataAll;
extern EmDataAll* stc_emDataAll;

/* the em functions whose file is not pinned by a DOL file string (0x801FD118..0x802026D4 enemy.c / emanim.c /
 * emparts.c, 0x80202B88..0x8020335C, 0x802038C4..0x802070B8 emupdate.c / emcamera.c / empass.c, and the per-kind code
 * 0x8020B490..0x8021F128, which has no file string), address order. */
struct HSD_GObj;
/* the enemy archive tables: enemy_dat_resource_table (.data 0x804B2204, 22 archives) names each archive and its data
 * root (EmBroomData.dat / emBroomDataGroup ...); emKindArchiveTable (.data 0x804B22B4, one per kind, 0x4F) gives the
 * kind's archive (idx) and its slot in that root (type). emLoadEnemyData loads archive idx into emArchiveData[idx] once
 * (emArchiveLoaded[idx] = 1); emGetKindData returns root[type]. */
typedef struct EmKindArchive {
    s32 idx;
    s32 type;
} EmKindArchive; /* an entry of emKindArchiveTable (.data 0x804B22B4) */
extern T_804ADBC0 enemy_dat_resource_table[]; /* game/lbarchive.h */
extern EmKindArchive emKindArchiveTable[];
extern EmData** emArchiveData[];
extern u8 emArchiveLoaded[];
void emLoadEnemyData(s32 kind);
void emLoadCommon(void);
char* Enemy_GetFilename(s32 id);
void Enemy_LoadModel(EmWork* p);
BOOL Enemy_VecEqual(Vec3* a, Vec3* b);
EmData* emGetKindData(s32 kind);                   /* the kind's data (Enemy_InitWork: EmWork.data) */
void Enemy_SetVelAlongDir(EmWork* p, f32 s);
/* the callers compute accel and max_fall_speed; the body clamps vel by attr.max_fall_speed and reads neither */
void Enemy_ClampFallSpeed(EmWork* p, Vec3* accel, f32 max_fall_speed);
void EventActor_SharedUpdate(EmWork* p);
s32 EnemyActor_FindNearestPlayerAhead(Vec3* pos, Vec3* dir, f32 ang, f32 maxd);
s32 EnemyActor_FindPlayerInRangeFwd(Vec3* pos, Vec3* dir, f32 lim, f32 maxDist);
s32 EnemyActor_FindDiveTarget(EmWork* p, f32 lim, f32 maxDist);
s32 EnemyActor_PlayerAheadDist(EmWork* p, s32 i, f32* out); /* player i ahead / behind the enemy, *out = the distance along dir */
/* EnemyActor_GetPlayerSideDist: the player is on this side of the enemy (the sign of its distance along up x dir); -1 no rider */
typedef enum EnemySide {
    ENEMY_SIDE_LEFT = 2,
    ENEMY_SIDE_RIGHT = 3
} EnemySide;
s32 EnemyActor_GetPlayerSideDist(EmWork* p, s32 i, f32* out);
f32 Enemy_VecDistance(Vec3* a, Vec3* b);
void Enemy_StartFadeOut(EmWork* p, s32 fade_frames);
void Enemy_SetVisible(EmWork* p, struct HSD_JObj* j, u32 flag);
void Enemy_FadeOutProc(struct HSD_GObj* gobj);
void Enemy_FadeOut(EmWork* p);
void fn_Enemy_RumbleAll(s32 a, s32 b);
f32 Enemy_GetGroundOffset(EmWork* p);
s32 EnemyActor_FindNearestPlayerWithin(EmWork* p, f32 best);
f32 EnemyActor_DistToPlayer(s32 i, Vec3* pos);
void Enemy_CreateSimpleShadowGObj(EmWork* p);
void EventActor_SetShadowActive(EmWork* p);
void EventActor_ClearShadowActive(EmWork* p);
void Enemy_CreateShadow(EmWork* p);
void Enemy_UpdateSimpleShadowRender(EmWork* p);
void Enemy_SetShadowRender(EmWork* p, s32 on);
void Enemy_FreeShadow(EmWork* p);
void Enemy_UpdateShadowSizeAndVis(EmWork* p);
void Enemy_RunCallbacks(struct EmWork* p); /* runs and frees cb_list (lbCbListRun) */
/* the enemy's keyed callback list (EmWork.cb_list, game/lbcblist.h): add {key, cb} / remove key's entries */
void Enemy_AddCallback(struct HSD_GObj* gobj, void* key, void (*cb)(void* key));
void Enemy_RemoveCallback(struct HSD_GObj* gobj, void* key);
s32 Enemy_IsCarriedByGimmick(EmWork* p);
void Enemy_AllocKindWork(EmWork* p);
void Enemy_InitParam(EmWork* d);
void Enemy_ReloadParam(EmWork* d);
void Enemy_InitKindWorkPool(void);
void Enemy_RemoveJobjAnim(EmWork* p);
f32 Enemy_GetJointAnimEndFrame(EmWork* p);
void Enemy_SetFrameCommandStream(EmWork* p, u32* cmds);
void Enemy_ResetScript(EmWork* d);
void EnemyColAnimScript_RunCmd(void* a, void* b, s32 id);
void Enemy_ApplyColAnim(EmWork* p, s32 a, s32 b);
void Enemy_ResetColAnim(EmWork* d);
void Enemy_ColAnimThink(EmWork* p);
void Enemy_ResetAllColAnim(EmWork* d);
void Enemy_FreeColAnim(EmWork* d);
Script2* Enemy_GetTopColAnimSlot(EmWork* p);
void Enemy_UpdateTrigger(EmWork* p);
void Enemy_InitTrigger(EmWork* p);
void Enemy_RefreshCollisionSegments(EmWork* p);
void Enemy_InitHurtData(EmWork* p);
void Enemy_FreeCollisionHandle(EmWork* p);
void Enemy_CheckRiderCollision(EmWork* p);
void Enemy_CheckMachineCollision(EmWork* p);
void Enemy_CheckEventActorCollision(EmWork* p);
void Enemy_CheckStageHazardColl(EmWork* p);
void Enemy_ResolveDamage(EmWork* p);
void Enemy_CacheParts(EmWork* anim);
void Enemy_InitDisplayGroups(EmWork* anim);
void Enemy_AddHitIcon(EmWork* p, s32 a);
void Enemy_StartAttackerAccelBonus(EmWork* p, s32 a);
void Enemy_AllocModelLists(EmWork* p);
void Enemy_ResetDisplayGroupStates(EmWork* p);
void EnemyActor_TurnMovement(EmWork* p);
void EnemyActor_FlyMovement(EmWork* p);
void Enemy_SetDisplayGroupState(EmWork* p, s32 group, s32 state);
void Enemy_HideDisplayGroupChannel(EmModelGroups* groups, s32 ch, EmModelDObjs* model_dobjs);
s32 Enemy_GetKind(struct HSD_GObj* gobj);
s32 EventActor_IsInhalable(struct HSD_GObj* gobj);
s32 Enemy_IsCountedKind(s32 k);
void Enemy_SetEnvFaceEnabled(EmWork* p, s32 on);
void Enemy_AllocEnvSphere(EmWork* p);
void Enemy_InitEnvSphere(EmWork* p);
void Enemy_FreeEnvSphere(EmWork* p);
void Enemy_PassThroughEnvColl(EmWork* p);
void Enemy_UpdateEnvSphere(EmWork* p);
s32 Enemy_HasEnvContact(EmWork* p);
s32 Enemy_RaycastDown(Vec3* a, Vec3* v, f32 t, Vec3* out);
void Enemy_KnockbackEnvColl(EmWork* p, s32 arg1); /* the caller passes 0; the body does not read it */
s32 Enemy_SnapToGroundWithin(EmWork* p, f32 t, f32 k);
void Enemy_AlignToGround(EmWork* p, f32 t, f32 s);
void Enemy_UpdateGravity(EmWork* p);
void Enemy_GroundEnvColl(EmWork* p, EmWorkFn cb);
void Enemy_AirEnvColl(EmWork* p, EmWorkFn cb);
s32 Enemy_GetPointBelow(Vec3* a, Vec3* b);
void fn_emCameraInit(void);
void EnemyPath_SetEaseSide(EmWork* p, s32 ease_side);
void Enemy_SetOrientation(EmWork* p, Vec3* dir, Vec3* up);
void EnemyPath_FindNearestSpline(EmWork* p);
s32 EnemyPath_CollectNextSplines(EmWork* anim);
s32 EnemyPath_GroundMove(EmWork* p);
s32 Enemy_PlaySFX(EmWork* p, SfxId id, s32 idx);
void Enemy_RestoreWork(EmWork* p);
void Enemy_AddDamage(EmWork* p, f32 d);
s32 Enemy_ScaleDamage(f32 x);
s32 Enemy_ClassifyDamageTier(f32 f);
void Enemy_ApplyKnockback(EmWork* p, HitDamage* damage, s32 state);
void EnemyKnockback_Default(EmWork* p, HitDamage* damage);
void Enemy_AllocEfGroups(EmWork* p);
void Enemy_FreeEfGroups(EmWork* p);
void Enemy_DestroyEfGroup(EmWork* p);
void Enemy_DestroyStateEfGroup(EmWork* p);
void Enemy_InitAudio(EmWork* p);
void Enemy_UpdateAudioEmitter(EmWork* p);
void Enemy_FreeAudio(EmWork* p);
void Enemy_StopSFX(EmWork* p, s32 i);
void Enemy_SoundThink(struct HSD_GObj* gobj);
/* the enemy loop sounds (Enemy_InitSounds clears both tables and registers Enemy_SoundThink): every frame
 * Enemy_SoundThink collects the listener positions (camIsActive / camGetEye, at most 32), finds per kind the
 * enemy nearest to any of them and (re)starts the kind's sound var_emKindNoiseIds[kind] on its track when that enemy
 * changed, or stops the track when none is left. */
typedef struct EmSoundListeners {
    s32 count;
    Vec3 pos[32];
} EmSoundListeners; /* 0x184 */
typedef struct EmKindSound {
    struct HSD_GObj* prev; /* last frame's nearest enemy of the kind */
    struct HSD_GObj* cur;  /* this frame's */
    f32 dist;
    s32 track;             /* lbaudio_AllocEnemySingleTrack() at setup; lbaudio_StopTrack(track, 4) */
} EmKindSound;
extern EmSoundListeners emSoundListeners;
extern EmKindSound emKindSounds[0x4F];
void emSuperJump_End(EmWork* p);
void Enemy_FreeExtraJObj(EmWork* p);
void emRailRun_Enter(EmWork* p);
void emRailRun_End(EmWork* p);
void emGondola_Enter(EmWork* p);
void emCannon_Enter(EmWork* p);
void fn_emBroom_Resume(EmWork* p);
void emBroomFly_Enter(EmWork* p);
void fn_emBroomFall_Enter(EmWork* p);
void fn_emBroomLand_Enter(EmWork* p);
void emBroomStWait_Enter(EmWork* p);
void emBroomStFly_Enter(EmWork* p);
void fn_emBront_Resume(EmWork* p);
void emBrontFly_Enter(EmWork* p);
void emBrontWait_Enter(EmWork* p);
void emBrontTakeOff_Enter(EmWork* p);
void emBrontHover_Enter(EmWork* p);
void emBrontStWait_Enter(EmWork* p);
void emBrontStTakeOff_Enter(EmWork* p);
void emBrontStFly_Enter(EmWork* p);
void emBrontStHover_Enter(EmWork* p);
void emScarfy_OnFadeIn(EmWork* p);
void emScarfyFloat_Enter(EmWork* p);
void fn_emScarfyFloat_OnInhaled(EmWork* p);
void emScarfyChase_Enter(EmWork* p);
void fn_emScarfyCountdown_Enter(EmWork* p);
void emScarfyBomb_Enter(EmWork* p);
void emScarfy_UpdateModelDisp(EmWork* p);
void emScarfyStFloat_Enter(EmWork* p);
void emScarfyStFlee_Enter(EmWork* p);
void fn_emSword_Resume(EmWork* p);
void emSwordChase_Enter(EmWork* p);
void emSwordAttack_Enter(EmWork* p);
void emSwordStWait_Enter(EmWork* p);
void emSwordStFlee_Enter(EmWork* p);
void emCappy_UpdateHatVisibility(EmWork* p);
void emCappy_OnDamage(EmWork* p, struct HitDamage* q);
void emCappyWait_Enter(EmWork* p);
void emCappyBare_Enter(EmWork* p);
void emCappyLoseHat_Enter(EmWork* p);
void emCappyStWait_Enter(EmWork* p);
void emCappyStBare_Enter(EmWork* p);
void fn_emWheelie_Resume(EmWork* p);
void emWheelieRun_Enter(EmWork* p);
void emWheelieFall_Enter(EmWork* p);
void emWheelieStRun_Enter(EmWork* p);
void fn_emElephant_Resume(EmWork* p);
void emElephantWait_Enter(EmWork* p);
void emElephantWalk_Enter(EmWork* p);
void emElephantWalkStart_Enter(EmWork* p);
void fn_emElephantAction_Enter(EmWork* p);
void emElephantStWait_Enter(EmWork* p);
void emElephantStWalkStart_Enter(EmWork* p);
void emElephantStWalk_Enter(EmWork* p);
void fn_emElephantStWalkInPlace_Enter(EmWork* p);
void emNoddy_Create(EmWork* p);
void emNoddy_CopyAttr(EmWork* p);
void emNoddy_ReloadParam(EmWork* p);
void emNoddy_Free(EmWork* p);
void emNoddy_OnCapture(EmWork* p);
void fn_emNoddy_Resume(EmWork* p);
void emNoddySpawn_Enter(EmWork* p);
void emNoddySpawn_Anim(EmWork* p);
void emNoddyWait_Enter(EmWork* p);
void emNoddySt_Create(EmWork* p);
void emNoddySt_CopyAttr(EmWork* p);
void emNoddySt_ReloadParam(EmWork* p);
void emNoddySt_Free(EmWork* p);
void emNoddySt_OnCapture(EmWork* p);
void fn_emNoddySt_Resume(EmWork* p);
void emNoddyStSpawn_Enter(EmWork* p);
void emNoddyStSpawn_Anim(EmWork* p);
void emNoddyStWait_Enter(EmWork* p);
void emNoddyStWait_Coll(EmWork* p);
void fn_emChilly_Resume(EmWork* p);
void emChillyMove_Enter(EmWork* p);
void emChillyFall_Enter(EmWork* p);
void emChillyStWait_Enter(EmWork* p);
void emChillyStFlee_Enter(EmWork* p);
void emFlappy_Create(EmWork* p);
void emFlappy_CopyAttr(EmWork* p);
void emFlappy_ReloadParam(EmWork* p);
void emFlappy_Free(EmWork* p);
void emFlappy_OnCapture(EmWork* p);
void emFlappySpawn_Enter(EmWork* p);
void emFlappySpawn_Anim(EmWork* p);
void emFlappyFly_Enter(EmWork* p);
void emFlappyFly_Phys(EmWork* p);
void emFlappyFly_Coll(EmWork* p);
void emFlappySt_Create(EmWork* p);
void emFlappySt_CopyAttr(EmWork* p);
void emFlappySt_ReloadParam(EmWork* p);
void emFlappySt_Free(EmWork* p);
void emFlappySt_OnCapture(EmWork* p);
void fn_emFlappySt_Resume(EmWork* p);
void emFlappyStSpawn_Enter(EmWork* p);
void emFlappyStSpawn_Anim(EmWork* p);
void emFlappyStWait_Enter(EmWork* p);
void emFlappyStWait_Coll(EmWork* p);
void emFlappyStFly_Enter(EmWork* p);
void emFlappyStFly_Phys(EmWork* p);
void emFlappyStFly_Coll(EmWork* p);
void emFlappyStFly_PostColl(EmWork* p);
void emPlasma_Create(EmWork* p);
void emPlasma_CopyAttr(EmWork* p);
void emPlasma_ReloadParam(EmWork* p);
void emPlasma_Free(EmWork* p);
void emPlasma_OnCapture(EmWork* p);
void fn_emPlasma_Resume(EmWork* p);
void emPlasmaSpawn_Enter(EmWork* p);
void emPlasmaSpawn_Anim(EmWork* p);
void emPlasmaFloat_Phys(EmWork* p);
void emPlasmaFloat_Coll(EmWork* p);
void emPlasmaFloat_PostColl(EmWork* p);
void emPlasmaSt_Create(EmWork* p);
void emPlasmaSt_CopyAttr(EmWork* p);
void emPlasmaSt_ReloadParam(EmWork* p);
void emPlasmaSt_Free(EmWork* p);
void emPlasmaSt_OnCapture(EmWork* p);
void fn_emPlasmaSt_Resume(EmWork* p);
void emPlasmaStSpawn_Enter(EmWork* p);
void emPlasmaStSpawn_Anim(EmWork* p);
void emPlasmaStFloat_Enter(EmWork* p);
void emPlasmaStFloat_Phys(EmWork* p);
void fn_emPlasmaStFloat_Coll(EmWork* p);
void emPlasmaStFlee_Enter(EmWork* p);
void emPlasmaStFlee_Phys(EmWork* p);
void emPlasmaStFlee_Coll(EmWork* p);
void emPlasmaStFlee_PostColl(EmWork* p);
/* every Gordo kind callback of emgordo.c (the EmStateDesc rows and EmKindDescs emGordo_StateTable / emGordoSt_StateTable) */
void emGordo_Create(EmWork* p);
void emGordo_CopyAttr(EmWork* p);
void emGordo_ReloadParam(EmWork* p);
void emGordo_Free(EmWork* p);
void emGordoSpawn_Enter(EmWork* p);
void emGordoSpawn_Anim(EmWork* p);
void emGordoWait_Enter(EmWork* p);
void emGordoWait_Anim(EmWork* p);
void emGordoWait_PostColl(EmWork* p);
void fn_emGordoFidget_Enter(EmWork* p);
void fn_emGordoFidget_Anim(EmWork* p);
void fn_emGordoFidget_PostColl(EmWork* p);
void emGordoSt_Create(EmWork* p);
void emGordoSt_CopyAttr(EmWork* p);
void emGordoSt_ReloadParam(EmWork* p);
void emGordoSt_Free(EmWork* p);
void emGordoStSpawn_Enter(EmWork* p);
void emGordoStSpawn_Anim(EmWork* p);
void emGordoStWait_Enter(EmWork* p);
void emGordoStWait_Anim(EmWork* p);
void emGordoStWait_Coll(EmWork* p);
void fn_emGordoStFidget_Enter(EmWork* p);
void fn_emGordoStFidget_Anim(EmWork* p);
void fn_emGordoStFidget_Coll(EmWork* p);
void emBombbone_Create(EmWork* p);
void emBombbone_CopyAttr(EmWork* p);
void emBombbone_ReloadParam(EmWork* p);
void emBombbone_Free(EmWork* p);
void emBombbone_OnCapture(EmWork* p);
void fn_emBombbone_Resume(EmWork* p);
void emBombboneSpawn_Enter(EmWork* p);
void emBombboneSpawn_Phys(EmWork* p);
void emBombboneWalk_Enter(EmWork* p);
void emBombboneWalk_Phys(EmWork* p);
void emBombboneWalk_Coll(EmWork* p);
void emBombboneBomb_Anim(EmWork* p);
void emBombboneSt_Create(EmWork* p);
void emBombboneSt_CopyAttr(EmWork* p);
void emBombboneSt_ReloadParam(EmWork* p);
void emBombboneSt_Free(EmWork* p);
void emBombboneSt_OnCapture(EmWork* p);
void fn_emBombboneSt_Resume(EmWork* p);
void emBombboneStSpawn_Enter(EmWork* p);
void emBombboneStSpawn_Anim(EmWork* p);
void emBombboneStWait_Enter(EmWork* p);
void emBombboneStWait_Coll(EmWork* p);
void emBombboneStFlee_Enter(EmWork* p);
void emBombboneStFlee_Phys(EmWork* p);
void emBombboneStFlee_Coll(EmWork* p);
void emBombboneStFlee_PostColl(EmWork* p);
void emBombboneStBomb_Enter(EmWork* p);
void emBombboneStBomb_Anim(EmWork* p);
void emPichicri_Create(EmWork* p);
void emPichicri_CopyAttr(EmWork* p);
void emPichicri_ReloadParam(EmWork* p);
void emPichicri_Free(EmWork* p);
void emPichicri_OnCapture(EmWork* p);
void fn_emPichicri_Resume(EmWork* p);
void emPichicriSpawn_Enter(EmWork* p);
void emPichicriSpawn_Anim(EmWork* p);
void emPichicriWait_Coll(EmWork* p);
void emPichicriCircle_Enter(EmWork* p);
void emPichicriCircle_Phys(EmWork* p);
void emPichicriCircle_Coll(EmWork* p);
void emPichicriSt_Create(EmWork* p);
void emPichicriSt_CopyAttr(EmWork* p);
void emPichicriSt_ReloadParam(EmWork* p);
void emPichicriSt_Free(EmWork* p);
void emPichicriSt_OnCapture(EmWork* p);
void fn_emPichicriSt_Resume(EmWork* p);
void emPichicriStSpawn_Enter(EmWork* p);
void emPichicriStSpawn_Anim(EmWork* p);
void emPichicriStWait_Enter(EmWork* p);
void emPichicriStWait_Coll(EmWork* p);
void emPichicriStFlee_Enter(EmWork* p);
void emPichicriStFlee_Phys(EmWork* p);
void emPichicriStFlee_Coll(EmWork* p);
void emPichicriStFlee_PostColl(EmWork* p);
void emDayl_Create(EmWork* p);
void emDayl_CopyAttr(EmWork* p);
void emDayl_ReloadParam(EmWork* p);
void emDayl_Free(EmWork* p);
void emDayl_OnCapture(EmWork* p);
void fn_emDayl_Resume(EmWork* p);
void emDaylSpawn_Enter(EmWork* p);
void emDaylSpawn_Anim(EmWork* p);
void emDaylWait_Enter(EmWork* p);
void emDaylDead_Enter(EmWork* p);
void emDaylDead_Anim(EmWork* p);
void emDaylSt_Create(EmWork* p);
void emDaylSt_CopyAttr(EmWork* p);
void emDaylSt_ReloadParam(EmWork* p);
void emDaylSt_Free(EmWork* p);
void emDaylSt_OnCapture(EmWork* p);
void fn_emDaylSt_Resume(EmWork* p);
void emDaylStSpawn_Enter(EmWork* p);
void emDaylStSpawn_Anim(EmWork* p);
void emDaylStWait_Enter(EmWork* p);
void emDaylStDead_Enter(EmWork* p);
void emDaylStDead_Anim(EmWork* p);
void emCodayl_Create(EmWork* p);
void emCodayl_CopyAttr(EmWork* p);
void emCodayl_ReloadParam(EmWork* p);
void emCodayl_Free(EmWork* p);
void emCodayl_OnCapture(EmWork* p);
void fn_emCodayl_Resume(EmWork* p);
void emCodayl_OnDamage(EmWork* p, HitDamage* damage);
void emCodaylSpawn_Anim(EmWork* p);
void emCodaylRise_Enter(EmWork* p);
void emCodaylRise_Anim(EmWork* p);
void emCodaylSwing_Enter(EmWork* p);
void emCodaylSwing_Anim(EmWork* p);
void emCodaylFall_Anim(EmWork* p);
void emShaturn_Create(EmWork* p);
void emShaturn_CopyAttr(EmWork* p);
void emShaturn_ReloadParam(EmWork* p);
void emShaturn_Free(EmWork* p);
void emShaturn_OnCapture(EmWork* p);
void fn_emShaturn_Resume(EmWork* p);
void emShaturnSpawn_Enter(EmWork* p);
void emShaturnSpawn_Anim(EmWork* p);
void emShaturnMove_Enter(EmWork* p);
void emShaturnMove_Phys(EmWork* p);
void emShaturnMove_Coll(EmWork* p);
void emShaturnMove_PostColl(EmWork* p);
void emShaturnSt_Create(EmWork* p);
void emShaturnSt_CopyAttr(EmWork* p);
void emShaturnSt_ReloadParam(EmWork* p);
void emShaturnSt_Free(EmWork* p);
void emShaturnSt_OnCapture(EmWork* p);
void fn_emShaturnSt_Resume(EmWork* p);
void emShaturnStSpawn_Enter(EmWork* p);
void emShaturnStSpawn_Anim(EmWork* p);
void emShaturnStWait_Enter(EmWork* p);
void emShaturnStWait_Coll(EmWork* p);
void emShaturnStFlee_Enter(EmWork* p);
void emShaturnStFlee_Phys(EmWork* p);
void emShaturnStFlee_Coll(EmWork* p);
void emShaturnStFlee_PostColl(EmWork* p);
void emWalky_Create(EmWork* p);
void emWalky_CopyAttr(EmWork* p);
void emWalky_ReloadParam(EmWork* p);
void emWalky_Free(EmWork* p);
void emWalky_OnCapture(EmWork* p);
void fn_emWalky_Resume(EmWork* p);
void emWalkySpawn_Enter(EmWork* p);
void emWalkySpawn_Anim(EmWork* p);
void emWalkySt_Create(EmWork* p);
void emWalkySt_CopyAttr(EmWork* p);
void emWalkySt_ReloadParam(EmWork* p);
void emWalkySt_Free(EmWork* p);
void emWalkySt_OnCapture(EmWork* p);
void fn_emWalkySt_Resume(EmWork* p);
void emWalkyStSpawn_Enter(EmWork* p);
void emWalkyStSpawn_Anim(EmWork* p);
void emWalkyStWait_Enter(EmWork* p);
void emWalkyStWait_Coll(EmWork* p);
void emDeeTruck_Create(EmWork* p);
void emDeeTruck_CopyAttr(EmWork* p);
void emDeeTruck_ReloadParam(EmWork* p);
void emDeeTruck_Free(EmWork* p);
void emDeeTruck_OnCapture(EmWork* p);
void fn_emDeeTruck_Resume(EmWork* p);
void emDeeTruckSpawn_Enter(EmWork* p);
void emDeeTruckSpawn_Anim(EmWork* p);
void emDeeTruckDrive_Enter(EmWork* p);
void emDeeTruckDrive_Anim(EmWork* p);
void fn_emDeeTruckAction_Anim(EmWork* p);
void emDeeTruckDrive_Phys(EmWork* p);
void emDeeTruckDrive_Coll(EmWork* p);
void emDeeTruckFall_Enter(EmWork* p);
void emDeeTruckFall_Phys(EmWork* p);
void emDeeTruckFall_Coll(EmWork* p);
void emDeeTruckLand_Enter(EmWork* p);
void emDeeTruckLandAlt_Enter(EmWork* p);
void emDeeTruckLand_Anim(EmWork* p);
void emDeeTruckLand_Phys(EmWork* p);
void emDeeTruckLand_Coll(EmWork* p);
void emDeeTruckSt_Create(EmWork* p);
void emDeeTruckSt_CopyAttr(EmWork* p);
void emDeeTruckSt_ReloadParam(EmWork* p);
void emDeeTruckSt_Free(EmWork* p);
void emDeeTruckSt_OnCapture(EmWork* p);
void fn_emDeeTruckSt_Resume(EmWork* p);
void emDeeTruckStSpawn_Enter(EmWork* p);
void emDeeTruckStSpawn_Anim(EmWork* p);
void emDeeTruckStWait_Enter(EmWork* p);
void emDeeTruckStWait_Coll(EmWork* p);
void emDeeTruckStFlee_Enter(EmWork* p);
void emDeeTruckStFlee_Phys(EmWork* p);
void emDeeTruckStFlee_Coll(EmWork* p);
void emDeeTruckStFlee_PostColl(EmWork* p);
void emYakuGordo_Create(EmWork* p);
void emYakuGordo_CopyAttr(EmWork* p);
void emYakuGordo_ReloadParam(EmWork* p);
void emYakuGordo_Free(EmWork* p);
void emYakuGordoSpawn_Enter(EmWork* p);
void emYakuGordoSpawn_Anim(EmWork* p);
void emYakuGordoWait_Enter(EmWork* p);
void emYakuGordoWait_Anim(EmWork* p);
void emDee_Create(EmWork* p);
void emDee_CopyAttr(EmWork* p);
void emDee_ReloadParam(EmWork* p);
void emDee_Free(EmWork* p);
void emDee_OnCapture(EmWork* p);
void fn_emDee_Resume(EmWork* p);
void emDeeSpawn_Enter(EmWork* p);
void emDeeSpawn_Anim(EmWork* p);
void emDeeWait_Enter(EmWork* p);
void emDeeWait_Coll(EmWork* p);
void emDeeWait_PostColl(EmWork* p);
void emDeeNotice_Enter(EmWork* p);
void emDeeNotice_Anim(EmWork* p);
void emDeeNotice_Phys(EmWork* p);
void emDeeNotice_Coll(EmWork* p);
void emDeeSideStep_Enter(EmWork* p);
void emDeeSideStep_Anim(EmWork* p);
void emDeeSideStep_Phys(EmWork* p);
void emDeeSideStep_Coll(EmWork* p);
void emDeeSideStep_PostColl(EmWork* p);
void fn_emDeeTurnBack_Enter(EmWork* p);
void fn_emDeeTurnBack_Anim(EmWork* p);
void fn_emDeeTurnBack_Coll(EmWork* p);
void fn_emDeeTurnBack_PostColl(EmWork* p);
void emDeeSt_Create(EmWork* p);
void emDeeSt_CopyAttr(EmWork* p);
void emDeeSt_ReloadParam(EmWork* p);
void emDeeSt_Free(EmWork* p);
void emDeeSt_OnCapture(EmWork* p);
void fn_emDeeSt_Resume(EmWork* p);
void emDeeStSpawn_Enter(EmWork* p);
void emDeeStSpawn_Anim(EmWork* p);
void emDeeStWait_Enter(EmWork* p);
void emDeeStWait_Coll(EmWork* p);
void emVclBroom_CopyAttr(EmWork* p);
void emVclBroom_ReloadParam(EmWork* p);
void emVclBroom_Free(EmWork* p);
void fn_emVclBroom_Resume(EmWork* p);
void emVclBroom_FollowParent(EmWork* p);
void fn_emVclBroomFall_Enter(EmWork* p);
void EventActor_CopyParentState(EmWork* p);
void emVclSword_CopyAttr(EmWork* p);
void emVclSword_ReloadParam(EmWork* p);
void emVclSword_Free(EmWork* p);
void fn_emVclSword_Resume(EmWork* p);
void emVclSword_FollowParent(EmWork* p);
void emVclSwordChase_Enter(EmWork* p);
void emVclSword_CopyParentState(EmWork* p);
void emVclDeeTruck_CopyAttr(EmWork* p);
void emVclDeeTruck_ReloadParam(EmWork* p);
void emVclDeeTruck_Free(EmWork* p);
void fn_emVclDeeTruck_Resume(EmWork* p);
void emVclDeeTruck_FollowParent(EmWork* p);
void fn_emVclDeeTruckAction_Enter(EmWork* p);
void emVclDeeTruckLand_Enter(EmWork* p);
void emVclDeeTruckLandAlt_Enter(EmWork* p);
void emTacWait_Enter(EmWork* p);
void emTacCircle_Enter(EmWork* p);
f32 emTacCos(f32 x);
f32 emTacSin(f32 x);
void emTacCircleStop_Enter(EmWork* p);
void emTacNotice_Enter(EmWork* p);
void emTacRun_Enter(EmWork* p);
void fn_emTacRunBreak_Enter(EmWork* p);
void emTacEscape_Enter(EmWork* p);
void emTac_OnDamage(EmWork* p, HitDamage* damage);
void Tac_ScatterItems(EmWork* p, s32 n);
void emDynaDescend_Enter(EmWork* p);
void emDyna_UpdateShadowAt(EmWork* p, Vec3* in);
void emDynaLand_Enter(EmWork* p);
void emDynaIdle_Enter(EmWork* p);
void emDynaIdle_Anim(EmWork* fp);
void fn_emDynaIdleAction_Anim(EmWork* fp);
void emDynaIdle_Coll(EmWork* p);
void emDynaLeave_Enter(EmWork* p);
void emDynaLeave_Anim(EmWork* p);
void emDynaLeave_Coll(EmWork* p);
void emDynaFlyAway_Enter(EmWork* p);
void emDynaFlyAway_Coll(EmWork* p);
void emDynaDamage_Anim(EmWork* k);
void emDynaDamage_Coll(EmWork* p);
void DynaBlade_ThrowItems(EmWork* fp, s32 count, s32 mode);
void emDyna_Create(EmWork* p);
void emDyna_CopyAttr(EmWork* p);
void emDyna_ReloadParam(EmWork* p);
void emDyna_Free(EmWork* p);
void fn_emDyna_Resume(EmWork* p);
void emDynaSpawn_Enter(EmWork* p);
void emDynaSpawn_Anim(EmWork* p);
void emDynaDescend_Anim(EmWork* p);
void emDynaDescend_Coll(EmWork* p);
void emDyna_UpdateShadow(EmWork* p);
void emDyna_UpdateShadowAtJoint(EmWork* p);
void emDynaLand_Anim(EmWork* p);
void emDynaLand_Coll(EmWork* p);
void emDyna_OnDamage(EmWork* fp, HitDamage* damage);
void emMeteo_Create(EmWork* p);
void emMeteo_CopyAttr(EmWork* p);
void emMeteo_ReloadParam(EmWork* p);
void emMeteo_Free(EmWork* p);
void fn_emMeteo_Resume(EmWork* em);
void emMeteoSpawn_Enter(EmWork* p);
void emMeteoSpawn_Anim(EmWork* p);
void Meteor_BehaviorInit(EmWork* em);
void emMeteoFall_Anim(EmWork* p);
void emMeteoFall_Coll(EmWork* p);
void emMeteo_UpdateShadow(EmWork* p);
void emMeteoHit_Anim(EmWork* p);
void emMeteoHit_Coll(EmWork* p);
void Meteor_Landing(EmWork* p);
void emMeteoLanding_Anim(EmWork* p);
void emMeteoLanding_Coll(EmWork* p);
void emMeteoLandEffect_OnCreate(struct EfObj* arg);
void emMeteoLandEffect_Think(struct HSD_GObj* gobj);
void emMeteo_ThrowItems(EmWork* o);
/* em helpers: each takes the EmWork the per-kind hooks pass through. */
void Enemy_ReleaseSpawnHandle(EmWork* p);
void EnemyActor_FindNearestPlayer(EmWork* p);
void Enemy_EnterRemoved(EmWork* u);
void Enemy_UpdateEnvColl(EmWork* p);
s32 Enemy_StEnvColl(EmWork* p);
s32 fn_Enemy_CombatEnvColl(EmWork* p);
void EnemyActor_CombatAI(EmWork* p);
void EnemyActor_CombatMovement(EmWork* p);
void emWheelieStWait_Enter(EmWork* p);
void emPlasmaFloat_Enter(EmWork* p);
void emBombboneBomb_Enter(EmWork* p);
void emCodaylFall_Enter(EmWork* p);
void emWalkyWait_Enter(EmWork* p);
/* the joint aim helpers on EmWork.aim (Enemy_AimJointAt / Enemy_YawJointAt turn a joint toward a target and save its
 * dir / up pair, Enemy_TurnJointBack slerps it back, Enemy_RestoreJointAim restores dir / up and frees the slot). */
s32 Enemy_AimJointAt(EmWork* p, struct HSD_JObj* jobj, Vec3* pos, Vec3* tgt, f32 f);
s32 Enemy_YawJointAt(EmWork* p, struct HSD_JObj* jobj, Vec3* pos, Vec3* tgt, f32 f);
s32 Enemy_TurnJointBack(EmWork* p, struct HSD_JObj* jobj, f32 t);
s32 Enemy_AimJointAtPlayer(EmWork* p, struct HSD_JObj* jobj, s32 id, f32 f);
s32 Enemy_YawJointAtPlayer(EmWork* p, struct HSD_JObj* jobj, s32 id, f32 f);
void EnemyActor_FindNearestPlayerFOV(EmWork* p, f32 x);
/* emlib.c / Enemy_IsFadedOut / Enemy_GetCenter take the enemy GObj. */
BOOL Enemy_IsFadedOut(struct HSD_GObj* g);
void Enemy_GetCenter(struct HSD_GObj* gobj, Vec3* out);
void EventActor_EnableRendering(struct HSD_GObj* gobj);
void EventActor_DisableRendering(struct HSD_GObj* gobj);
void Enemy_Show(struct HSD_GObj* gobj);
s32 EnemyGObj_GetGimmickMode(struct HSD_GObj* gobj);
struct Vec3;
s32 Enemy_GetCopyKind(struct HSD_GObj* gobj);
void Enemy_GetMarkerPos(struct HSD_GObj* gobj, struct Vec3* out);

s32 EnemyGObj_IsDynaLanding(struct HSD_GObj* gobj);

s32 EnemyActor_RumblePlayer(s32 i, s32 a, s32 b);
s32 Enemy_GetPlayerNum(); /* no prototype: emscript.c passes it an argument it does not take */
s32 Enemy_RaycastGround(Vec3* a, Vec3* b, Vec3* out);
s32 Enemy_RaycastWall(Vec3* a, Vec3* b, Vec3* out);
s32 Enemy_ProbeBelow(EmWork* p, Vec3* out, f32 t);
s32 Enemy_GetGroundNormal(EmWork* p, Vec3* out);
void Enemy_RequestEffect(EmWork* p, s32 id, u32 part, s32 which, Vec3* pos, Vec3* range, f32 f);
s32 Enemy_PlaySFXWithVolume(EmWork* p, SfxId id, s32 b, s32 idx);
void emCappySt_OnDamage(EmWork* p, HitDamage* damage);
void fn_emFlappy_Resume(EmWork* p);
void fn_emTac_OnLandOrFall(EmWork* p);
void Meteor_HitTransition(EmWork* o);
void emMeteo_OnDamage(EmWork* p, HitDamage* damage);

struct HSD_AnimJoint;
void Enemy_ReleaseFromCannon(struct HSD_GObj* gobj, struct HSD_AnimJoint* a);
void emSuperJump_Enter(struct EmWork* p, struct HSD_AnimJoint* anim, s32 id, f32 frame);
void Enemy_ReleaseFromYaku(struct HSD_GObj* gobj, Vec3* v);
void fn_Enemy_DestroyGObj(struct HSD_GObj* gobj); /* passes its GObj straight on to EventActor_Destroy (still in r3) */
void Enemy_SetDamageTotal(struct HSD_GObj* gobj, s32 damage_total);
s32 Enemy_GetDamageTotal(struct HSD_GObj* gobj);
void Enemy_InitSounds(struct HSD_GObj* g);

/* the parent enemy's frame step (EmWork.parent's frame_rate) */
f32 Enemy_GetFrameRate(struct HSD_GObj* gobj);

void Enemy_FadeInProc(struct HSD_GObj* gobj);
void EnemyScript_RequestEffect(EmWork* p, Script* s);
struct HSD_JObj* fn_Enemy_GetCaptureJObj(struct HSD_GObj* gobj);
s32 EventActor_SpawnEffect(EmWork* p, s32 kind, f32 f);
void Meteor_CreateAreaLight(EmWork* p, s32 flag);
void Meteor_DestroyAreaLight(EmWork* p);

BOOL Enemy_UsesPath(EmWork* p);
BOOL Enemy_IsStKind(EmWork* p);
void Enemy_DestroyInhaled(struct HSD_GObj* gobj, s32 x);

struct HitObject;
struct Script;
void fn_EnemyActor_GetPlayerPos(s32 i, struct Vec3* out);
void EnemyColAnimScript_SkipCmd(void* a, struct Script* s, s32 id);
void Enemy_CheckProjectileCollision(EmWork* d);
struct HitObject* EventActorGObj_GetHurtData(struct HSD_GObj* gobj);
s32 fn_EnemyGObj_IsCountedKind(struct HSD_GObj* gobj);

struct EmWork;
struct HSD_GObj;
struct HitCapsule;
struct HitResult;
struct Script;
struct Vec3;
void Enemy_ResetJointAim(struct EmWork* p);
s32 EnemyActor_IsPlayerInCone(struct Vec3* pos, struct Vec3* dir, s32 id, f32 f);
void EnemyScript_PlaySFX(struct EmWork* p, struct Script* s);
void Enemy_CollisionDamageEffectCallback(struct HSD_GObj* gobj, s32 damaged, struct HitResult* seg, struct HitCapsule* src, f32 damage, f32 amount);
void Enemy_ShowLodParts(struct EmWork* em, s32 mode);
void Enemy_GetSplinePos(struct HSD_GObj* gobj, s32* a, f32* b);
struct HSD_Spline* Enemy_GetSpline(struct HSD_GObj* gobj);
struct HSD_Spline* Enemy_GetOppSpline(struct HSD_GObj* gobj);
s32 Enemy_IsLiveGObj(struct HSD_GObj* n);
s32 Enemy_CanBeLockedOn(struct HSD_GObj* gobj);
struct HSD_GObj* emCappy_TakeHat(struct HSD_GObj* g);

struct EmWork;
struct HSD_GObj;
void EventActor_OnCapture(struct EmWork* u, struct HSD_GObj* rider, s32 inhaled_slot);
void Enemy_GetPos(struct HSD_GObj* gobj, struct Vec3* out);
void Enemy_GetVel(struct HSD_GObj* gobj, struct Vec3* out);
void Enemy_GetDirUp(struct HSD_GObj* gobj, struct Vec3* a, struct Vec3* b);
struct HSD_GObj* Enemy_OnInhale(struct HSD_GObj* gobj, struct HSD_GObj* target);
void Enemy_SetTransform(struct HSD_GObj* gobj, struct Vec3* a, struct Vec3* b, struct Vec3* c);

struct HSD_GObj;
s32 Enemy_GetSpawnSlot(struct HSD_GObj* gobj);
f32 Enemy_CanDespawn(struct HSD_GObj* gobj);
char* fn_Enemy_GetKindFilename(s32 id); /* Enemy_GetFilename(id) */

/* the state rows / EmKindDesc slots of embront.c (emBront: kinds 2, 3 and 26, 27, 50, 51), declared ahead of their tables. */
void emBront_Create(EmWork* p);
void emBront_CopyAttr(EmWork* p);
void emBront_ReloadParam(EmWork* p);
void emBront_Free(EmWork* p);
void emBront_OnCapture(EmWork* p);
void emBrontSpawn_Enter(EmWork* p);
void emBrontSpawn_Anim(EmWork* p);
void emBrontFly_Phys(EmWork* p);
void emBrontFly_Coll(EmWork* p);
void emBrontFly_PostColl(EmWork* p);
void emBrontWait_Anim(EmWork* p);
void emBrontWait_Coll(EmWork* p);
void emBrontWait_PostColl(EmWork* p);
void emBrontTakeOff_Anim(EmWork* p);
void emBrontTakeOff_Phys(EmWork* p);
void emBrontTakeOff_Coll(EmWork* p);
void emBrontTakeOff_PostColl(EmWork* p);
void emBrontHover_Phys(EmWork* p);
void emBrontHover_Coll(EmWork* p);
void emBrontHover_PostColl(EmWork* p);
void emBrontSt_Create(EmWork* p);
void emBrontSt_CopyAttr(EmWork* p);
void emBrontSt_ReloadParam(EmWork* p);
void emBrontSt_Free(EmWork* p);
void emBrontSt_OnCapture(EmWork* p);
void fn_emBrontSt_Resume(EmWork* p);
void emBrontStSpawn_Enter(EmWork* p);
void emBrontStSpawn_Anim(EmWork* p);
void emBrontStWait_Coll(EmWork* p);
void emBrontStWait_PostColl(EmWork* p);
void emBrontStTakeOff_Anim(EmWork* p);
void emBrontStTakeOff_Coll(EmWork* p);
void emBrontStFly_Phys(EmWork* p);
void emBrontStFly_Coll(EmWork* p);
void emBrontStFly_PostColl(EmWork* p);
void emBrontStHover_Phys(EmWork* p);
void emBrontStHover_Coll(EmWork* p);

/* the state rows / EmKindDesc slots of embroom.c (emBroom and the kind after it), declared ahead of their tables. */
void emBroomSpawn_Anim(EmWork* p);
void emBroomFly_Phys(EmWork* p);
void emBroomFly_Coll(EmWork* p);
void fn_emBroomFall_Anim(EmWork* p);
void fn_emBroomFall_Phys(EmWork* p);
void fn_emBroomFall_Coll(EmWork* p);
void fn_emBroomLand_Anim(EmWork* p);
void fn_emBroomLand_Phys(EmWork* p);
void fn_emBroomLand_Coll(EmWork* p);
void emBroom_Create(EmWork* p);
void emBroom_CopyAttr(EmWork* p);
void emBroom_ReloadParam(EmWork* p);
void emBroom_Free(EmWork* p);
void emBroomSpawn_Enter(EmWork* p);
void emBroom_OnCapture(EmWork* p);
void emBroomStSpawn_Anim(EmWork* p);
void emBroomStWait_Coll(EmWork* p);
void emBroomStFly_Phys(EmWork* p);
void emBroomStFly_Coll(EmWork* p);
void emBroomStFly_PostColl(EmWork* p);
void emBroomSt_Create(EmWork* p);
void emBroomSt_CopyAttr(EmWork* p);
void emBroomSt_ReloadParam(EmWork* p);
void emBroomSt_Free(EmWork* p);
void emBroomStSpawn_Enter(EmWork* p);
void emBroomSt_OnCapture(EmWork* p);
void fn_emBroomSt_Resume(EmWork* p);

/* the state rows / EmKindDesc slots of emscarfy.c (emScarfy and the kind after it) and emtac.c (emTac), declared
 * ahead of their tables. */
void emScarfy_Create(EmWork* p);
void emScarfy_Free(EmWork* p);
void emScarfy_CopyAttr(EmWork* p);
void emScarfy_ReloadParam(EmWork* p);
void emScarfy_OnCapture(EmWork* p);
void fn_emScarfy_Resume(EmWork* p);
void emScarfySpawn_Enter(EmWork* p);
void emScarfySpawn_Anim(EmWork* p);
void emScarfyFloat_Anim(EmWork* p);
void emScarfyFloat_Phys(EmWork* p);
void emScarfyFloat_Coll(EmWork* p);
void Scarfy_TargetFOV(EmWork* p);
void fn_802102C4(EmWork* p);
void fn_802102C8(EmWork* p);
void fn_802102CC(EmWork* p);
void fn_802102D0(EmWork* p);
void emScarfyChase_Anim(EmWork* p);
void emScarfyChase_Phys(EmWork* p);
void emScarfyChase_Coll(EmWork* p);
void emScarfyChase_PostColl(EmWork* p);
void fn_emScarfyCountdown_Anim(EmWork* p);
void fn_emScarfyCountdown_Phys(EmWork* p);
void fn_emScarfyCountdown_Coll(EmWork* p);
void fn_emScarfyCountdown_PostColl(EmWork* p);
void emScarfyBomb_Anim(EmWork* p);
void emScarfySt_Create(EmWork* p);
void emScarfySt_CopyAttr(EmWork* p);
void emScarfySt_ReloadParam(EmWork* p);
void emScarfySt_Free(EmWork* p);
void emScarfySt_OnCapture(EmWork* p);
void fn_emScarfySt_Resume(EmWork* p);
void emScarfyStSpawn_Enter(EmWork* p);
void emScarfyStSpawn_Anim(EmWork* p);
void emScarfyStFloat_Phys(EmWork* p);
void emScarfyStFloat_Coll(EmWork* p);
void emScarfyStFlee_Phys(EmWork* p);
void fn_emScarfyStFlee_Coll(EmWork* p);
void emScarfyStFlee_PostColl(EmWork* p);
void emTac_Create(EmWork* p);
void emTac_Free(EmWork* p);
void emTac_CopyAttr(EmWork* p);
void emTac_ReloadParam(EmWork* p);
void fn_emTac_Resume(EmWork* p);
void emTacSpawn_Enter(EmWork* p);
void emTacSpawn_Anim(EmWork* p);
void emTacWait_Anim(EmWork* p);
void fn_emTacWaitAction_Anim(EmWork* p);
void emTacWait_Coll(EmWork* p);
void emTacWait_PostColl(EmWork* p);
void emTacCircle_Anim(EmWork* p);
void emTacCircle_Phys(EmWork* p);
void emTacCircle_Coll(EmWork* p);
void emTacCircle_PostColl(EmWork* p);
void emTacCircleStop_Anim(EmWork* p);
void emTacCircleStop_Phys(EmWork* p);
void emTacCircleStop_Coll(EmWork* p);
void emTacCircleStop_PostColl(EmWork* p);
void emTacNotice_Anim(EmWork* p);
void emTacNotice_Coll(EmWork* p);
void emTacRun_Anim(EmWork* p);
void emTacRun_Phys(EmWork* p);
void emTacRun_Coll(EmWork* p);
void fn_emTacRunBreak_Anim(EmWork* p);
void fn_emTacRunBreak_Coll(EmWork* p);
void emTacEscape_Phys(EmWork* p);
void emTacEscape_Coll(EmWork* p);
void emTacEscape_PostColl(EmWork* p);
void emTacVanish_Coll(EmWork* p);
void emTacDamage_Anim(EmWork* p);
void emTacDamage_Coll(EmWork* p);

/* the state rows / EmKindDesc slots of emwheelie.c (emWheelie: kind 8; the second table: kinds 32, 56), declared ahead
 * of their tables. */
void emWheelieSpawn_Anim(EmWork* p);
void emWheelieRun_Phys(EmWork* p);
void emWheelieRun_Coll(EmWork* p);
void emWheelieFall_Phys(EmWork* p);
void emWheelieFall_Coll(EmWork* p);
void emWheelie_Create(EmWork* p);
void emWheelie_CopyAttr(EmWork* p);
void emWheelie_ReloadParam(EmWork* p);
void emWheelie_Free(EmWork* p);
void emWheelieSpawn_Enter(EmWork* p);
void emWheelie_OnCapture(EmWork* p);
void emWheelieStSpawn_Anim(EmWork* p);
void emWheelieStWait_Coll(EmWork* p);
void emWheelieStRun_Phys(EmWork* p);
void emWheelieStRun_Coll(EmWork* p);
void emWheelieStRun_PostColl(EmWork* p);
void emWheelieSt_Create(EmWork* p);
void emWheelieSt_CopyAttr(EmWork* p);
void emWheelieSt_ReloadParam(EmWork* p);
void emWheelieSt_Free(EmWork* p);
void emWheelieStSpawn_Enter(EmWork* p);
void emWheelieSt_OnCapture(EmWork* p);
void fn_emWheelieSt_Resume(EmWork* p);

/* the state rows / EmKindDesc slots of emsword.c (emSword: kind 5 and kinds 29, 53), declared ahead of their tables. */
void emSword_Create(EmWork* p);
void emSword_Free(EmWork* p);
void emSword_CopyAttr(EmWork* p);
void emSword_ReloadParam(EmWork* p);
void emSword_OnCapture(EmWork* p);
void emSwordSpawn_Enter(EmWork* p);
void emSwordSpawn_Anim(EmWork* p);
void emSwordScan_Enter(EmWork* p);
void emSwordScan_Anim(EmWork* p);
void emSwordScan_Phys(EmWork* p);
void emSwordScan_Coll(EmWork* p);
void emSword_AimAtTarget(EmWork* p);
void emSwordChase_Anim(EmWork* p);
void emSwordChase_Phys(EmWork* p);
void emSwordChase_Coll(EmWork* p);
void emSwordAttack_Anim(EmWork* p);
void emSwordAttack_Phys(EmWork* p);
void emSwordAttack_Coll(EmWork* p);
void emSwordSt_Create(EmWork* p);
void emSwordSt_CopyAttr(EmWork* p);
void emSwordSt_ReloadParam(EmWork* p);
void emSwordSt_Free(EmWork* p);
void emSwordSt_OnCapture(EmWork* p);
void fn_emSwordSt_Resume(EmWork* p);
void emSwordStSpawn_Enter(EmWork* p);
void emSwordStSpawn_Anim(EmWork* p);
void emSwordStWait_Coll(EmWork* p);
void emSwordStFlee_Phys(EmWork* p);
void emSwordStFlee_Coll(EmWork* p);
void emSwordStFlee_PostColl(EmWork* p);

/* the state rows / EmKindDesc slots of emcappy.c (emCappy: kinds 6 and 30, 54), declared ahead of their tables. */
void emCappySpawn_Anim(EmWork* p);
void emCappyWait_Anim(EmWork* p);
void emCappyLiftHat_Anim(EmWork* p);
void emCappyLoseHat_Anim(EmWork* p);
void emCappy_Create(EmWork* p);
void emCappy_CopyAttr(EmWork* p);
void emCappy_ReloadParam(EmWork* p);
void emCappy_Free(EmWork* p);
void emCappySpawn_Enter(EmWork* p);
void emCappy_OnCapture(EmWork* p);
void fn_emCappy_Resume(EmWork* p);
void emCappyStSpawn_Anim(EmWork* p);
void emCappyStWait_Anim(EmWork* p);
void fn_emCappySt_Coll(EmWork* p);
void emCappyStLiftHat_Anim(EmWork* p);
void emCappyStLoseHat_Anim(EmWork* p);
void fn_emCappyStLoseHat_Coll(EmWork* p);
void emCappySt_Create(EmWork* p);
void emCappySt_CopyAttr(EmWork* p);
void emCappySt_ReloadParam(EmWork* p);
void emCappySt_Free(EmWork* p);
void emCappyStSpawn_Enter(EmWork* p);
void emCappySt_OnCapture(EmWork* p);
void fn_emCappySt_Resume(EmWork* p);

/* the state rows / EmKindDesc slots of emelephant.c (emElephant: kind 9; kinds 33, 57), declared ahead of their tables. */
void emElephantSpawn_Anim(EmWork* p);
void emElephantWait_Anim(EmWork* p);
void emElephantWait_Coll(EmWork* p);
void emElephantWait_PostColl(EmWork* p);
void emElephantWalk_Anim(EmWork* p);
void emElephantWalk_Phys(EmWork* p);
void emElephantWalk_Coll(EmWork* p);
void emElephantWalk_PostColl(EmWork* p);
void emElephantWalkStart_Anim(EmWork* p);
void emElephantWalkStart_Phys(EmWork* p);
void emElephantWalkStart_Coll(EmWork* p);
void emElephantWalkStart_PostColl(EmWork* p);
void fn_emElephantAction_Anim(EmWork* p);
void fn_emElephantAction_Phys(EmWork* p);
void fn_emElephantAction_Coll(EmWork* p);
void fn_emElephantAction_PostColl(EmWork* p);
void emElephant_Create(EmWork* p);
void emElephant_CopyAttr(EmWork* p);
void emElephant_ReloadParam(EmWork* p);
void emElephant_Free(EmWork* p);
void emElephantSpawn_Enter(EmWork* p);
void emElephant_OnCapture(EmWork* p);
void emElephantStSpawn_Anim(EmWork* p);
void emElephantStWait_Anim(EmWork* p);
void emElephantStWait_Coll(EmWork* p);
void emElephantStWalkStart_Anim(EmWork* p);
void emElephantStWalkStart_Coll(EmWork* p);
void emElephantStWalk_Phys(EmWork* p);
void emElephantStWalk_Coll(EmWork* p);
void emElephantStWalk_PostColl(EmWork* p);
void fn_emElephantStWalkInPlace_Coll(EmWork* p);
void emElephantSt_Create(EmWork* p);
void emElephantSt_CopyAttr(EmWork* p);
void emElephantSt_ReloadParam(EmWork* p);
void emElephantSt_Free(EmWork* p);
void emElephantStSpawn_Enter(EmWork* p);
void emElephantSt_OnCapture(EmWork* p);
void fn_emElephantSt_Resume(EmWork* p);

/* the state rows / EmKindDesc slots of emchilly.c (emChilly: kind 11; kinds 35, 59), declared ahead of their tables. */
void emChillySpawn_Anim(EmWork* p);
void emChillyMove_Phys(EmWork* p);
void emChillyMove_Coll(EmWork* p);
void emChillyFall_Phys(EmWork* p);
void emChillyFall_Coll(EmWork* p);
void emChilly_Create(EmWork* p);
void emChilly_CopyAttr(EmWork* p);
void emChilly_ReloadParam(EmWork* p);
void emChilly_Free(EmWork* p);
void emChillySpawn_Enter(EmWork* p);
void emChilly_OnCapture(EmWork* p);
void emChillyStSpawn_Anim(EmWork* p);
void emChillyStWait_Coll(EmWork* p);
void emChillyStFlee_Phys(EmWork* p);
void emChillyStFlee_Coll(EmWork* p);
void emChillyStFlee_PostColl(EmWork* p);
void emChillySt_Create(EmWork* p);
void emChillySt_CopyAttr(EmWork* p);
void emChillySt_ReloadParam(EmWork* p);
void emChillySt_Free(EmWork* p);
void emChillyStSpawn_Enter(EmWork* p);
void emChillySt_OnCapture(EmWork* p);
void fn_emChillySt_Resume(EmWork* p);
s32 Enemy_GetSFXPlayMode(Vec3* p, s32 msg);


#ifdef __cplusplus
}
#endif

extern s32 var_emKindNoiseIds[];             /* [kind] (0x4F): the kind's running noise (lbaudio id), -1 = none */
extern f32 var_emListenerMaxDist;                    /* how near a sound listener an enemy must be to be heard */
extern Vec3 var_emZeroVec;

extern Vec3 var_emUpVec;
extern Vec3 var_emDownVec;
extern Vec3 var_emFwdVec;

#endif
