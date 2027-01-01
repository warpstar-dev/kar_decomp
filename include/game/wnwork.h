#ifndef GAME_WNWORK_H
#define GAME_WNWORK_H

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/gxcolor.h"
#include "game/flagbits.h"
#include "game/lbcolanim.h"
#include "game/hitcoll.h"
#include "game/lbarealight.h"

/*
 * the weapon work block (WnWork): the user data of a weapon GObj (GObj class 0x17, user-data kind 0x17),
 * 0x220 bytes from the HSD_ObjAlloc pool wnWorkPool (wnInitPools), zeroed and seeded from the BulletSpawn by
 * wnCreate (the create path).  Every wn helper and kind callback takes the WnWork itself (not the GObj); the
 * GObj procs (wnThink ..) read it from gobj->user_data.  Field types come from every raw access in the wn
 * units; names only where the code says what a field is, the rest keep their offset.
 * The kind's records: wnKindDescTable[kind] = WnKindDesc.
 */
struct HSD_GObj;
struct HSD_JObj;
struct HitObject; /* game/hitcoll.h */
struct MpColl; /* game/mpcoll.h */
struct WnWork;
typedef void (*WnWorkFn)(struct WnWork*);
/* wnDmgApply (the hit proc) hands the hook the HitObject's record: damage_cb the hit taken (HitDamage), the kind's hit,
 * hurtbox_detect_cb and clash_cb the hit dealt (HitDealt); a nonzero result frees the weapon. */
typedef s32 (*WnHitFn)(struct WnWork*, HitDealt*);
typedef s32 (*WnDamageFn)(struct WnWork*, HitDamage*);

/* a state table row (0x18): wnSetState(p, state, ..) picks states_common[state] below common_num, else
 * states_kind[state - common_num], and copies the four callbacks into WnWork.cb */
typedef struct WnStateCallbacks {
    WnWorkFn anim;                      /* 0x0150: wnAnimThink (GObj proc 1) */
    WnWorkFn phys;                      /* 0x0154: wnPhysicsThink (proc 4) */
    WnWorkFn coll;                      /* 0x0158: wnEnvCollThink (proc 5) */
    WnWorkFn postcoll;                  /* 0x015C: wnPostColl (proc 6) */
} WnStateCallbacks;
typedef struct WnStateDesc {
    s32 anim;                           /* the kind's animation id (-1: none) -> WnWork.anim */
    s32 atk_id;                         /* the attack id wnSetState hands wnSetAttackId: stored in atk_rec.id; a new kind byte (or 0) takes a new
                                         *  plIncrementAttackSerial */
    WnStateCallbacks cb;
} WnStateDesc; /* size 0x18 */

/* one weapon kind's hooks: wnKindDescTable[kind] (0x11 entries; kinds 5/6 and 7/8 share one) */
typedef struct WnKindDesc {
    WnStateDesc* states;                /* 0x00: WnWork.states_kind (wnCreate) */
    void (*init)(void);                 /* 0x04: wnInitPools, once (0 in every kind) */
    WnWorkFn create;                    /* 0x08: wnCreate, after the joints */
    WnWorkFn copy_attr;                 /* 0x0C: wn<Kind>_CopyAttr (wnCopyAttr / wnReloadParam, after the params copy); as RdKindDesc.copy_attr */
    WnWorkFn params10;                  /* 0x10: wnReloadParam, after copy_attr */
    WnWorkFn free;                      /* 0x14: wnUserDataDtor (the user-data destructor) */
    WnWorkFn postcreate;                /* 0x18: the end of wnCreate */
    WnHitFn hit;                        /* 0x1C: wnDmgApply */
    WnWorkFn expire;                    /* 0x20: wnDespawn, when lifetime runs out (none: the GObj is freed) */
} WnKindDesc; /* size 0x24 */
extern WnKindDesc* wnKindDescTable[];   /* [kind] (kinds 5/6 and 7/8 share one) */
extern WnKindDesc wnSpitSmall_KindDesc;
extern WnKindDesc wnSpitLarge_KindDesc;
extern WnKindDesc wnFireBullet_KindDesc;
extern WnKindDesc wnFire_KindDesc;
extern WnKindDesc wnBomb_KindDesc;
extern WnKindDesc wnPlasmaShot_KindDesc;
extern WnKindDesc wnPlasmaShot3_KindDesc;
extern WnKindDesc wnPlasmaShot4_KindDesc;
extern WnKindDesc wnPlasmaShot5_KindDesc;
extern WnKindDesc var_wnSpitAbility_KindDesc;
extern WnKindDesc wnNeedle_KindDesc;
extern WnKindDesc wnIce_KindDesc;
extern WnKindDesc wnCracker_KindDesc;
extern WnKindDesc wnTimeBomb_KindDesc;
extern WnKindDesc wnGordo_KindDesc;

/* the kind's parameters.  WnData.params points at the kind's block in the weapon data (wnKindData [kind]); the kind's
 * copy_attr / params10 hooks copy it into the WnWork's own block (WnWork.params, wnParamsPool pool), which the kind's
 * code then reads.  One struct per kind record, sized by the hooks' block copy; fields from the readers, unread words
 * s32. */
typedef struct WnGuidedDesc {          /* copied into WnGuided.desc (wnAllocGuided); the readers are wnguided.c's */
    f32 wall_margin;                    /* 0x0: wnGuidedUpdateTargetPos: the target sits this far (plus WnGuided.radius) off the wall hit */
    f32 spline_offset;                             /* wnGuidedUpdateTargetPos: added to the spline distance */
    f32 range;                          /* the lock-on distance (wnGuidedFindTarget / wnGuidedUpdateTarget) */
    f32 height_range;                   /* the lock-on limit of the height difference: the distance along the gravity axis */
    f32 angle;                          /* the lock-on angle (degrees) */
    s32 x14;
} WnGuidedDesc; /* size 0x18 */
/* a homing weapon's target tracker (wnguided.c; 0x5C from the HSD_ObjAlloc pool wnGuidedPool: wnAllocGuided creates it
 * for the owner, wnFreeGuided releases it): WnWork.guided of kinds 0, 1, 9 and 10. */
