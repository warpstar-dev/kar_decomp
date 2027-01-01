#ifndef GAME_HITCOLL_H
#define GAME_HITCOLL_H

/*
 * Hit spheres of the collision code at 0x80189784.. (collision_ResolveTwoObjectSegments ... collision_GetObjectSweepDelta): a HitDesc (offset from a
 * bone + radius) and the HitResult filled per hit.  The names are the units' own (no HAL string).
 */

#include "types.h"
#include "dolphin/mtxtypes.h"

struct HSD_GObj;

typedef struct HitVictim {
    void* victim;
    u32 timer; /* frames until the victim can be hit again: set when hit (collision_ContactSlotsTouchObject), counted down by collision_ContactSlotsTickLifetimes, which frees the slot at 0 */
} HitVictim;

typedef struct HitDesc {
    Vec3 offset;
    f32 size;
    u8 bone_capsule : 1; /* as HitInit.bone_capsule */
    u8 b1 : 7;
    u8 pad[3];
} HitDesc;

typedef struct HitResult {
    s32 state; /* the segment's hurt state (set by clobject_SetSegmentsState through collision_SetSegmentEntryState; 2 is never hit, collision_ResolveObjectVsEntry), first member
                * as in Melee's HurtCapsule */
    HitDesc desc;
    struct HSD_JObj* bone;
    Vec3 pos;      /* the desc's offset in world space this frame (collision_UpdateSegmentEntryEndpoints / collision_UpdateSegmentEntryRadiusAndPoints) */
    Vec3 prev_pos; /* last frame's pos (collision_UpdateSegmentEntryRadiusAndPoints); with desc.bone_capsule the bone origin instead, so pos..prev_pos is a capsule */
    f32 radius;    /* desc.size * the owner's scale (collision_UpdateSegmentEntryRadiusAndPoints); the solvers' sphere radius */
    Vec3 coll_pos; /* the contact point the solvers write (hoshi HitCollLog coll_pos; CoDamageLog.pos copies it) */
} HitResult;

/* one hurt segment of a kind's data (RdData.hurt, VcKindData.hurt, EmData.hurt, ItData.hurt, WnWork.data->hurt,
 * GroundYakuData.hurt): the model joint index and the HitDesc clobject_SetSegmentDesc copies into segs[i]. */
typedef struct HurtDesc {
    s32 joint;
    HitDesc desc;
} HurtDesc; /* size 0x18 */
typedef struct HurtTable {
    HurtDesc* descs;
    s32 count;  /* the segment count (the collision handle's nsegs) */
    s32 anchor_scope;     /* the yaku's anchor scope (GroundYaku.anchor_scope, grYakuInitHurtData) */
} HurtTable;

/*
 * the hit slot (0xC8; refs/kar_wj "motion desc": kar_collision_clear_motion_desc / activate_motion_desc /
 * update_motion_desc_from_model at 0x8018A0C0..) and the collision object that owns them (0xA0; kar_wj
 * kar_collision_object_* at 0x8018C0EC..: alloc/free/reset_handle, update_all_sweep_points, flush_dirty_motion_slots).
 * clobject_AllocHandle (clobject.c) takes the object, 1/2/4/8 hit slots, 1/2 segment entries (HitResult) and
 * one HitSweep from their own HSD_ObjAllocData pools.
 */
/* 0x34: a hit slot's parameters (kar_wj "motion desc"): Trigger_ClearParameterStruct zeroes one,
 * collision_InitMotionDesc copies one into the slot with a single struct assignment. */
