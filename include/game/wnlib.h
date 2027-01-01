#ifndef GAME_WNLIB_H
#define GAME_WNLIB_H

/*
 * weapon (wn*, 0x8021EFD8..) common helpers.  `p` is the weapon's work block (WnWork, game/wnwork.h), `gobj`
 * the weapon GObj (its user data is the WnWork).  typed.  wnSetState (set state)
 * and wnPlaySFX take a trailing argument the definition never reads (every caller passes it: f3 / r5).
 */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/sfxid.h"
#include "game/wnwork.h"

struct HSD_GObj;
struct HSD_CObj;

/* the weapon spawn descriptor the rider attacks fill for wnCreate (Rider_CreateBomb, Rider_CreateSpit,
 * Rider_CreateGordo ...).  wnCreate copies it into the new WnWork. */
typedef struct BulletSpawn {
    s32 kind;                           /* 0x00: -> WnWork.kind */
    struct HSD_GObj* owner;             /* 0x04: -> WnWork.owner */
    struct HSD_GObj* owner2;            /* 0x08: -> WnWork.owner2 */
    u8 uses_hitlag;                     /* 0x0C: -> WnWork.uses_hitlag (1 for two of rdabilityweapon.c's shots, 0 for the rest) */
    Vec3 pos;                           /* 0x10: -> WnWork.pos / prev_pos / joint_pos */
    Vec3 dir_a;                         /* 0x1C: wnSetOrientation's a */
    Vec3 dir_b;                         /* 0x28: wnSetOrientation's b */
    f32 scale;                          /* 0x34: -> WnWork.scale_default */
    Vec3 vel;                           /* 0x38: -> WnWork.spawn_vel: the launch velocity (the spawners: the machine's
                                         * position delta + the rider's vel, or + the shot's own speed for the fire
                                         * bullet and the cracker; zero for the auras) */
    s32 coll_ground_or_air;             /* 0x44: -> WnWork.coll_ground_or_air (the shots of rdabilityweapon.c pass 1 or 0 per kind) */
    f32 offense;                        /* 0x48: -> WnWork.offense: the shooter machine's MachineGObj_GetOffense (Rider_CreateSpit, Rider_CreateFireBullet, Rider_CreateBomb ..) */
} BulletSpawn; /* size 0x4C */