typedef struct WnGuided {
    Vec3 pos;                           /* 0x00 */
    Vec3 dir;                           /* 0x0C */
    f32 radius;                         /* 0x18: the weapon's env sphere radius (wnUpdateGuided ->
                                         * wnGuidedUpdate): wnGuidedUpdateTargetPos stops the target radius +
                                         * desc.wall_margin short of the wall the ray hits */
    s32 id;                             /* 0x1C: a ground face id (wnGuidedUpdate) */
    struct HSD_GObj* owner;             /* 0x20: the owner rider GObj (WnWork.owner) */
    WnGuidedDesc desc;                  /* 0x24: the kind's params guided */
    Vec3 target;                        /* 0x3C: the point steered at (wnTurnTowardTarget) */
    s32 node;                           /* 0x48 */
    f32 t;                              /* 0x4C */
    struct HSD_GObj* target_gobj;             /* 0x50: the locked target (a rider or an enemy GObj; wnFreeGuided switches on its classifier) */
    struct HSD_GObj* rank_rider;        /* 0x54: the rider at `var_rank`, locked once it is in sight or in the same range zone as the tracker (wnGuidedUpdateTarget) */
    u8 var_rank : 3;                    /* 0x58: the race rank it looks for a target from: the owner's (wnAllocGuided), then the next rank ahead per update, the locked rider's once locked (wnGuidedUpdateTarget) */
    u8 flag : 1;
    u8 rest : 4;
} WnGuided; /* size 0x5C */
typedef struct WnSpitSmallParams {
    f32 speed;                          /* 0x0: the flight speed: launch vel = forward * it; the homing kinds pass it to wnTurnTowardTarget, which sets vel = forward * it */
    f32 turn_max;                       /* 0x4: wnTurnTowardTarget: the most forward turns toward the guided target per frame, degrees */
    f32 contact_angle;                  /* 0x8: an env contact ends the flight unless it is an under contact whose
                                         * normal is less than this many degrees from vel (the kinds' env-coll hooks,
                                         * after wnHasUnderContact / wnGetUnderContactNormal) */
    WnGuidedDesc guided;                /* 0xC: wnAllocGuided's desc (the kind's create) */
} WnSpitSmallParams; /* size 0x24 */
typedef struct WnSpitLargeParams {
    f32 speed;                          /* 0x0: the flight speed: launch vel = forward * it; the homing kinds pass it to wnTurnTowardTarget, which sets vel = forward * it */
    f32 turn_max;                       /* 0x4: wnTurnTowardTarget: the most forward turns toward the guided target per frame, degrees */
    f32 contact_angle;                  /* 0x8: an env contact ends the flight unless it is an under contact whose
                                         * normal is less than this many degrees from vel (the kinds' env-coll hooks,
                                         * after wnHasUnderContact / wnGetUnderContactNormal) */
    WnGuidedDesc guided;                /* 0xC: wnAllocGuided's desc (the kind's create) */
    s32 effect_interval;                /* 0x24: frames between the trail effect requests (efRequest 0x3A9AD, wnSpitLargeFly_Anim) -> kind_tail.spitLarge.effect_timer */
} WnSpitLargeParams; /* size 0x28 */
typedef struct WnFireBulletParams {
    f32 damage_scale;                   /* 0x0: the explosion's hit amounts are scaled by it * kind_tail.fireBullet.power_ratio (wnFireBulletGround_Enter) */
} WnFireBulletParams; /* size 0x4 */
typedef struct WnFireParams {
    s32 x0;
    f32 min_move;   /* forward follows the owner's machine position delta (RiderGObj_GetMachinePosDelta) only while it is at least
                     * this long (wnfire.c's postcoll hooks) */
} WnFireParams; /* size 0x8 */
typedef struct WnBombParams {
    f32 homing_dist;                    /* steers toward the target while its distance across gravity is within this (wnBombFall_Phys) */
    f32 homing_angle;                   /* the most it turns per frame, in degrees (wnBombFall_Phys) */
    s32 x8;
    s32 fuse_time;                      /* -> kind_tail.bomb.fuse_timer (wnBombGround_Enter) */
    s32 grow_time;                      /* -> kind_tail.bomb.grow_timer: the blast's growth frames (wnBombBlast_Enter) */
    s32 owner_hit_delay;                /* 0x14: -> kind_tail.bomb.owner_hit_delay at the blast (wnBombBlast_Enter) */
    f32 quake_scale;                    /* -> kind_tail.bomb.quake_scale at the blast (wnBombBlast_Enter) */
    f32 quake_decay;                    /* taken off kind_tail.bomb.quake_scale each frame (wnBombBlast_Anim) */
    f32 airflow_strength_max;           /* grairflow_SetLineParallelStrengthRange's max (wnBomb_CreateAirflow; = WnTimeBombParams) */
    f32 airflow_strength_min;           /* and its min */
    f32 airflow_radius_scale;                            /* the airflow radius scale (wnBomb_UpdateAirflow) */
    f32 blast_scale_start;              /* -> kind_tail.bomb.blast_scale at the blast (wnBombBlast_Enter) */
    f32 blast_scale_end;                /* the scale it grows to over grow_time; also the blast effects' scale (wnBombGround_Enter,
                                         * wnBomb_BlastEffectCallback) */
    f32 light_offset_y;                 /* the area light sits this far above pos (wnBombBlast_Enter) */
    f32 light_radius_scale;             /* the area light's sphere radius per unit of slot1_scale * blast_scale while
                                         * grow_timer > light_fade_frames (wnBombBlast_Anim:
                                         * lbarealight_SetSphereRadius) */
    s32 light_fade_frames;              /* the light fades out over the last this many growth frames (wnBombBlast_Anim) */
    LbAreaLightSphereDesc light;        /* 0x40: the area light lbarealight_CreateSphere makes (wnBombBlast_Enter) */
} WnBombParams; /* size 0x84 */
/* kind 14 (cracker) parameters: one 8-byte word (copy_attr wnCracker_CopyAttr / wnCracker_ReloadParam copy it as a
 * struct: lfd / stfd; wnCracker_Enter reads the word into kind_tail.cracker.burst_timer) */