typedef struct HitInit {
    /* 0x00 */ s32 damage;       /* base damage (getDamageDealt) */
    /* 0x04 */ f32 damage_scale; /* damage per unit of relative speed (getDamageDealt) */
    /* 0x08 */ Vec3 offset;
    /* 0x14 */ f32 scale;
    /* 0x18 */ f32 push_out; /* collision_ComputeSweptContactNormal skips the push-out when 0 */
    /* 0x1C */ f32 weight; /* collision_BlendContactNormalsByWeight's slerp factor (kar_wj names that function by it; HitDamage.knockback_dir) */
    /* 0x20 */ f32 amount; /* collision_CalcDamageAmount returns amount + amount_scale * |relative motion| (the two
                         * sweeps' difference), as getDamageDealt does with damage / damage_scale; coSetDamageLog
                         * logs it as CoDamageLog.amount */
    /* 0x24 */ f32 amount_scale; /* the machine slots set it (vcInitHeadOnHitColl / vcInitCandyHitColl / vcInitBoostHitColl) */
    /* 0x28 */ f32 min_rel_speed; /* -1 = off; else the two sweeps' relative motion must reach it for a hit (collision.c check) */
    /* 0x2C: word-wide bitfields. The HitCmd decoders (gryakuscript.c, rdscript.c, vcscript.c, emscript.c,
     * wnscript.c, itscript.c) store target_kinds and rehit_frames across byte boundaries (lwz / rlwimi / stw);
     * CodeWarrior narrows every other access to the byte or halfword the field lies in (lbz, the lhz of
     * rehit_frames). */
    /* 0x2C */ u32 attack_kind : 5; /* the attack kind: HitDamage.kind = it (HitColl_ActOnCollision), the damage effect
                                      * row (clobject_RequestDamageEffect: clobject_DamageEffectTable[it]); 8 never
                                      * hits, two 9 slots meet only when they differ (HitColl_CheckCollision); the
                                      * collision draw picks the capsule colour by it (8, 9: own colours;
                                      * Hit_DrawCapsule) */
    u32 sfx_severity : 3; /* the sound within the row: hit_sfx[sfx][sfx_severity] (clobject_RequestDamageSFX), as Melee HitCapsule.sfx_kind / sfx_severity */
    /* 0x2D */ u32 sfx : 4; /* the hit sound row (clobject_RequestDamageSFX: sfx[row][sfx_severity] when damaged; 0 none) */
    u32 var_can_clash : 1; /* two slots meet each other only when both have it (HitColl_CheckCollision: collision_CalcClashDamage, clash_cb) */
    u32 hits_air : 1;    /* hits an object whose ground_or_air is 1 (HitColl_CheckCollision; the HitCmd decoders store h0.f) */
    u32 hits_ground : 1; /* hits an object whose ground_or_air is 0 (h0.e); an object with 2 is hit by every slot */
    u32 target_kinds : 7; /* the HitObject kinds (bit 1 << kind) this slot hits (HitColl_CheckCollision) */
    /* 0x2E */ u32 rehit_frames : 8; /* collision_ContactSlotsTouchObject sets a contact slot's HitVictim.timer to it */
    /* 0x2F */ u32 ignore_scale : 1; /* scale is the radius as it is, not times the owner's scale (the solvers, the debug draw) */
    u32 always_hit : 1; /* hits the first hurt segment without a shape test (collision_ResolveObjectVsEntry) and never clashes */
    /* 0x30 */ u8 group : 3; /* slots of one group share contact slots (clobject_InheritVictims) */
    u8 var_hits_camera_eye : 1; /* only read by clobject_FindCameraHitAtPoint, whose callers all pass the camera eye (camUpdateEyeHits) */
    u8 bone_capsule : 1; /* the shape is the capsule bone origin .. offset instead of the sphere swept since the last frame; two such shapes never meet */
    u8 x30_b5 : 1;
    u8 x30_b6 : 1;
    u8 x30_b7 : 1;
    /* 0x31 */ u8 pad31[0x34 - 0x31];
} HitInit; /* size 0x34 */

typedef struct HitCapsule {
    /* 0x00 */ s32 state; /* 0 off, 1 on (collision_ActivateMotionDesc), 2/3 (collision_UpdateMotionDescFromModel) */
    /* 0x04 */ HitInit init;
    /* 0x38 */ struct HSD_JObj* jobj; /* bone (collision_UpdateMotionDescFromModel) */
    /* 0x3C */ u8 next_slot; /* the contact slot collision_ContactSlotsTouchObject overwrites when all 12 are taken (round robin; cleared by collision_ClearContactSlots) */
    /* 0x3D */ u8 pad3D[0x40 - 0x3D];
    /* 0x40 */ Vec3 pos;      /* init.offset in world space this frame (collision_UpdateMotionDescFromModel / collision_UpdateMotionDescFromPoint) */
    /* 0x4C */ f32 radius;    /* init.scale, times the owner's scale unless init.ignore_scale; the solvers' sphere radius */
    /* 0x50 */ Vec3 prev_pos; /* last frame's pos (HitSweep cur / prev play the same parts in collision_GetObjectSweepDelta); with
                               * init.bone_capsule the bone origin instead, so pos..prev_pos is a capsule */
    /* 0x5C */ Vec3 coll_pos; /* the contact point the solvers write (Melee lbColl HitCapsule.hurt_coll_pos) */
    /* 0x68 */ HitVictim victims[12]; /* contact slots */
} HitCapsule; /* size 0xC8 */