#ifdef __cplusplus
extern "C" {
#endif
struct WnWork;

struct HSD_GObj* wnCreate(BulletSpawn* desc);
void wnSetState(WnWork* p, s32 state, s32 flags, f32 fa, f32 fb, f32 fc);
void wnClearAccelVel(WnWork* p);
void wnSetOrientation(WnWork* p, Vec3* a, Vec3* b);
s32 wnIsOwnerHitlag(WnWork* p);
s32 wnIsOwnerHitlagVictim(WnWork* p);
void wnRebuildCollShape(WnWork* p);
void wnUpdateEnvColl(WnWork* p);
BOOL wnHasUnderContact(WnWork* p);
void wnGetUnderContactNormal(WnWork* p, Vec3* out);
void wnPlaySFX(WnWork* p, SfxId a, s32 b);
void wnDespawnGObj(struct HSD_GObj* gobj);
s32 WeaponGObj_GetOwnerPly(struct HSD_GObj* gobj);
struct HitObject* WeaponGObj_GetHurtData(struct HSD_GObj* gobj);
void wnUpdateGuided(WnWork* p);
void wnTurnTowardTarget(WnWork* p, f32 a, f32 b);
WnGuided* wnAllocGuided(struct HSD_GObj* owner, WnGuidedDesc* desc);
void wnGuidedUpdate(WnGuided* p, Vec3* pos, Vec3* dir, f32 radius, s32 id);
void wnFreeGuided(WnGuided* p);

/* the weapon functions (0x8021EFD8..0x8022B554: wnanim / wnparts / wneffect / wnguided and the kinds; few DOL file strings pin their files), address order. */
/* (wnPlaySFXAtEmitter takes the third argument every caller passes; fn_wnPlasmaShot3_RequestBrokenEffect / fn_wnPlasmaShot4_RequestBrokenEffect are empty and take the callers' arguments). */
void wnInitPools(void);
void wnInitRuntimeState(WnWork* p);
void wnThink(struct HSD_GObj* gobj);
void wnAnimThink(struct HSD_GObj* gobj);
void wnPhysicsThink(struct HSD_GObj* gobj);
void wnEnvCollThink(struct HSD_GObj* gobj);
void wnPostColl(struct HSD_GObj* gobj);
void wnTriggerThink(struct HSD_GObj* gobj);
void fn_8021FC70(struct HSD_GObj* gobj);
void wnUpdateHitColl(struct HSD_GObj* gobj);
void wnDmgApply(struct HSD_GObj* gobj);
void wnUpdatePrevPos(struct HSD_GObj* gobj);
void wnUserDataDtor(void* user_data);
void wnGX(struct HSD_GObj* gobj, u32 pass);
void wnClearKindDataTable(void);
void wnLoadCommon(void);
void wnSetOrientationByForward(WnWork* p, Vec3* a, Vec3* b);
void wnUpdateModelTransform(WnWork* p);
void wnClearAccel(WnWork* p);
void wnDespawn(WnWork* p);
void wnAttachToOwner(WnWork* p, s32 i);
void wnDetachFromOwner(WnWork* p, s32 i);
void wnUpdateOwnerHidden(WnWork* p);
void wnUpdateGravity(WnWork* p);
void wnAllocParams(WnWork* p);
void wnCopyAttr(WnWork* p);
void wnReloadParam(WnWork* p);
void wnInitParamsPool(void);
void wnAdvanceAnim(WnWork* p);
void wnUpdateAnim(WnWork* p);
void wnRemoveJobjAnim(WnWork* p);
void wnSetAnimRate(WnWork* p, f32 f);
void wnBindJobjAnimation(WnWork* p, f32 fa, f32 fb);
void wnSetFrameCommandStream(WnWork* p, u32* cmds);
void wnResetScript(WnWork* p);
struct HitResult;
struct HitCapsule;
struct EfObj;
void wnCollisionDamageEffectCallback(struct HSD_GObj* gobj, s32 damaged, struct HitResult* seg, struct HitCapsule* src, f32 damage, f32 amount);
struct HitInit;
void wnUpdateHitSlot(WnWork* p, s32 a, s32 b, struct HitInit* desc);
void wnRefreshCollisionSegments(WnWork* p);
void wnInitHurtData(WnWork* p);
void wnResetCollisionHandle(WnWork* p);
void wnFreeCollisionHandle(WnWork* p);
void wnCheckRiderCollision(WnWork* p);
void wnCheckMachineCollision(WnWork* p);
void wnCheckProjectileCollision(WnWork* p);
void wnCheckEventActorCollision(WnWork* p);
void wnCheckStageHazardColl(WnWork* p);
void wnAllocJoints(WnWork* p);
void wnCollectWeaponParts(WnWork* p);
void wnAllocEfGroups(WnWork* p);
void wnFreeEfGroups(WnWork* p);
void wnDestroyEfGroup(WnWork* p);
void wnDestroyStateEfGroup(WnWork* p);
void wnAllocEnvSphere(WnWork* p);
void wnFreeEnvSphere(WnWork* p);
void wnUpdateDefaultEnvColl(WnWork* p);
void wnUpdateEnvCollAtOffset(WnWork* p, struct Vec3* d, f32 f);
void wnUpdateUnderEnvColl(WnWork* p);
void wnUpdateEnvCollFirstHit(WnWork* p);
s32 wnGetUnderContactFaceId(WnWork* p);
BOOL wnHasWallContact(WnWork* p);
void wnClearAtkRec(WnWork* p);
void WeaponGObj_NewAttackSerial(struct HSD_GObj* gobj);
void wnUpdateHitlag(WnWork* p);
void wnUpdateHitlagTimer(WnWork* p);
void wnSetHitlag(WnWork* p, s32 a, s32 flag, f32 scale);
s32 wnCalcHitlag(WnWork* p, s32 a, f32 scale);
void wnEnterHitlag(WnWork* p);
void wnExitHitlag(WnWork* p);
void wnCreateSimpleShadowGObj(WnWork* p);
void wnSetNoShadow(WnWork* p);
void wnClearNoShadow(WnWork* p);
void wnUpdateSimpleShadowRender(WnWork* p);
f32 wnSin(f32 x);
void wnInitAudio(WnWork* p);
void wnFreeAudio(WnWork* p);
void wnStopSFX(WnWork* p);
void wnPlaySFXAtEmitter(WnWork* p, s32 a, s32 b);
void wnUpdateAudioEmitter(WnWork* p);
struct HSD_GObj* WeaponGObj_GetOwner(struct HSD_GObj* gobj);
s32 wnCountByOwner(s32 kind, struct HSD_GObj* owner);
struct HSD_GObj* wnGetOldestByOwner(s32 kind, struct HSD_GObj* owner);
s32 WeaponGObj_CanOwnerHit(struct HSD_GObj* g);
s32 WeaponGObj_CanTeamHit(struct HSD_GObj* g);
s32 WeaponGObj_IsHitlag(struct HSD_GObj* g);
s32 WeaponGObj_IsHitlagVictim(struct HSD_GObj* g);
s32 WeaponGObj_GetKind(struct HSD_GObj* gobj);
s32 wnIsInView(WnWork* p, struct HSD_CObj* cobj);
void wnGuidedOnTargetRemoved(void* key);
void wnGuidedOnRankTargetRemoved(void* key);
s32 wnGuidedFindSplinePath(s32 a, s32 b, s32* out, f32 fa, f32 fb);
void wnSpitSmall_RequestBrokenEffect(WnWork* p, struct Vec3* v);
void wnSpitLarge_Create(WnWork* p);
void wnSpitLarge_CopyAttr(WnWork* p);
void wnSpitLarge_ReloadParam(WnWork* p);
void wnSpitLarge_Enter(WnWork* p);
void wnSpitLargeFly_Anim(WnWork* p);
void wnSpitLargeFly_Phys(WnWork* p);
void wnSpitLargeFly_Coll(WnWork* p);
void wnSpitLargeFly_PostColl(WnWork* p);
void wnSpitLarge_Free(WnWork* p);
void wnSpitLarge_RequestBrokenEffect(WnWork* p, struct Vec3* v);
s32 wnSpitLarge_Hit(WnWork* p, HitDealt* hit);
void wnSpitLarge_Expire(WnWork* p);
void wnSpitAbility_Create(WnWork* p);
void wnSpitAbility_CopyAttr(WnWork* p);
void wnSpitAbility_ReloadParam(WnWork* p);
void wnSpitAbility_Enter(WnWork* p);
void fn_wnSpitAbilityFly_Anim(WnWork* p);
void fn_wnSpitAbilityFly_Phys(WnWork* p);
void fn_wnSpitAbilityFly_Coll(WnWork* p);
void fn_wnSpitAbilityFly_PostColl(WnWork* p);
s32 wnSpitAbility_Hit(WnWork* p, HitDealt* hit);
void wnFireBulletGround_Enter(WnWork* p);
s32 wnFireBullet_OnDamage(WnWork* p, HitDamage* hit);
void wnFireBullet_Expire(WnWork* p);
void wnFire_NewAttackSerial(WnWork* p);
void wnFire_OnOwnerRecover(struct HSD_GObj* gobj);
void fn_wnFire_Resume(WnWork* p);
void wnFire_OnOwnerDamage(struct HSD_GObj* g);
void wnFireDamage_Enter(WnWork* p);
void wnBomb_Create(WnWork* p);
void wnBomb_CopyAttr(WnWork* p);
void wnBomb_ReloadParam(WnWork* p);
void wnBombBlast_Think(WnWork* p);
void wnBombHold_Enter(WnWork* p);
void wnBombHold_Anim(WnWork* p);
void wnBombHold_Phys(WnWork* p);
void wnBombHold_Coll(WnWork* p);
void wnBombHold_PostColl(WnWork* p);
void wnBomb_Throw(struct HSD_GObj* g, struct Vec3* a, struct Vec3* b);
void wnBombFall_Anim(WnWork* p);
void wnBombFall_Phys(WnWork* p);
void wnBombFall_Coll(WnWork* p);
void wnBombFall_PostColl(WnWork* p);
void wnBombGround_Enter(WnWork* p);
void wnBombGround_Anim(WnWork* p);
void wnBombGround_Phys(WnWork* p);
void wnBombGround_Coll(WnWork* p);
void wnBombGround_PostColl(WnWork* p);
void wnBomb_BlastEffectThink(struct HSD_GObj* gobj);
void wnBomb_BlastEffectCallback(struct EfObj* g);
void wnBombBlast_Enter(WnWork* o);
void wnBombBlast_Anim(WnWork* p);
void wnBombBlast_Phys(WnWork* p);
void wnBombBlast_Coll(WnWork* p);
void wnBombBlast_PostColl(WnWork* p);
void wnBomb_Free(WnWork* p);
s32 wnBomb_Hit(WnWork* p, HitDealt* hit);
void wnBomb_UpdateAirflow(WnWork* p);
void wnBomb_CreateAirflow(WnWork* p);
s32 wnBomb_IsBlast(struct HSD_GObj* g);
void wnPlasmaShot_Create(WnWork* p);
void wnPlasmaShot_CopyAttr(WnWork* p);
void wnPlasmaShot_ReloadParam(WnWork* p);
void wnPlasmaShot_Enter(WnWork* p);
void wnPlasmaShotFly_Anim(WnWork* p);
void wnPlasmaShotFly_Phys(WnWork* p);
void wnPlasmaShotFly_Coll(WnWork* p);
void wnPlasmaShotFly_PostColl(WnWork* p);
void wnPlasmaShotVanish_Enter(WnWork* p);
void wnPlasmaShotVanish_Anim(WnWork* p);
void wnPlasmaShotVanish_Phys(WnWork* p);
void wnPlasmaShotVanish_Coll(WnWork* p);
void wnPlasmaShotVanish_PostColl(WnWork* p);
void wnPlasmaShot_Free(WnWork* p);
void fn_wnPlasmaShot_RequestBrokenEffect(WnWork* p, struct Vec3* v);
s32 wnPlasmaShot_Hit(WnWork* p, HitDealt* hit);
void wnPlasmaShot_Expire(WnWork* p);
void wnPlasmaShot3_Create(WnWork* p);
void wnPlasmaShot3_CopyAttr(WnWork* p);
void wnPlasmaShot3_ReloadParam(WnWork* p);
void wnPlasmaShot3_Enter(WnWork* p);
void wnPlasmaShot3Fly_Anim(WnWork* p);
void wnPlasmaShot3Fly_Phys(WnWork* p);
void wnPlasmaShot3Fly_Coll(WnWork* p);
void wnPlasmaShot3Fly_PostColl(WnWork* p);
void wnPlasmaShot3_Free(WnWork* p);
void fn_wnPlasmaShot3_RequestBrokenEffect(WnWork* p, struct Vec3* v);
s32 wnPlasmaShot3_Hit(WnWork* p, HitDealt* hit);
void wnPlasmaShot3_Expire(WnWork* p);
void wnPlasmaShot4_Create(WnWork* p);
void wnPlasmaShot4_CopyAttr(WnWork* p);
void wnPlasmaShot4_ReloadParam(WnWork* p);
void wnPlasmaShot4_Enter(WnWork* p);
void wnPlasmaShot4Fly_Anim(WnWork* p);
void wnPlasmaShot4Fly_Phys(WnWork* p);
void wnPlasmaShot4Fly_Coll(WnWork* p);
void wnPlasmaShot4Fly_PostColl(WnWork* p);
void wnPlasmaShot4_OnTrigger(WnWork* p);
void wnPlasmaShot4_Expire(WnWork* p);
void wnPlasmaShot4Vanish_Anim(WnWork* p);
void wnPlasmaShot4Vanish_Phys(WnWork* p);
void wnPlasmaShot4Vanish_Coll(WnWork* p);
void wnPlasmaShot4Vanish_PostColl(WnWork* p);
void wnPlasmaShot4_Free(WnWork* p);
void fn_wnPlasmaShot4_RequestBrokenEffect(WnWork* p, struct Vec3* v);
s32 wnPlasmaShot4_Hit(WnWork* p, HitDealt* hit);
void wnPlasmaShot4_InitChain(WnWork* p);
void wnPlasmaShot4_UpdateChain(WnWork* p);
void wnPlasmaShot5_Create(WnWork* p);
void wnPlasmaShot5_CopyAttr(WnWork* p);
void wnPlasmaShot5_ReloadParam(WnWork* p);
void wnPlasmaShot5_Enter(WnWork* p);
void wnPlasmaShot5Fly_Anim(WnWork* p);
void wnPlasmaShot5Fly_Phys(WnWork* p);
void wnPlasmaShot5Fly_Coll(WnWork* p);
void wnPlasmaShot5Fly_PostColl(WnWork* p);
void wnPlasmaShot5_Expire(WnWork* p);
void wnPlasmaShot5Vanish_Anim(WnWork* p);
void wnPlasmaShot5Vanish_Phys(WnWork* p);
void wnPlasmaShot5Vanish_Coll(WnWork* p);
void wnPlasmaShot5Vanish_PostColl(WnWork* p);
void wnPlasmaShot5_Free(WnWork* p);
void fn_wnPlasmaShot5_RequestBrokenEffect(WnWork* p, struct Vec3* v);
s32 wnPlasmaShot5_Hit(WnWork* p, HitDealt* hit);
void wnNeedle_CopyAttr(WnWork* p);
void wnNeedle_ReloadParam(WnWork* p);
void wnNeedle_NewAttackSerial(WnWork* p);
void wnNeedle_OnOwnerRecover(struct HSD_GObj* g);
void wnNeedle_StartAttack(struct HSD_GObj* g);
void wnNeedle_OnOwnerDamage(struct HSD_GObj* g);
void wnNeedle_Create(WnWork* p);
void wnNeedleWait_Enter(WnWork* p);
void wnNeedleWait_Anim(WnWork* p);
void wnNeedleWait_Phys(WnWork* p);
void wnNeedleWait_Coll(WnWork* p);
void wnNeedleWait_PostColl(WnWork* p);
void wnNeedleAttack_Enter(WnWork* p);
void wnNeedleAttack_Anim(WnWork* p);
void wnNeedleAttack_Phys(WnWork* p);
void wnNeedleAttack_Coll(WnWork* p);
void wnNeedleAttack_PostColl(WnWork* p);
void wnNeedleDamage_Enter(WnWork* p);
void fn_wnNeedleDamage_Anim(WnWork* p);
void fn_wnNeedleDamage_Phys(WnWork* p);
void fn_wnNeedleDamage_Coll(WnWork* p);
void wnNeedleDamage_PostColl(WnWork* p);
void wnNeedle_Free(WnWork* p);
void wnIce_OnOwnerRecover(struct HSD_GObj* gobj);
void fn_wnIce_StartAttack(struct HSD_GObj* gobj);
void wnIce_OnOwnerDamage(struct HSD_GObj* g);
void wnIceWait_Enter(WnWork* p);
void wnIceWait_Anim(struct WnWork* p);
void wnIceWait_Phys(struct WnWork* p);
void wnIceWait_Coll(struct WnWork* p);
void wnIceWait_PostColl(struct WnWork* p);
void wnIceAttack_Enter(WnWork* p);
void wnIceAttack_Anim(struct WnWork* p);
void wnIceAttack_Phys(struct WnWork* p);
void wnIceAttack_Coll(struct WnWork* p);
void wnIceAttack_PostColl(struct WnWork* p);
void wnIceDamage_Enter(WnWork* p);
void fn_wnIceDamage_Anim(struct WnWork* p);
void fn_wnIceDamage_Phys(struct WnWork* p);
void fn_wnIceDamage_Coll(struct WnWork* p);
void wnIceDamage_PostColl(struct WnWork* p);
void wnCracker_CopyAttr(WnWork* p);
void wnCracker_ReloadParam(WnWork* p);
void wnCracker_Enter(WnWork* p);
void wnCrackerFly_Anim(WnWork* p);
void wnCrackerFly_Phys(WnWork* p);
void wnCrackerFly_Coll(WnWork* p);
void wnCrackerFly_PostColl(WnWork* p);
void wnCrackerBurst_Enter(WnWork* p);
void wnCrackerBurst_Anim(WnWork* p);
void wnCrackerBurst_Phys(WnWork* p);
void wnCrackerBurst_Coll(WnWork* p);
void wnCrackerBurst_PostColl(WnWork* p);
s32 wnCracker_Hit(WnWork* p, HitDealt* hit);
void wnTimeBomb_Create(WnWork* p);
void wnTimeBomb_CopyAttr(WnWork* p);
void wnTimeBomb_ReloadParam(WnWork* p);
void wnTimeBombBlast_Think(WnWork* p);
void wnTimeBombHold_Enter(WnWork* p);
void wnTimeBombHold_Anim(WnWork* p);
void wnTimeBombHold_Phys(WnWork* p);
void wnTimeBombHold_Coll(WnWork* p);
void wnTimeBombHold_PostColl(WnWork* p);
void wnTimeBomb_Throw(struct HSD_GObj* g, struct Vec3* v);
void wnTimeBombFall_Anim(WnWork* p);
void wnTimeBombFall_Phys(WnWork* p);
void wnTimeBombFall_Coll(WnWork* p);
void wnTimeBombFall_PostColl(WnWork* p);
void wnTimeBombGround_Enter(WnWork* w);
void wnTimeBombGround_Anim(WnWork* p);
void wnTimeBombGround_Phys(WnWork* p);
void wnTimeBombGround_Coll(WnWork* p);
void wnTimeBombGround_PostColl(WnWork* p);
void wnTimeBombGround_Trigger(WnWork* p);
void wnTimeBombBlast_Enter(WnWork* p);
void wnTimeBombBlast_Anim(WnWork* p);
void wnTimeBombBlast_Phys(WnWork* p);
void wnTimeBombBlast_Coll(WnWork* p);
void wnTimeBombBlast_PostColl(WnWork* p);
void wnTimeBombVanish_Anim(WnWork* p);
void wnTimeBombVanish_Phys(WnWork* p);
void wnTimeBombVanish_Coll(WnWork* p);
void wnTimeBombVanish_PostColl(WnWork* p);
void wnTimeBomb_Free(WnWork* p);
s32 wnTimeBomb_OnDamage(WnWork* p);
s32 wnTimeBomb_Hit(WnWork* p, HitDealt* hit);
void wnTimeBomb_UpdateAirflow(WnWork* p);
void wnTimeBomb_CreateAirflow(WnWork* p);
void wnTimeBomb_Detach(WnWork* p);
void wnTimeBomb_UpdateFuse(WnWork* p);
BOOL wnTimeBomb_IsBlastAttached(struct HSD_GObj* g);
void wnTimeBomb_LimitActive(void);
void wnGordo_Create(WnWork* p);
void wnGordo_CopyAttr(WnWork* p);
void wnGordo_ReloadParam(WnWork* p);
void wnGordoHold_Enter(WnWork* p);
void wnGordoHold_Anim(WnWork* p);
void wnGordoHold_Phys(WnWork* p);
void wnGordoHold_Coll(WnWork* p);
void wnGordoHold_PostColl(WnWork* p);
void wnGordo_Throw(struct HSD_GObj* g, struct Vec3* a, struct Vec3* b);
void wnGordoFall_Anim(WnWork* p);
void wnGordoFall_Phys(WnWork* p);
void wnGordoFall_Coll(WnWork* p);
void wnGordoFall_PostColl(WnWork* p);
void wnGordoGround_Enter(WnWork* p);
void wnGordoGround_Anim(WnWork* p);
void wnGordoGround_Phys(WnWork* p);
void wnGordoGround_Coll(WnWork* p);
void wnGordoGround_PostColl(WnWork* p);
void wnGordo_Expire(WnWork* p);
void wnGordoVanish_Anim(WnWork* p);
void wnGordoVanish_Phys(WnWork* p);
void wnGordoVanish_Coll(WnWork* p);
void wnGordoVanish_PostColl(WnWork* p);
void wnGordo_Free(WnWork* p);
s32 wnGordo_Hit(WnWork* p, HitDealt* hit);
s32 wnGordo_BounceOrStop(WnWork* p);
s32 wnGordo_Bounce(WnWork* p);
s32 wnGordo_TickBlink(WnWork* p, s32 reset, s32 max);
void wnGordo_EnforceMaxActive(void);
void wnGordo_GetProbeOffset(WnWork* p, struct Vec3* v, f32* out);

struct HitAtkRec* WeaponGObj_GetAtkRec(struct HSD_GObj* g); /* &WnWork.atk_rec */

struct WnWork;
void wnRunFrameCommands(struct WnWork* d);
void wnSetAttackId(struct WnWork* p, s32 id);
void wnUpdateShadowSizeAndVis(struct WnWork* p);

void plCreateMachine(s32 i, s32 flag);
void wnFireBullet_Create(WnWork* p);
void wnFireBullet_CopyAttr(WnWork* p);
void wnFireBullet_ReloadParam(WnWork* p);
void wnFireBulletFall_Enter(WnWork* p);
void wnFireBulletFall_Anim(WnWork* p);
void wnFireBulletFall_Phys(WnWork* p);
void wnFireBulletFall_Coll(WnWork* p);
void wnFireBulletFall_PostColl(WnWork* p);
void wnFireBulletGround_Anim(WnWork* p);
void wnFireBulletGround_Phys(WnWork* p);
void wnFireBulletGround_Coll(WnWork* p);
void wnFireBulletGround_PostColl(WnWork* p);
s32 wnFireBullet_Hit(WnWork* p, HitDealt* hit);
void wnFireBulletVanish_Anim(WnWork* p);
void wnFireBulletVanish_Phys(WnWork* p);
void wnFireBulletVanish_Coll(WnWork* p);
void wnFireBulletVanish_PostColl(WnWork* p);
void wnFire_CopyAttr(WnWork* p);
void wnFire_ReloadParam(WnWork* p);
void wnFire_Enter(WnWork* p);
void fn_wnFireBurn_Anim(WnWork* p);
void fn_wnFireBurn_Phys(WnWork* p);
void fn_wnFireBurn_Coll(WnWork* p);
void fn_wnFireBurn_PostColl(WnWork* p);
void wnFire_Expire(WnWork* p);
void wnFireVanish_Anim(WnWork* p);
void wnFireVanish_Phys(WnWork* p);
void wnFireVanish_Coll(WnWork* p);
void wnFireVanish_PostColl(WnWork* p);
void fn_wnFireDamage_Anim(WnWork* p);
void fn_wnFireDamage_Phys(WnWork* p);
void fn_wnFireDamage_Coll(WnWork* p);
void wnFireDamage_PostColl(WnWork* p);

#ifdef __cplusplus
}
#endif

#endif