typedef struct WnCrackerParams {
    u64 burst_frames;                   /* -> kind_tail.cracker.burst_timer (wnCracker_Enter) */
} WnCrackerParams; /* size 0x8 */
typedef struct WnParams_k5 {
    f32 speed;                          /* 0x0: the flight speed: launch vel = forward * it; the homing kinds pass it to wnTurnTowardTarget, which sets vel = forward * it */
} WnParams_k5; /* size 0x4 */
typedef struct WnPlasmaShot3Params {
    f32 speed;                          /* 0x0: the flight speed: launch vel = forward * it; the homing kinds pass it to wnTurnTowardTarget, which sets vel = forward * it */
    f32 contact_angle;                  /* 0x4: an env contact ends the flight unless it is an under contact whose
                                         * normal is less than this many degrees from vel (the kinds' env-coll hooks,
                                         * after wnHasUnderContact / wnGetUnderContactNormal) */
} WnPlasmaShot3Params; /* size 0x8 */
typedef struct WnPlasmaShot4Params {
    f32 speed;                          /* 0x0: the flight speed: launch vel = forward * it; the homing kinds pass it to wnTurnTowardTarget, which sets vel = forward * it */
    f32 turn_max;                       /* 0x4: wnTurnTowardTarget: the most forward turns toward the guided target per frame, degrees */
    f32 contact_angle;                  /* 0x8: an env contact ends the flight unless it is an under contact whose
                                         * normal is less than this many degrees from vel (the kinds' env-coll hooks,
                                         * after wnHasUnderContact / wnGetUnderContactNormal) */
    WnGuidedDesc guided;                /* 0xC: wnAllocGuided's desc (the kind's create) */
} WnPlasmaShot4Params; /* size 0x24 */
typedef struct WnPlasmaShot5Params {
    f32 speed;                          /* 0x0: the flight speed: launch vel = forward * it; the homing kinds pass it to wnTurnTowardTarget, which sets vel = forward * it */
    f32 turn_max;                       /* 0x4: wnTurnTowardTarget: the most forward turns toward the guided target per frame, degrees */
    f32 contact_angle;                  /* 0x8: an env contact ends the flight unless it is an under contact whose
                                         * normal is less than this many degrees from vel (the kinds' env-coll hooks,
                                         * after wnHasUnderContact / wnGetUnderContactNormal) */
    WnGuidedDesc guided;                /* 0xC: wnAllocGuided's desc (the kind's create) */
    s32 grow_time;                      /* frames from scale_min to scale_max at creation (wnPlasmaShot5_Enter) */
    s32 shrink_time;                    /* frames back down to scale_min when it expires (wnPlasmaShot5_Expire) */
    f32 scale_min;
    f32 scale_max;
    LbAreaLightSphereDesc light;        /* 0x34: the area light lbarealight_CreateSphere makes (wnPlasmaShot5_Create) */
} WnPlasmaShot5Params; /* size 0x78 */
typedef struct WnParams_k11 {
    f32 speed;                          /* 0x0: the flight speed: launch vel = forward * it; the homing kinds pass it to wnTurnTowardTarget, which sets vel = forward * it */
} WnParams_k11; /* size 0x4 */
typedef struct WnNeedleParams {
    s32 x0;
} WnNeedleParams; /* size 0x4 */
typedef struct WnIceParams {
    s32 x0;
} WnIceParams; /* size 0x4 */
typedef struct WnTimeBombParams {
    s32 x0;
    s32 timer;                          /* -> kind_tail.timebomb.timer: frames to the blast (wnTimeBombHold_Enter) */
    s32 arm_delay;                      /* -> kind_tail.timebomb.arm_delay (wnTimeBombGround_Enter) */
    s32 light_time;                     /* -> kind_tail.timebomb.light_timer (wnTimeBombBlast_Enter) */
    f32 blast_scale_max;                /* the blast scale the spring pulls to (wnTimeBombBlast_Anim) */
    f32 quake_scale;                    /* -> kind_tail.timebomb.quake_scale at the blast (wnTimeBombBlast_Enter) */
    f32 quake_decay;                    /* taken off quake_scale each frame (wnTimeBombBlast_Anim) */
    f32 airflow_strength_max;           /* grairflow_SetLineParallelStrengthRange's max (wnTimeBomb_CreateAirflow) */
    f32 airflow_strength_min;           /* and its min */
    f32 airflow_radius;                 /* times blast_scale: the airflow segment radius (wnTimeBomb_UpdateAirflow) */
    f32 blast_spring;                   /* blast_scale_vel = (blast_scale_max - blast_scale) * this (wnTimeBombBlast_Anim) */
    f32 trigger_radius;                 /* a rider closer than this to joint_pos sets it off (wnTimeBombGround_Trigger) */
    f32 anim_rate_start;                /* -> kind_tail.timebomb.anim_rate, ramped to anim_rate_end */
    f32 anim_rate_end;
    s32 anim_rate_frames;               /* over this many frames of the fuse (wnTimeBomb_UpdateFuse) */
    s32 tick_count;                     /* clock ticks per fuse; each turns joints[6] by 360/tick_count degrees (wnTimeBombHold_Enter) */
    s32 max_active;                     /* wnTimeBomb_LimitActive: the time bombs past this many are sent to state 4 */
    f32 light_offset_y;                 /* the area light sits this far above pos (wnTimeBombBlast_Enter) */
    f32 light_radius;                   /* times blast_scale: the light's sphere radius (lbarealight_SetSphereRadius) while light_timer > light_fade_time (wnTimeBombBlast_Anim) */
    s32 light_fade_time;                /* the light radius fades by half over the last this many frames of light_timer (wnTimeBombBlast_Anim) */
    LbAreaLightSphereDesc light;        /* 0x50: the area light lbarealight_CreateSphere makes (wnTimeBomb_UpdateFuse) */
} WnTimeBombParams; /* size 0x94 */
typedef struct WnGordoParams {
    f32 bounce;                         /* wnGordo_Bounce: a bounce's normal speed is scaled by this */
    f32 bounce_min;                     /* below it the gordo stops bouncing (vel = the tangential part); above it is
                                           taken off the normal speed (wnGordo_Bounce) */
    f32 bounce_max;                     /* the scaled normal speed is clamped to it (wnGordo_Bounce) */
    f32 bounce_dir_share;                      /* 0xC: the gordo bounce: the new direction, slerped this far from straight up (the gravity direction, flipped) to the bounce direction (1 keeps it); as ItCommonParam.bounce_dir_share */
    f32 scale_max;                      /* over common.model_scale: -> kind_tail.gordo.scale_max (wnGordoHold_Enter) */
    s32 grow_frames;                    /* scale_max / grow_frames -> kind_tail.gordo.scale_step (wnGordoHold_Enter) */
    s32 timer;                          /* -> kind_tail.gordo.timer (wnGordoGround_Enter) */
    s32 max_active;                     /* wnGordo_EnforceMaxActive: the gordos past this many are sent to state 3 */
    f32 accel;                          /* times the gravity direction: the throw's accel (wnGordo_Throw) */
    f32 accel_add;                      /* times the gravity direction: added to accel each frame in state 1 (wnGordoFall_Phys) */
    f32 rotate_angle_min;               /* degrees: kind_tail.gordo.rotate_angle is random in min..max, random sign (wnGordo_Throw) */
    f32 rotate_angle_max;
} WnGordoParams; /* size 0x30 */
typedef union WnParams {
    u8* raw;
    WnSpitSmallParams* spitSmall;
    WnSpitLargeParams* spitLarge;
    WnFireBulletParams* fireBullet;
    WnFireParams* fire;
    WnBombParams* bomb;
    WnParams_k5* k5;                    /* kinds 5/6 */
    WnPlasmaShot3Params* plasmaShot3;                    /* kinds 7/8 */
    WnPlasmaShot4Params* plasmaShot4;
    WnPlasmaShot5Params* plasmaShot5;
    WnParams_k11* k11;
    WnNeedleParams* needle;
    WnIceParams* ice;
    WnCrackerParams* cracker;
    WnTimeBombParams* timebomb;
    WnGordoParams* gordo;
} WnParams;