/* kar_wj "sweep points": this and the previous frame's position */
typedef struct HitSweep {
    Vec3 cur;
    Vec3 prev;
} HitSweep; /* size 0x18 */

/* HitObject.damage_cb, called by coSetDamageLog after every contact: the owner GObj, whether the contact dealt damage
 * (it passed the threshold and the object was not invincible), the victim's segment, the attacker's hit slot, and the
 * damage / knock amounts.  The rider / machine / enemy / item / weapon / yaku callbacks forward to
 * clobject_RequestDamageEffect (+ clobject_RequestDamageSFX for the hit sound). */
typedef void (*HitDamageCallback)(struct HSD_GObj* owner, s32 damaged, struct HitResult* seg, struct HitCapsule* src, f32 damage, f32 amount);

/* the hit taken this frame, HitObject 0x1C..0x58 (gryakubreakicicle.c's assert names the hook's argument 'damage' and
 * its 0x14 'attack_vector'): HitColl_ActOnCollision fills it from the damage log's strongest entry (when its
 * amount is above 0), coSetDamageLog sums the damage, clobject_ClearDamage clears the amounts.  The owners' damage code reads it:
 * Rider_DmgApply hands it to Rider_AddDamage / Rider_StartGetOffDamage (and Rider_StartGetOffDamage to the rider's damage hooks through Rider_RunDamageCallbacks),
 * the yakus' GroundYaku.damage_cb hook gets it from gryaku_ProcDamageCallbacks. */
typedef struct HitDamage {
    /* 0x00 */ s32 log_index;     /* the damage-log entry: coGetDamageLog(o, log_index) gives the hit's source */
    /* 0x04 */ s32 attacker_kind; /* the attacker HitObject's kind (0 rider, 2 machine, 3 enemy, 4 item, 5 weapon, 6 yaku) */
    /* 0x08 */ f32 amount;        /* the strongest contact's amount (0: not hit this frame) */
    /* 0x0C */ f32 taken;         /* the damage taken (coSetDamageLog adds every damaging contact's) */
    /* 0x10 */ f32 max_taken;     /* the largest single damage taken (coSetDamageLog) */
    /* 0x14 */ Vec3 attack_vector; /* the hit direction (collision_ComputeSweptContactNormal: the relative motion / the centre line, normalized; else
                                   * the object's gravity_up) */
    /* 0x20 */ Vec3 knockback_dir; /* the knock-back direction: attack_vector slerped toward the victim's gravity_up by
                                   * the slot's init.weight (collision_BlendContactNormalsByWeight); the rider's knockback_vel
                                   * and the machine's knockback_vel are it * amount * knockback_scale (rdgetoffdamage.c,
                                   * vcdamage.c) */
    /* 0x2C */ Vec3 log_pos;      /* the log entry's pos (the victim segment's coll_pos) */
    /* 0x38 */ s32 kind;          /* the attacker slot's init.attack_kind (the attack kind: fn_Rider_CheerDamage, the rider's damage motion) */
} HitDamage; /* size 0x3C */

/* the hit dealt this frame, HitObject 0x58..0x63: coSetDamageLog keeps the largest damage dealt and the victim's owner,
 * HitColl_CheckCollision the largest clash amount, clobject_ClearDamage clears it. Every user hands its address on as
 * one record: Rider_DmgApply / vcDmgApply to RdWork.deal_dmg_cb (when max_dealt), wnDmgApply to the weapon's clash_cb
 * (when max_clash), kind hit (when max_dealt) and hurtbox_detect_cb hooks.  HitObject.detect_owner is not part of it:
 * Rider_DmgApply and gryaku_ProcDamageCallbacks pass &detect_owner on by itself. */
