#ifndef _GAME_CLOBJECT_H_
#define _GAME_CLOBJECT_H_

/*
 * clobject (0x8018C0EC-0x8018DB84; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"

struct HSD_JObj;

struct HitObject;
struct HitInit;
struct HSD_GObj;
/* owner -> HitObject.owner, kind -> HitObject.kind (0 rider, 2 machine, 3 enemy, 4 item, 5 weapon, 6 yaku); nslots /
 * nsegs pick the hit-slot and segment pools; sweep != 0 allocates the HitSweep. */
struct HitObject* clobject_AllocHandle(struct HSD_GObj* owner, s32 kind, s32 nslots, s32 nsegs, s32 sweep);
/* scale is the third argument (f1 either way; rider.c's load order needs it before ground_or_air / v). */
void clobject_ResetHandle(struct HitObject* o, Vec3* pos, f32 scale, s32 ground_or_air, Vec3* v);
void clobject_RefreshSegmentsAndSlots(struct HitObject* o);
void clobject_UpdateHitSlot(struct HitObject* o, s32 i, struct HSD_JObj* jobj, struct HitInit* desc);
void HurtData_UpdateIntangibility(struct HitObject* p, s32 intangible_timer);
void HurtData_UpdateInvincibility(struct HitObject* p, s32 invincible_timer);
void HurtData_TickTimers(struct HitObject* p);
/* clear the hit amounts / record the hit taken (HitObject.damage) */
void clobject_ClearDamage(struct HitObject* o);
void HitColl_ActOnCollision(struct HitObject* o);

/* 0x8018DBA0 / 0x8018DC88, just past the proven clobject range (their tables clobject_DamageEffectTable / the callers' sound tables sit
 * right after clobject's strings): the damage callbacks' effect and hit sound.  Every caller passes the amount (f1). */
struct HitResult;
struct HitCapsule;
void clobject_RequestDamageEffect(struct HSD_GObj* owner, s32 group, s32 damaged, struct HitResult* seg, struct HitCapsule* src, f32 amount);
void clobject_RequestDamageSFX(s32 track, s32 emitter, s32 damaged, struct HitCapsule* src, s32 (*hit_sfx)[3], s32* guard_sfx, f32 amount);

void Rider_InitPools(void);

/* clobject_RequestDamageSFX's sound tables, shared by riders and machines */
extern s32 rdHitMySfxTable[][3];
extern s32 rdMHitMySfxTable[];

#endif