/* the block every kind's data starts with: WnData.common, copied into WnWork.common (wnCopyAttr / wnReloadParam) */
typedef struct WnCommonParams {
    f32 model_scale;                             /* times scale: the model scale (wncommon.c) */
    f32 radius;                         /* 0x4: the bounding radius: times scale for the in-view sphere (wnIsInView); the time bomb's bottom is pos.y - it */
    f32 shadow_size;                    /* 0x8: the shadow volume's half width (extents 2 * it * scale,
                                         * wnUpdateShadowSizeAndVis); <= 0: no shadow (wnSetNoShadow, else
                                         * wnClearNoShadow, wnInitRuntimeState) */
    s32 lifetime;                       /* -> WnWork.lifetime (wnInitRuntimeState) */
} WnCommonParams; /* size 0x10 */

/* an anim row of WnData.anims (0x10; the same layout as itwork.h's ItAnimRow): wnSetState points WnWork.anim_row at
 * anims[anim]; wnBindJobjAnimation passes anim_joint / matanim_joint to HSD_JObjAddAnimAll, wnSetFrameCommandStream
 * starts the cmds script */
typedef struct WnAnimRow {
    struct HSD_AnimJoint* anim_joint;   /* 0x0 */
    struct HSD_MatAnimJoint* matanim_joint; /* 0x4 */
    u32* cmds;                          /* 0x8: -> WnWork.script.cur (wnSetFrameCommandStream) */
    u8 root_motion : 1;                 /* 0xC: b80: joint 1 drives the root: EmWork root_offset / prev_root_offset / local_move from its translate (emanim.c),
                                         *  reset when the row starts (Enemy_ActionStateChange, Item_ActionStateChange)
                                         *  */
    u8 loop : 1;                        /* b40: the AObjs loop (JObj_SetAllAOBJLoopByFlags: wnBindJobjAnimation, Item_BindJobjAnimation, emanim.c) */
    u8 wrap_ofs : 1;                    /* b20: a wrapped frame adds the loop to anim_frame_ofs (wnAdvanceAnim, itanim.c, emanim.c) */
    u8 rest : 5;
    u8 padD[3];
} WnAnimRow; /* size 0x10 */

/* the kind's weapon data (wnKindData[kind], from WnCommon.dat "wnDataCommon") */
/* WnData.sphere: the kind's mp sphere (wnRebuildCollShape: mpInitSphere(.., &offset, 0, radius, 0.0f), whose radius /
 * offset arguments dbposition.h's DbPosSphere documents); NULL = none (wnAllocEnvSphere) */
typedef struct WnSphereDesc {
    f32 radius;                         /* times scale, halved: the gordo's ground probe (wnGordo_GetProbeOffset) */
    Vec3 offset;
} WnSphereDesc;

/* WnData.model: the kind's model, copied whole into WnWork.joint_desc .. joint_idx by wnCreate (8 bytes; without one,
 * wnCreate uses wnDataCommon's default joint, 1 part, joint 0). */
typedef struct WnModelDesc {
    struct HSD_Joint* joint;            /* 0x0: -> WnWork.joint_desc */
    u8 parts_num;                       /* 0x4: -> WnWork.parts_num (wnanim.c's frame search loops over it) */
    u8 joint_idx;                       /* 0x5: -> WnWork.joint_idx */
    u8 pad6[2];
} WnModelDesc;

typedef struct WnData {
    WnCommonParams* common;             /* 0x00: the kind's common params, copied whole into WnWork.common (wnCopyAttr, wnReloadParam) */
    WnParams params;                    /* 0x04: the kind's parameters (copied into WnWork.params) */
    WnModelDesc* model;                 /* 0x08: the model (wnCreate copies it into WnWork.joint_desc .. joint_idx) */
    WnAnimRow* anims;                   /* 0x0C: the anim rows (WnWork.anim_row = &anims[anim]) */
    struct HurtTable* hurt;             /* 0x10: the hurt segments (wnInitHurtData; NULL: none), as ItData / EmData / GroundYakuData hurt */
    WnSphereDesc* sphere;               /* 0x14: the mp sphere (wnRebuildCollShape / wnAllocEnvSphere) */
} WnData;