typedef struct HitDealt {
    /* 0x0 */ f32 max_dealt;           /* the largest damage dealt (coSetDamageLog: dealt * the owner's offense) */
    /* 0x4 */ struct HSD_GObj* victim; /* the owner of the object it was dealt to */
    /* 0x8 */ f32 max_clash;            /* the largest amount of its attack slots that met an attack slot of the other object (HitColl_CheckCollision); the hitlag comes from it before max_dealt */
} HitDealt; /* size 0xC */

/* HitObject.base_state / timer_state (Melee HurtCapsuleState): the larger one is the effective state
 * (clobject_GetEffectiveState) */
typedef enum HurtState {
    HurtState_Normal,
    HurtState_Invincible, /* invincible_timer or invincible_held */
    HurtState_Intangible, /* intangible_timer or intangible_held */
} HurtState;

typedef struct HitObject {
    /* 0x00 */ s32 kind; /* the owner kind (clobject.c's init argument; 0 rider, 2 machine, 3 enemy, 4 item, 5 weapon,
                          * 6 yaku: HitDamage.attacker_kind; HitInit.target_kinds masks 1 << it, HitColl_CheckCollision) */
    /* 0x04 */ struct HSD_GObj* owner; /* the owner GObj (clobject_AllocHandle's 1st argument: the rider / machine /
                                         * enemy / item ->gobj); coSetDamageLog hands it to the damage_cb callback */
    /* 0x08 */ s32 nSlots;
    /* 0x0C */ HitCapsule* slots;
    /* 0x10 */ s32 nSegs;
    /* 0x14 */ HitResult* segs;
    /* 0x18 */ struct HitObject* link; /* a linked object whose segs count with this one's (HitColl_CheckCollision adds
                                         * link->nSegs; clobject_GetLinkedEffectiveState follows it); a machine's .coll
                                         * -> its rider's (MachineGObj_OnRiderBoard) */
    /* 0x1C */ HitDamage damage; /* the hit taken this frame (HitColl_ActOnCollision) */
    /* 0x58 */ HitDealt dealt; /* the hit dealt this frame (as the attacker) */
    /* 0x64 */ struct HSD_GObj* detect_owner; /* the owner GObj of an attack_kind 9 slot that met this object (HitColl_CheckCollision:
                          * b->detect_owner = a->owner, against its hit slots or hurt segments); 0 at reset (clobject_ClearDamage); while set with
                          * no damage the hit chain's last branch runs hurtbox_detect_cb (Melee Fighter::hurtbox_detect_cb's unk_gobj); Rider_DmgApply hands &detect_owner to
                          * RdWork.hurtbox_detect_cb when non-NULL,
                         * gryaku_ProcDamageCallbacks to GroundYaku.hurtbox_detect_cb */
    /* 0x68 */ HitSweep* sweep;
    /* 0x6C */ f32 scale;
    /* 0x70 */ Vec3 gravity_up; /* the owner's gravity_up, stored by clobject_ResetHandle / clobject_Update (rider, machine;
                          * NULL keeps it); the knock-back direction leans toward it
                          * (collision_BlendContactNormalsByWeight) */
    /* 0x7C */ f32 offense; /* the attacker's damage scale: coSetDamageLog deals getDamageDealt * it (1 at
                          * clobject_ResetHandle); machines VcParam offense * K (vcApplyOffenseDefense), the rider
                          * its machine's (Rider_UpdateOffense: MachineGObj_GetOffense) */
    /* 0x80 */ f32 defense; /* the victim's absorbed fraction: coSetDamageLog takes amount - amount * it and dmg - dmg * it
                          * (0 at reset); machines VcParam defense (vcInitHurtData, vcApplyOffenseDefense) */
    /* hurt states 0 normal, 1 invincible, 2 intangible (Melee's HurtCapsuleState): the effective state is
     * max(base_state, timer_state) (clobject_GetEffectiveState); timer_state follows the two timers and holds. */
    /* 0x84 */ s32 base_state;  /* set directly (Rider_SetHurtState / vcSetHurtState) */
    /* 0x88 */ s32 timer_state; /* 2 while intangible_timer or intangible_held, else 1 while invincible_timer or invincible_held */
    /* 0x8C */ HitDamageCallback damage_cb; /* the owner's damage callback (Rider_InitHurtData, vcInitHurtData,
                                             * Enemy_InitHurtData, CityItem_InitHurtData, wnInitHurtData,
                                             * grYakuInitHurtData) */
    /* 0x90 */ void (*clash_cb)(struct HSD_GObj* owner, struct HitCapsule* slot, f32 amount); /* HitColl_CheckCollision calls it on both
                                             * objects when a hit slot of each meet (collision_CalcClashDamage's amount, clobject.c clears it) */
    /* 0x94 */ s32 intangible_timer; /* HurtData_UpdateIntangibility (kar_wj kar_collision_object_set_disable_timer) */
    /* 0x98 */ s32 invincible_timer; /* kar_wj "enable" timer (HurtData_TickInvincibility ticks it) */
    /* 0x9C */ u16 intangible_held : 1; /* HurtData_BeginIntangibility / EndDisable */
    u16 invincible_held : 1; /* HurtData_BeginInvincibility / HurtData_EndInvincibility */
    u16 ground_or_air : 2; /* 0 grounded, 1 airborne, 2 either: an attack slot hits it only with hits_ground / hits_air
                            * set to match (2: always; HitColl_CheckCollision); the reset's 4th argument
                            * (clobject_ResetHandle, clobject_Update): the rider's / machine's ground_or_air, an
                            * item's is_airborne, 2 for enemies and yaku */
    u16 var_slots_dirty : 1; /* hit slots dirty */
    u16 var_segs_state_set : 1; /* segments were put in a non-zero hurt state; clobject_ResetSegmentsState puts them back */
    u16 mask : 8; /* disabled hit slots */
    u16 rest : 2;
} HitObject; /* size 0xA0 */