/* weapon kind 1 */
typedef struct WnTail_SpitLarge {
    s32 effect_timer;                   /* 0x01B8: counts down; at <= 0 the trail effect 0x3A9AD is requested and it
                                         * restarts at params effect_interval (wnSpitLargeFly_Anim,
                                         * wnSpitLarge_Create) */
} WnTail_SpitLarge;
/* weapon kind 2 */
typedef struct WnTail_FireBullet {
    f32 power_ratio;                    /* 0x01B8: RiderGObj_GetFirePowerRatio(owner) at creation: scales the explosion's hit amounts */
    f32 power;                          /* 0x01BC: RiderGObj_GetFirePower(owner) at creation: the explosion's WnWork.scale */
    u8 pad1C0[0x1C8 - 0x1C0];
    u64 effect_key;                     /* 0x01C8: efRequest's key (wnFireBullet_Expire); state 2 frees the weapon once it is no
                                         * longer active (wnFireBulletVanish_Anim) */
} WnTail_FireBullet;
/* weapon kind 3 */
typedef struct WnTail_Fire {
    u64 effect_key;                     /* 0x01B8: efRequest's key (wnFire_Expire); state 1 frees the weapon once it is no
                                         * longer active (wnFireVanish_Anim) */
} WnTail_Fire;
/* weapon kind 4 */
typedef struct WnTail_Bomb {
    struct LbAreaLight* area_light;           /* 0x01B8: the blast's area light (lbarealight_CreateSphere, wnBombBlast_Enter) */
    u8 pad1BC[0x1C0 - 0x1BC];
    union {                             /* 0x01C0: per state */
        struct {                        /* state 1, the flight (wnBomb_Throw / wnBombFall_Phys) */
            s32 has_target;             /* 0x01C0: 1 when a target was given */
            Vec3 target;                /* 0x01C4: the target position */
        };
        s32 fuse_timer;                 /* 0x01C0: state 2: frames to the blast, from params fuse_time (wnBombGround_Enter, wnBombGround_Anim) */
        struct {                        /* state 3, the blast (wnBombBlast_Enter / wnBombBlast_Anim) */
            u64 blast_key;              /* 0x01C0: the blast effect's key (efRequest 0x3A989 with wnBomb_BlastEffectCallback); the blast ends
                                         * when it is gone (efIsEffectKeyActive) */
            u64 quake_key;              /* 0x01C8: the blast's looping quake effect (efRequest 0x5A5A2, as WnTail_TimeBomb.quake_key) */
        };
    };
    f32 quake_scale;                    /* 0x01D0: the quake's scale_y (efSetQuakeScale), down by params quake_decay per frame to 0 */
    struct HSD_GObj* airflow_gobj;              /* 0x01D4: the grairflow external GObj (wnBomb_CreateAirflow) */
    s32 grow_timer;                     /* 0x01D8: blast growth frames left, from params grow_time (wnBombBlast_Anim) */
    s32 owner_hit_delay;                /* 0x01DC: frames until the blast sets owner_can_hit (wnBombBlast_Anim counts it down; params owner_hit_delay) */
    f32 slot1_scale;                    /* 0x01E0: coll->slots[1].init.scale at the blast; times blast_scale while growing */
    f32 slot0_scale;                    /* 0x01E4: coll->slots[0].init.scale at the blast; times blast_scale while growing */
    f32 blast_scale;                    /* 0x01E8: from params blast_scale_start (wnBombBlast_Enter) */
    f32 blast_scale_vel;                /* 0x01EC: added to blast_scale each growth frame */
    f32 light_fade;                     /* 0x01F0: the light's per-frame fade step (wnBombBlast_Anim) */
    u8 pad1F4[0x1F8 - 0x1F4];
    u64 effect_key;                     /* 0x01F8: the state-0 effect (efRequest 0x2760 at joints[4], wnBombHold_Enter); removed at the blast (wnBombBlast_Enter) */
} WnTail_Bomb;
/* weapon kind 5/6 (one record) */
typedef struct WnTail_k5 {
    u64 effect_key;                     /* 0x01B8: efRequest's key (0x753A at joints[0] as state 1 starts:
                                         * wnPlasmaShotVanish_Enter and the hit hook); state 1 frees the weapon once
                                         * it is no longer active (wnPlasmaShotVanish_Anim), as WnTail_Fire /
                                         * WnTail_PlasmaShot4 */
} WnTail_k5;
/* weapon kind 9 */
typedef struct WnTail_PlasmaShot4 {
    u64 effect_key;                     /* 0x01B8: efRequest's key (wnPlasmaShot4_OnTrigger); state 1 waits until it is no longer active (wnPlasmaShot4Vanish_Anim) */
    Vec3 base_translate;                /* 0x01C0: joints[2]'s translate (wnPlasmaShot4_InitChain) */
    Vec3 joint_world[6];                /* 0x01CC: joints[2..7] in world space (base_translate, then each link's end; wnPlasmaShot4_InitChain,
                                         * wnPlasmaShot4_UpdateChain) */
    f32 link_len;                       /* 0x0214: PSVECDistance(base_translate, joints[3]'s translate): each link is put back at
                                         * this distance from the previous one (wnPlasmaShot4_UpdateChain) */
} WnTail_PlasmaShot4;
/* weapon kind 10 */
typedef struct WnTail_PlasmaShot5 {
    s32 timer;                          /* 0x01B8: frames left of the grow (state 0) / shrink (state 1) */
    f32 scale;                          /* 0x01BC: copied to WnWork.scale */
    f32 scale_step;                     /* 0x01C0: per frame */
    f32 damage;                         /* 0x01C4: the hit's damage while it shrinks (wnPlasmaShot5Vanish_Anim) */
    f32 damage_step;                    /* 0x01C8 */
    struct LbAreaLight* light;          /* 0x01CC: area light (lbarealight_CreateSphere, wnPlasmaShot5_Create) */
} WnTail_PlasmaShot5;
/* weapon kind 12 */
typedef struct WnTail_Needle {
    s32 state_flags;                    /* 0x01B8: the flags argument the kind's state enters pass to wnSetState (2 from
                                         * wnNeedle_OnOwnerRecover / wnNeedle_StartAttack, 0 from
                                         * wnNeedle_OnOwnerDamage and wnNeedle_Create) */
} WnTail_Needle;
/* weapon kind 13 */
typedef struct WnTail_Ice {
    u64 effect_key;                     /* 0x01B8: efRequest's key (wnIceAttack_Anim, once per cmd_vars[0] set by the script); wnIce_Free removes the effect */
} WnTail_Ice;
/* weapon kind 14 */
typedef struct WnTail_Cracker {
    union {                             /* 0x01B8 */
        u64 burst_timer;                /* state 0: from params burst_frames (wnCracker_Enter), counted down; 0 -> wnCrackerBurst_Enter (the burst) */
        u64 effect_key;                 /* state 1: the burst effect 0xC35D's key (wnCrackerBurst_Enter, wnCracker_Hit); the GObj is freed once it is no
                                         *  longer active (wnCrackerBurst_Anim) */
    };
} WnTail_Cracker;
/* weapon kind 15 */
typedef struct WnTail_TimeBomb {
    struct LbAreaLight* area_light;     /* 0x01B8: the blast's area light (lbarealight_CreateSphere, wnTimeBombBlast_Enter) */
    s32 timer;                          /* 0x01BC: frames to the blast, from params.timer; 0 once it went off (wnTimeBomb_UpdateFuse) */
    s16 tick_timer;                     /* 0x01C0: frames to the next clock tick (wnTimeBomb_UpdateFuse) */
    s16 arm_delay;                      /* 0x01C2: state 2 checks for riders once it ran out (wnTimeBombGround_Trigger) */
    f32 tick_angle;                     /* 0x01C4: radians joints[6] turns per tick (wnTimeBombHold_Enter) */
    f32 anim_rate;                      /* 0x01C8: the model's animation rate (wnSetAnimRate), params anim_rate_start ->
                                           anim_rate_end as the fuse burns; also the ground_effect_key effect's scale */
    u8 pad1CC[0x1D0 - 0x1CC];
    u64 air_effect_key;                 /* 0x01D0: effect key (efRequest 0x2760 on joints[4]) from wnTimeBombHold_Enter through the fall;
                                           removed on landing (wnTimeBombGround_Enter), at the blast and when sent to Vanish */
    u64 ground_effect_key;              /* 0x01D8: effect key (efRequest 0x57E45 at the ground point, scaled by anim_rate) while it
                                           lies on the ground (state 2, the model is hidden); Vanish frees the GObj once it ended */
    union {
        struct {
            u64 effect_key;                   /* 0x01E0: the blast effect's key (EfKind_Timebombbreak); the GObj is freed once it ended (wnTimeBombBlast_Anim) */
            f32 blast_scale;            /* 0x01E8: the blast's collision scale (wnTimeBombBlast_Anim) and effect scale (wnTimeBomb_BlastEffectThink) */
            f32 blast_scale_vel;        /* 0x01EC: added to blast_scale each frame (wnTimeBombBlast_Anim) */
        };
        Vec3 dir;                       /* 0x01E0: state 2 (wnTimeBombGround_Enter / wnTimeBombGround_Anim): wnGetUnderContactNormal's direction, the ground_effect_key effect's orientation */
    };
    u64 quake_key;                      /* 0x01F0: the blast's looping quake effect (efRequest 0x5A5A2: its
                                           ep->quake_src is an LbQuakeSrc, efRequest), removed by wnTimeBomb_Free */
    f32 quake_scale;                    /* 0x01F8: the quake's scale_y (efSetQuakeScale -> lbQuakeSetSrcScale), from params quake_scale,
                                           down by quake_decay per frame to 0 (wnTimeBombBlast_Anim) */
    struct HSD_GObj* airflow_gobj;      /* 0x01FC: the grairflow external GObj (wnTimeBomb_CreateAirflow) */
    s32 light_timer;                    /* 0x0200: from params.light_time; the light fades out over the last light_fade_time frames */
    f32 light_fade;                     /* 0x0204: the light's per-frame fade step (wnTimeBombBlast_Anim) */
} WnTail_TimeBomb;
/* weapon kind 16 */
typedef struct WnTail_Gordo {
    s32 timer;                          /* 0x01B8: from params.timer in state 2 (wnGordoGround_Enter); sets owner_can_hit / hits_owner when it
                                           runs out (wnGordoGround_Anim) */
    u8 pad1BC[0x1C8 - 0x1BC];
    f32 scale_step;                     /* 0x01C8: added to scale each frame up to scale_max (wnGordoFall_Anim) */
    f32 scale_max;                      /* 0x01CC */
    s32 blink_timer;                    /* 0x01D0: frames to the next model_hidden toggle (wnGordo_TickBlink) */
    s32 blink_count;                    /* 0x01D4: counts the toggles that hid the model; the blink stops at its max (wnGordo_TickBlink) */
    s32 rotate_axis;                    /* 0x01D8: lbVector_Rotate's axis for rotation (2 = y, wnGordo_Throw) */
    f32 rotate_angle;                   /* 0x01DC: lbVector_Rotate's angle per frame (radians; halved by a bounce, wnGordoGround_Enter) */
    Vec3 rotation;                      /* 0x01E0: joints[2]'s rotation (wnGordoFall_Phys) */
} WnTail_Gordo;

typedef struct WnWork {
    struct HSD_GObj* gobj;              /* 0x0000: the weapon GObj (wnCreate) */
    s32 kind;                           /* 0x0004: spawn->kind; indexes wnKindDescTable */
    struct HSD_GObj* owner;             /* 0x0008: spawn->owner (the rider GObj: Rider_GetUp(p->owner, ..)) */
    struct HSD_GObj* owner2;            /* 0x000C: spawn->owner2 (the rider GObj too) */
    struct HSD_GObj* shadow_gobj;       /* 0x0010: the shadow volume (wnCreateSimpleShadowGObj: SimpleShadow_CreateGObj; wnUpdateSimpleShadowRender:
                                         * SimpleShadow_SetRenderEnable / SimpleShadow_SetRenderDisable; wnUpdateShadowSizeAndVis places it;
                                         * freed in wnUserDataDtor); the same object as RdWork.shadow_gobj */
    u8 uses_hitlag;                     /* 0x0014: spawn->uses_hitlag: nonzero, a hit the weapon deals puts it in hitlag (wnDmgApply -> wnSetHitlag); 1, it also
                                         *  shares its owner's hitlag (wnUpdateHitlag: wnIsOwnerHitlag /
                                         *  wnIsOwnerHitlagVictim) */
    u8 pad15[0x18 - 0x15];
    struct HSD_Joint* joint_desc;              /* 0x0018: the model joint desc (data->model->joint, else the default model) */
    u8 parts_num;                       /* 0x001C: the model's joint count (wnparts.c wnCollectWeaponParts: "weapon parts num over" > 10,
                                         * "weapon parts num not match" with the joints walked; 1 for the default model) */
    u8 joint_idx;                             /* 0x001D: index into joints (wnPostColl: the world position joint_pos) */
    u8 pad1E[0x20 - 0x1E];
    WnData* data;                       /* 0x0020: the kind's data: wnKindData[kind] */
    s32 state;                          /* 0x0024: wnSetState's state index */
    s32 common_num;                     /* 0x0028: states below it are in states_common (0: wnCreate) */
    s32 anim;                           /* 0x002C: the state row's animation id (-1: none) */
    WnStateDesc* states_common;         /* 0x0030 */
    WnStateDesc* states_kind;           /* 0x0034: wnKindDescTable[kind]->states */
    WnAnimRow* anim_row;                     /* 0x0038: &data->anims[anim] (none: NULL) */
    Script script;                      /* 0x003C: the state's frame-command script (run by wnRunFrameCommands, wnanim.c) */
    u8* x50;                            /* 0x0050 */
    void* x54;                          /* 0x0054 */
    u8 pad58[0x5C - 0x58];
    u8* x5C;                            /* 0x005C */
    f32 anim_frame;                            /* 0x0060: the anim frame (wnanim.c wnAdvanceAnim: += anim_rate, or the AObj's frame) */
    f32 anim_frame_ofs;                            /* 0x0064: += a wrapped loop (wnAdvanceAnim); wnRunFrameCommands reads anim_frame + anim_frame_ofs */
    f32 anim_rate;                            /* 0x0068: the anim rate (wnBindJobjAnimation) */
    struct HSD_JObj** joints;           /* 0x006C: the model's joint table (wnJointPool pool, 0x28 bytes) */
    f32 scale_default;                            /* 0x0070: spawn->scale; the spawn scale, copied to scale at create (wnInitRuntimeState) */
    f32 scale;                            /* 0x0074: the current scale: the model is posed with scale * common.model_scale (wncommon.c), the hit sphere sized with it (weapon.c clobject_Update); gordo grows it by kind_tail.gordo.scale_step up to scale_max (wngordo.c) */
    s32 coll_ground_or_air;             /* 0x0078: spawn->coll_ground_or_air: the HitObject ground_or_air its collision object is reset with (weapon.c
                                         *  clobject_Update, wnResetCollisionHandle) */
    Vec3 accel;                         /* 0x007C: added to vel every phys step (wnPhysicsThink) */
    Vec3 spawn_vel;                     /* 0x0088: spawn->vel; the throw states start vel from it (wnfirebullet.c, wnplasmashot.c, ..;
                                         * karchipelago projectile-system.md: the spawn snapshot of desc.velocity) */
    Vec3 vel;                           /* 0x0094: added to pos every phys step (wnPhysicsThink) */
    Vec3 pos_delta;                     /* 0x00A0: pos - prev_pos (wnUpdatePrevPos) */
    Vec3 pos;                           /* 0x00AC: spawn->pos */
    Vec3 prev_pos;                      /* 0x00B8 */
    Vec3 joint_pos;                           /* 0x00C4: joints[joint_idx]'s world position (wnPostColl) */
    Vec3 forward;                       /* 0x00D0: the model Z axis (Rider_GetForward(owner, ..) in wnbomb.c; side x up in wncommon.c); vel = forward * speed */
    Vec3 up;                            /* 0x00DC: the model Y axis (Rider_GetUp(owner, ..)) */
    Vec3 side;                          /* 0x00E8: up x forward */
    WnCommonParams common;              /* 0x00F4: *data->common (wnCopyAttr) */
    WnParams params;                      /* 0x0104: the kind's parameters (wnParamsPool pool; WnData.params copied) */
    struct HitObject* coll;             /* 0x0108: the hit object (HurtData_BeginIntangibility; = ItWork/EmWork.coll) */
    u32 lifetime;                       /* 0x010C: counts down in wnAnimThink (unsigned compares); 0 -> the kind's expire hook */
    s32 frame;                          /* 0x0110: counts up in wnThink */
    s32 ef_group[2];                    /* 0x0114: effect groups (wnAllocEfGroups: efAllocGroup each; wnFreeEfGroups kills / frees them; [0] is
                                         *  clobject_RequestDamageEffect's group), as VcWork.ef_group */
    f32 gravity;                        /* 0x011C: the stage gravity strength at pos, grGetGravity's result (wnUpdateGravity; as ItWork.gravity /
                                         *  VcWork.gravity) */
    Vec3 gravity_dir;                          /* 0x0120: the stage gravity direction at pos (wnUpdateGravity) */
    f32 damage;                         /* 0x012C: damage taken: wnAddDamage adds the hit's amount, capped at 9999 (wnDmgApply; = ItWork.damage via
                                         *  Item_AddDamage, EmWork.damage / damage_total via Enemy_AddDamage) */
    s32 var_frame_damage;               /* 0x0130: zeroed only, at spawn and at the end of wnDmgApply (ItWork.var_frame_damage) */
    s32 hitlag_frames;                  /* 0x0134: hitlag frames left (wnSetHitlag from wnDmgApply: wnCalcHitlag, the rider's formula and cap,
                                         *  RdWork.hitlag_frames); wnUpdateHitlagTimer counts it down */
    struct MpColl* env_sphere;                /* 0x0138: the map-collision sphere (mpAllocSphereHandle(gobj), wnmap.c) */
    WnGuided* guided;                   /* 0x013C: the homing target tracker (wnAllocGuided at create, wnFreeGuided at free) */
    s32 emitter;                        /* 0x0140: the audio emitter (wnInitAudio: lbaudio_AllocWeaponEmitter(kind), lbaudio group 3; placed at pos by
                                         *  wnUpdateAudioEmitter, released in wnUserDataDtor; = RdWork / VcWork /
                                         *  EmWork.emitter, ItWork.audio_emitter) */
    s32 x144;                           /* 0x0144 */
    s32 track;                          /* 0x0148: the audio track (wnInitAudio: lbaudio_AllocWeaponMultiTrack, owner 3; wnPlaySFX plays on it; = RdWork /
                                         *  VcWork.track, ItWork.audio_track) */
    f32 offense;                        /* 0x014C: BulletSpawn.offense (wnCreate); wnResetCollisionHandle sets coll->offense to it */
    WnStateCallbacks cb;                /* 0x0150: the state row's (wnSetState) */
    WnWorkFn think;                     /* 0x0160: wnThink (proc 0) */
    WnWorkFn trigger_cb;                /* 0x0164: wnTriggerThink's hook (proc 7), as ItWork.trigger_cb / EmWork.per_type_cb (k9, timebomb's trigger test) */
    WnHitFn hurtbox_detect_cb;          /* 0x0168: wnDmgApply, the hit chain's last branch (HitObject.detect_owner set, no damage; Melee
                                         *  Fighter::hurtbox_detect_cb; = RdWork / VcWork.hurtbox_detect_cb) */
    WnDamageFn damage_cb;               /* 0x016C: wnDmgApply runs it after wnAddDamage when the hit did damage; nonzero frees the weapon (= ItWork /
                                         *  EmWork.damage_cb) */
    WnHitFn clash_cb;                   /* 0x0170: wnDmgApply, a dealt hit that met an attack slot of the other object (HitDealt.max_clash) and no damage; nonzero frees the weapon */
    WnWorkFn pre_hitlag_cb;             /* 0x0174: run by wnEnterHitlag when it sets in_hitlag (= RdWork pre_hitlag_cb) */
    WnWorkFn post_hitlag_cb;            /* 0x0178: run by wnExitHitlag when it clears in_hitlag (= RdWork post_hitlag_cb) */
    HitAtkRec atk_rec;                     /* 0x017C: the state's attack record (wnClearAtkRec clears, wnSetAttackId
                                         * sets id from the state row, wnSetState: plRecordAttack(owner, &atk_rec.id,
                                         * ..); WeaponGObj_NewAttackSerial: serial) */
    u32 cmd_vars[4];                    /* 0x019C: the anim-script variables (WeaponScript_SetVariable stores the command's value in cmd_vars[idx], as
                                         *  RiderScript_SetVariable does for RdWork; Melee Fighter::cmd_vars); the ice
                                         *  kind requests its effect when cmd_vars[0] is non-zero and clears it (wnIceAttack_Anim)
                                         *  */
    ScriptSignals script_signals;       /* 0x01AC: cleared as one word (wnInitRuntimeState); set by the script command WeaponScript_SetSignal */
    f32 script_timer;                   /* 0x01B0: the script timer when the frame command WeaponScript_SetSignal ran with arg 0 (it sets frame_signal with
                                         *  it), as ItWork.script_timer / RdWork.script_timer */
    /* 0x01B4 */
    u8 b80 : 1;                         /* only cleared (wnInitRuntimeState) */
    u8 in_hitlag : 1;                   /* 0x40: frozen in hitlag: set by wnEnterHitlag (pre_hitlag_cb), cleared with the set by wnExitHitlag (post_hitlag_cb);
                                         *  wnAnimThink skips the anim and lifetime while set */
    u8 owner_hitlag : 1;                /* 0x20: wnUpdateHitlag: the owner rider's hitlag (wnIsOwnerHitlag -> RiderGObj_IsHitlagWithMachine) */
    u8 owner_hitlag_victim : 1;         /* 0x10: the owner's hitlag_victim (wnIsOwnerHitlagVictim -> RiderGObj_IsHitlagVictimWithMachine) */
    u8 hitlag : 1;                      /* 0x08: own hitlag timer running (wnSetHitlag with hitlag_frames, cleared at 0 by wnUpdateHitlagTimer);
                                         *  WeaponGObj_IsHitlag */
    u8 hitlag_victim : 1;               /* 0x04: set with hitlag when the hit was taken (wnDmgApply's flag); WeaponGObj_IsHitlagVictim */
    u8 no_hitlag : 1;                   /* 0x02: blocks new hitlag (wnSetHitlag, wnUpdateHitlag), as RdWork.no_hitlag */
    u8 owner_can_hit : 1;               /* 0x01: the owner player's own rider may hit it (WeaponGObj_CanOwnerHit for
                                         *  Rider_CheckProjectileHit / vcCheckProjectileCollision, past
                                         *  HitColl_CheckIfSamePlayer): set owner_hit_delay frames into the bomb's
                                         *  blast, for the held time bomb and by the gordo's ground timer */
    /* 0x01B5 the hit filters of wnCheckRiderCollision / wnCheckMachineCollision /
                                         * wnCheckProjectileCollision / Rider_CheckProjectileHit: a hit between the same
                                         * player's objects needs a hits_* / *_can_hit bit, one between teammates
                                         * (HitColl_CheckIfSameTeam, team mode without friendly fire) a team one */
    u8 own_weapons_can_hit : 1;         /* 0x80: the same player's weapons may hit it (the time bomb's blast) */
    u8 team_can_hit : 1;                /* 0x40: teammates' riders and weapons may hit it (WeaponGObj_CanTeamHit; the blast) */
    u8 hits_owner : 1;                  /* 0x20: hits its owner player's rider / machine (the gordo timer) */
    u8 hits_own_weapons : 1;            /* 0x10: hits the same player's weapons (the thrown time bomb) */
    u8 hits_team : 1;                   /* 0x08: hits teammates (the thrown time bomb) */
    u8 in_view : 1;                     /* 0x04: the GX pass 3 camera test (wnIsInView: lbcamera_IsSphereVisible; 1 at create); wnGX's draw passes skip the
                                         *  weapon while clear (= RdWork / VcWork in_view) */
    u8 expired : 1;                     /* 0x02: set by wnDespawn when the kind's expire hook runs instead of the free (lifetime out); wnCountByOwner /
                                         *  wnGetOldestByOwner no longer count the weapon among its owner's live ones */
    u8 env_contact : 1;                 /* 0x01: the env sphere reported an Under, Wall or Top contact this frame (wnUpdateEnvColl, wnUpdateDefaultEnvColl /
                                         *  wnUpdateEnvCollAtOffset / wnUpdateUnderEnvColl /
                                         *  wnUpdateEnvCollFirstHit); cleared by wnEnvCollThink before cb.coll */
    /* 0x01B6 */
    u8 model_hidden : 1;                /* 0x80: the model JObj is not drawn (wnGX skips HSD_GObj_JObjCallback);
                                         *  set by the kinds' explode / vanish code with their effect (wnplasmashot.c,
                                         *  wncracker.c, ..), toggled by the gordo blink (wnGordo_TickBlink), cleared at create */
    u8 owner_hidden : 1;                /* 0x40: the model is not drawn because the rider it is attached to is hidden (wnUpdateOwnerHidden, only while attached;
                                         *  wnGX skips the JObj while set); cleared at create */
    u8 attached : 1;                    /* 0x20: attached to the owner's joint: set by wnAttachToOwner, cleared by wnDetachFromOwner (wnTimeBomb_Detach) and at
                                         *  create; wnTimeBomb_IsBlastAttached, wnTimeBombBlast_Anim */
    u8 var_owner_hidden_set : 1;            /* 0x10: wnUpdateOwnerHidden set owner_hidden itself, so that it clears only its own */
    u8 coll_desc_dirty : 1;             /* 0x08: wnSetState re-points the hurt object's segments at the joints (wnRefreshCollisionSegments, which clears it)
                                         *  while set; no setter in C (= RdWork / VcWork coll_desc_dirty) */
    u8 at_rest : 1;                     /* 0x04: the gordo stopped bouncing (an Under contact with wnGordo_BounceOrStop == 0, which clears accel / vel): its
                                         *  phys / coll hooks skip the gravity and the env sphere while set; cleared at create
                                         *  and on landing (wnGordoGround_Enter) */
    u8 no_shadow : 1;                   /* 0x02: wnUpdateShadowSizeAndVis keeps shadow_active clear while set (wnSetNoShadow sets it, wnClearNoShadow clears it:
                                         *  wnInitRuntimeState picks by common.shadow_size <= 0); = VcWork no_shadow */
    u8 shadow_active : 1;               /* 0x01: the shadow volume is placed this frame (wnUpdateShadowSizeAndVis: a ground hit along gravity);
                                         *  wnUpdateSimpleShadowRender shows shadow_gobj while set and in_view (= ItWork
                                         *  / EmWork / RdWork shadow_active) */
    u8 pad1B7;                          /* 0x01B7 */
    union {                             /* 0x01B8: the kind's own fields */
        WnTail_SpitLarge spitLarge;
        WnTail_FireBullet fireBullet;
        WnTail_Fire fire;
        WnTail_Bomb bomb;
        WnTail_k5 k5;
        WnTail_PlasmaShot4 plasmaShot4;
        WnTail_PlasmaShot5 plasmaShot5;
        WnTail_Needle needle;
        WnTail_Ice ice;
        WnTail_Cracker cracker;
        WnTail_TimeBomb timebomb;
        WnTail_Gordo gordo;
        u8 raw[0x218 - 0x1B8];
    } kind_tail;
    union {                             /* 0x0218: draw_switch.model set by wnCreate for every kind; the item/weapon debug menu
                                         * (dbWeaponSetDrawFlags) stores the whole byte */
        u8 dbg_draw_u8;                 /* the byte the debug menu stores (dbWeaponSetDrawFlags) */
        DrawSwitch draw_switch;         /* wnGX's draw switches (no_shadow: wnUpdateShadowSizeAndVis) */
    };
    u8 pad219[0x220 - 0x219];
} WnWork; /* size 0x220 */


/* RdData.weapons (rdwork.h; Rider_LoadWeapons passes it to wnRegisterKindData): the rider's own weapon data, one entry per weapon kind.
 * wnRegisterKindData stores each entry's data in wnKindData[kind] unless the kind already has data.  Address names (wnRegisterKindData's
 * Tbl / Pair). */
typedef struct T_802201E0_e {
    /* 0x00 */ s32 kind;
    /* 0x04 */ WnData* data;
} T_802201E0_e;
typedef struct T_802201E0 {
    /* 0x00 */ s32 n;
    /* 0x04 */ T_802201E0_e* e;
} T_802201E0;
void wnRegisterKindData(T_802201E0* t);

extern WnData* wnKindData[];                /* [kind]: WnWork.data */
struct HSD_ObjAllocData;
extern struct HSD_ObjAllocData wnParamsPool;
extern struct HSD_ObjAllocData wnGuidedPool;
extern struct HSD_ObjAllocData wnJointPool;

#endif