/* one hit sphere with its owner's id (0xD8; kar_wj kar_collision_object_init_from_desc / update_motion /
 * set_radius_and_response_scale at 0x8018AFE4..0x8018B19C): RdWork 0x674, VcWork 0xA20, ItWork 0x250 (the ItWork / RdWork
 * fields after it start at +0xD8).  Trigger_Init loads it from a HitTriggerDesc. */
typedef struct HitTriggerDesc {
    /* 0x00 */ s32 shape;               /* 1 = a box (Trigger_CheckBoxColl, Trigger_BuildBoxFaces), else a sphere swept from its last position */
    /* 0x04 */ f32 radius;  /* -> hit.init.scale */
    /* 0x08 */ Vec3 offset; /* -> hit.init.offset */
} HitTriggerDesc;

/* a trigger sphere with the model joint it follows: RdData.trigger_sphere / VcData.trigger_sphere (Rider_InitHitTrigger / vcInitHitTrigger:
 * Trigger_Init(&hit_trigger, &src->desc, parts[src->joint].jobj, ..)). */
typedef struct HitTriggerSrc {
    /* 0x00 */ s32 joint;
    /* 0x04 */ HitTriggerDesc desc;
} HitTriggerSrc;

typedef struct HitTrigger {
    /* 0x00 */ s32 shape;               /* HitTriggerDesc.shape */
    /* 0x04 */ HitCapsule hit;
    /* 0xCC */ f32 response_scale; /* Trigger_SetRadiusAndResponseScale / Trigger_InitRadiusFromDesc */
    /* 0xD0 */ f32 owner_scale; /* the owner's scale (Trigger_UpdateMotion: rider base_scale, machine model_scale, item
                             * scale); the trigger radius is hit.init.scale * it (getRadius,
                             * collision_ResolveTwoObjectSegments) */
    /* 0xD4 */ f32 weight; /* Trigger_UpdateMotion's second value: the rider's weight / the machine's param.weight (50
                             * for items); weighs the two sides of a bump (Trigger_CalcPairPushback) */
} HitTrigger; /* size 0xD8 */

#ifdef __cplusplus
extern "C" {
#endif

/* collision-object helpers (forms from the definitions). */
void Trigger_ClearParameterStruct(HitInit* init); /* 0x8018A0C0 */
void collision_ActivateMotionDesc(HitCapsule* hit, HitInit* init, struct HSD_JObj* jobj); /* 0x8018A0E8: state 1 + collision_InitMotionDesc */
void collision_InitMotionDesc(HitCapsule* hit, HitInit* init, struct HSD_JObj* jobj); /* 0x8018A118 */
void collision_UpdateMotionDescFromModel(HitCapsule* hit, f32 scale); /* 0x8018A188 */
void Hit_SetInactive(HitCapsule* hit); /* 0x80189D1C */
void Hit_SetActive(HitCapsule* hit); /* 0x80189D28 */
void collision_ClearContactSlots(HitCapsule* hit); /* 0x80189D34 */
void collision_CopyContactSlots(HitCapsule* src, HitCapsule* dst);
void collision_InitSegmentEntryFromDesc(HitResult* r, HitDesc* desc, struct HSD_JObj* bone); /* 0x80189BE8: r->bone = bone, r->desc = *desc */
void clobject_SetSegmentDesc(HitObject* o, s32 i, struct HSD_JObj* bone, HitDesc* desc); /* 0x8018C598: segs[i] */
void clobject_DisableHitSlot(HitObject* o, s32 i); /* 0x8018C7F8 */
void clobject_DisableAllHitSlots(HitObject* o); /* 0x8018C824 */
void HurtData_BeginIntangibility(HitObject* p); /* 0x8018CB04: sets intangible_held */
void HurtData_EndIntangibility(HitObject* p); /* 0x8018CB28 */
void clobject_Update(HitObject* o, Vec3* pos, f32 scale, s32 ground_or_air, Vec3* v);
s32 clobject_GetLinkedEffectiveState(HitObject* p);
void HitColl_Init(HitObject* owner); /* 0x8018CF64: callers pass the rider / machine / item / enemy / yaku .coll object */
void HitColl_SetDamageLogEnabled(u8 value); /* 0x8018CF84 */

s32 collision_ComputeSweptContactNormal(HitCapsule* p, HitSweep* pa, HitResult* q, HitSweep* qa, Vec3* out);
s32 collision_TestPointVsSweptSphere(HitCapsule* cap, Vec3* p, f32 scale);
/* 0x8018D9C0: the first active slot (state != 0, init.var_hits_camera_eye) of o whose capsule p is in; *out = its init.attack_kind (camUpdateEyeHits) */
s32 clobject_FindCameraHitAtPoint(HitObject* obj, Vec3* p, s32* out);
s32 collision_ResolveTwoObjectSegments(HitCapsule* a, HitCapsule* b, f32 x, f32 y);
s32 Trigger_CheckColl(HitTrigger* a, HitTrigger* b);
void Trigger_ClearPairContact(void* a, HitTrigger* b, void* c, HitTrigger* d);
/* the trigger response between two objects (rider / machine / item, each with its trigger); non-zero on contact */
s32 Trigger_CalcPairPushback(void* objA, HitTrigger* A, Vec3* outA, f32* lenA, void* objB, HitTrigger* B, Vec3* outB, f32* lenB);
void Trigger_GetCollPos(HitTrigger* p, Vec3* out);

#ifdef __cplusplus
}
#endif

/* the hit collision functions (0x80188720..0x8018DD14) whose definitions use only header types */
s32 collision_ResolveObjectVsEntry(HitCapsule* a, HitResult* b, s32 flag);
s32 collision_ResolveObjectVsSegmentEntry(HitCapsule* a, HitResult* b);
s32 collision_ContactSlotsTouchObject(HitCapsule* c, s32 type, void* victim);
void collision_ContactSlotsRemoveObject(HitCapsule* hit, void* victim);
BOOL collision_HasContactSlotObject(void* victim, HitCapsule* hit);
void collision_GetObjectSweepDelta(HitCapsule* hit, HitSweep* sweep, Vec3* out);
void collision_BlendContactNormalsByWeight(HitCapsule* p, Vec3* a, Vec3* b, Vec3* out);
void Trigger_Init(HitTrigger* t, HitTriggerDesc* desc, struct HSD_JObj* jobj, f32 a, f32 b); /* 0x8018AFE4 */
f32 collision_CalcDamageAmount(HitCapsule* a, HitSweep* as, HitResult* d, HitSweep* ds); /* the contact amount: init.amount + init.amount_scale * |a's sweep - d's sweep| */
void Trigger_ActivateAndUpdate(HitTrigger* t, f32 a, f32 b);
void Trigger_UpdateMotion(HitTrigger* t, f32 owner_scale, f32 weight);
void Trigger_SetRadiusAndResponseScale(HitTrigger* t, f32 radius, f32 response_scale);
void Trigger_InitRadiusFromDesc(HitTrigger* t, HitTriggerDesc* desc);

/* one face of a trigger's box (Trigger_BuildBoxFaces fills six): the outward normal and its four corners;
 * Trigger_DrawCollision draws p[0] -> n for each */
typedef struct HitBoxFace {
    /* 0x00 */ Vec3 n;
    /* 0x0C */ Vec3 p[4];
} HitBoxFace; /* size 0x3C */
void Trigger_BuildBoxFaces(HitTrigger* t, HitBoxFace* out);
void clobject_Init(void);
void clobject_FreeHandle(HitObject* a);
void clobject_SetSegmentsState(HitObject* o, s32 on);
void clobject_UpdateSegments(HitObject* o);
void clobject_UpdateActiveHitSlots(HitObject* o);
void clobject_TickContactLifetimes(HitObject* o);
void clobject_InheritVictims(HitObject* o, HitCapsule* h);
void HurtData_BeginInvincibility(HitObject* p);
void HurtData_EndInvincibility(HitObject* p);
s32 clobject_GetEffectiveState(HitObject* p);
u32 clobject_GetSlotIndex(HitObject* o, HitCapsule* slot); /* the slot's index in o->slots */

/* the collision debug draw (0x8008238C..0x8008294C, one unit per function): each draws the shape when its colour's
 * blend mode (alpha 0xFF: 0, else 2) is the pass's, and returns 1 then; Hit_DrawCollision draws an object's motion
 * slots and segment entries (Hurt_DrawHurtbox by the effective hurt state). */
s32 Hit_DrawCapsule(HitCapsule* p, u32 blend, f32 scale);
s32 Hurt_DrawHurtboxByState(HitResult* p, u32 blend, f32 scale);
s32 Hurt_DrawHurtbox(HitResult* p, s32 kind, u32 blend, f32 scale);
s32 Hit_DrawInhaleCapsule(HitCapsule* p, u32 blend, f32 scale);
s32 Trigger_DrawCollision(HitTrigger* p, u32 blend, f32 scale);
s32 Hit_DrawCollision(HitObject* o, u32 blend);

/* an action state's attack record, RdWork 0x794 / VcWork 0xBAC (0x20 bytes; = the Rec / Dst views of
 * Machine_StoreAttacker). id is the state row's atk_id (Rider_SetAttackId; the machine merges its state_atk_id /
 * action_atk_id words into it, vcUpdateAttackId); when its byte 3 changes a new serial is drawn
 * (plIncrementAttackSerial). Machine_StoreAttacker(port, victim port, attacker rec, victim rec) copies the attacker's
 * id / info / serial / port into the victim's last_attacker / last_info / last_serial / port and marks the victim's
 * port in the attacker's info.rivals.mask; plRecordAttack counts byte 3 (the kind, < 27) in the clear checker and tests
 * push. */
typedef union HitAtkId {
    u32 w;
    struct {
        u8 x0;
        u8 x1;
        u8 head_on : 1;                 /* 0x80: vcUpdateHeadOnHitColl sets / clears it */
        u8 b40 : 1;
        u8 rail : 1;                    /* 0x20: set in the rows of the RailRun / RailChange states */
        u8 push : 1;                    /* 0x10: set in the rows of the *Push states; plRecordAttack sets PlState.pushed */
        u8 lo : 4;
        u8 kind;                        /* the kind the clear checker counts (plRecordAttack / Machine_StoreAttacker; < 27
                                         * indexes PlStateCnt.c, plwork.h) */
    } b;
} HitAtkId;

struct HSD_GObj;
void plRecordAttack(struct HSD_GObj* gobj, HitAtkId* b, HitAtkId c);
typedef struct HitAtkInfo {
    s32 enemy_defeat_num; /* enemies this attack defeated: plRecordEnemyDefeat adds one per defeat, the
                                         * state change resets it (Rider_SetAttackId / vcUpdateAttackId ..);
                                         * Machine_StoreAttacker / plRecordEnemyDefeat keep the largest per kind
                                         * (PlState.enemy_defeat_max) */
    u16 x4;
    struct {
        u16 hi : 7;
        u16 mask : 8;                   /* the victim ports hit (Machine_StoreAttacker: |= 1 << port) */
        u16 flag : 1;                   /* set by Machine_StoreAttacker */
    } rivals;                           /* the rivals this attack hit (their count's maximum per kind goes to PlState.rival_hit_max) */
} HitAtkInfo;
typedef struct HitAtkRec {
    HitAtkId id;                        /* 0x00: the state's attack id (the attacker's goes to the victim's last_attacker) */
    HitAtkId last_attacker;                        /* 0x04: the last attacker's id (Machine_StoreAttacker) */
    HitAtkInfo info;                    /* 0x08: the state's hit info (the attacker's goes to the victim's last_info) */
    HitAtkInfo last_info;               /* 0x10: the last attacker's info */
    u16 serial;                            /* 0x18: the serial (plIncrementAttackSerial, u16) */
    u16 last_serial;                    /* 0x1A: the last attacker's serial */
    s32 port;                            /* 0x1C: the last attacker's port (5: none, vcClearAtkRec) */
} HitAtkRec;

/* an entry of clobject.c's damage log (0x1C apart; coGetDamageLog(o, o->damage.log_index) asserts "in coGetDamageLog
 * error" unless o is the log's object): the hit's source, kind 0 a rider, 1 a machine, 5 a weapon GObj (3: a stage
 * object), as Item_UpdateAttackerPly / gryakulib_UpdateAttackerPly read it. */
typedef struct CoDamageLog {
    HitObject* attacker; /* the attacking object (kind its kind, owner its GObj; coSetDamageLog) */
    HitCapsule* hit;     /* the attacker's hit slot (clobject_GetSlotIndex gives its index) */
    HitResult* seg;      /* the victim's segment */
    Vec3 pos;            /* seg->coll_pos */
    f32 amount;
} CoDamageLog; /* size 0x1C */
/* the log itself (coDamageLog): HitColl_Init clears it for one object (owner), coSetDamageLog appends (20 max) */
typedef struct CoDamageLogTable {
    u8 slot_hit[8]; /* HitColl_CheckCollision: per hit slot of the first object, whether it passed the slot filter
                     * (state, always_hit clear, attack_kind != 8, kind mask, hurt mode); the slot-against-slot pass tries only those */
    u8 enabled; /* HitColl_SetDamageLogEnabled stores it, HitColl_Init sets it; HitColl_CheckCollision runs its
                 * slot-against-slot pass only while it is set */
    u8 pad9[0xC - 0x9];
    CoDamageLog entries[20];
    u32 count;
    HitObject* owner;
} CoDamageLogTable;
CoDamageLog* coGetDamageLog(HitObject* o, s32 i);

void collision_UpdateSegmentEntryEndpoints(HitResult* r);
void collision_SetSegmentEntryState(HitResult* r, s32 state);
void collision_UpdateSegmentEntryRadiusAndPoints(HitResult* r, f32 scale);
void clobject_ResetSegmentsState(HitObject* o);
s32 HurtData_TickIntangibility(HitObject* p);
s32 HurtData_TickInvincibility(HitObject* p);

s32 collision_SolveSweptSphereVsSegment(Vec3* a0, Vec3* a1, Vec3* b0, Vec3* b1, Vec3* out, Vec3* out2, f32 ra, f32 rb);
void collision_GetSegmentEntrySweepDelta(HitResult* hurt, HitSweep* sweep, Vec3* out);

f32 collision_CalcClashDamage(HitCapsule* a, HitSweep* as, HitCapsule* d, HitSweep* ds);
f32 getDamageDealt(HitCapsule* a, HitSweep* as, HitResult* d, HitSweep* ds);
void HitColl_CheckCollision(HitObject* a, HitObject* b);

struct HitCapsule;
struct HitObject;
struct HitResult;
void dbEnemyInit(void);
void dbEnemyPrint(void);
void collision_ContactSlotsTickLifetimes(struct HitCapsule* hit);
void collision_UpdateMotionDescFromPoint(struct HitCapsule* hit, struct Vec3* pos, f32 scale);
void coSetDamageLog(struct HitObject* v, struct HitResult* hit, struct HitObject* owner, struct HitCapsule* src);
s32 clobject_SlotOverlapsObject(struct HitCapsule* hit, struct HitObject* o);
void coApplyHitInit(HitObject* arg0, s32 idx, HitInit* init);
s32 Trigger_CheckBoxColl(HitTrigger* a, HitTrigger* b);

#endif
