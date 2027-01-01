#ifndef _GAME_GRYAKUBREAKCOMMON_H_
#define _GAME_GRYAKUBREAKCOMMON_H_

/*
 * gryakubreakcommon (0x80104BE0-0x80105D80; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"

/* The damage falloff of a breakable yaku (its param's 3-float block): gryakubreakcommon_TestDamageFalloffThreshold breaks
 * it once the hit damage reaches hp, gryakubreakcommon_ApplyDamageFalloffToBreakGauge once the gauge runs out; the
 * excess e sets the hitter's break speed loss to speed_loss * (1 - e / var_speed_loss_range). */
typedef struct GrYakuDamageFalloff {
    /* 0x0 */ f32 hp;    /* the break threshold; gryakubreakhpcoll.c starts its hp gauge at it (hp[i] = hp, gauge = hp[i] / hp) */
    /* 0x4 */ f32 var_speed_loss_range;          /* the excess at which it is 0; <= 0: always 0 */
    /* 0x8 */ f32 speed_loss; /* the hitter's MpColl.break_speed_loss at zero excess */
} GrYakuDamageFalloff;

/* GrYakuBreakPowerUp.ring ("ringParam->rangeOut >= ringParam->rangeIn"): the radial ring's throw angle (degrees) and
 * radius range; gryakubreakcommon_SpawnDirectedItems reads it as the spread angle, speed (rangeIn..rangeOut) and size
 * (speed_min..speed_max) ranges and a cone angle. */
typedef struct GrYakuBreakRingParam {
    /* 0x00 */ f32 angle;   /* degrees (the throw angle of itlib_SpawnArcedThrowItem; the spread of gryakubreakcommon_SpawnDirectedItems) */
    /* 0x04 */ f32 rangeIn;
    /* 0x08 */ f32 rangeOut;
    /* 0x0C */ f32 speed_min;           /* gryakubreakcommon_SpawnDirectedItems: the items' throw speed range, times the hit's speed (itlib_SpawnThrowItem's speed) */
    /* 0x10 */ f32 speed_max;
    /* 0x14 */ f32 var_full_ring_tilt;  /* a hit tilted from the horizontal by this many degrees or more throws the items all round, not in the fan of `angle` */
} GrYakuBreakRingParam;

/* The power-ups a broken yaku throws out (gryakubreakcommon_SpawnItems: kind 0 = a radial ring, 1 = shot out). */
typedef struct GrYakuBreakPowerUp {
    /* 0x00 */ s32 anchor_joint;      /* the anchor joint (gryakulib_GetAnchorWorldTranslate), else the eventpos (grGetPartsTranslate) */
    /* 0x04 */ Vec3 offset; /* the offset from it */
    /* 0x10 */ s32 num;     /* the item count */
    /* 0x14 */ s32 gene_group;          /* the box generator group the item is drawn from (CityItemSpawn_GetRandomItemID's kind), as ItWork.gene_group */
    /* 0x18 */ s32 item_group;          /* the item group drawn (CityItemSpawn_GetRandomItemID's match, -1 = any) */
    /* 0x1C */ s32 event_item;     /* the event item (CityItem_GetEventItem), -1 = none */
    /* 0x20 */ s32 kind;    /* 0 ring, 1 shoot */
    /* 0x24 */ s32 respawn_timer; /* the items' respawn timer (Item_SetPickupWait, ItWork.respawn_timer) */
    /* 0x28 */ GrYakuBreakRingParam* ring;
    /* 0x2C */ s32 spawn_tag;           /* ItemSpawn.spawn_tag of the items */
} GrYakuBreakPowerUp;

struct MpColl;
s32 gryakubreakcommon_ResolveBreakCreditPlayer(struct MpColl* mcp); /* the player credited with the break: mcp->owner's port */

/* the coll_func helpers (mcp/coll/face/pos are the hook's own arguments; falloff = the param's 3-float block) */
struct MpColl;
struct GrColl;
s32 gryakubreakcommon_ApplyDamageFalloffToBreakGauge(void* falloff, struct MpColl* mcp, struct GrColl* coll, s32 face,
                                                         Vec3* pos, f32* hp);
s32 gryakubreakcommon_TestDamageFalloffThreshold(GrYakuDamageFalloff* falloff, struct MpColl* mcp, struct GrColl* coll, s32 face,
                                                     Vec3* pos);

f32 gryakubreakcommon_cos(f32 x);
struct GroundYaku;
void gryakubreakcommon_SpawnRingItems(struct GroundYaku* gyp, GrYakuBreakPowerUp* desc, s32 flag);
void gryakubreakcommon_SpawnDirectedItems(struct GroundYaku* gyp, GrYakuBreakPowerUp* shot, Vec3* dir, s32 flag);
f32 gryakubreakcommon_sin(f32 x);
struct GroundYaku;
void gryakubreakcommon_SpawnItems(struct GroundYaku* gyp, GrYakuBreakPowerUp* desc, Vec3* pos, s32 flag);

#endif
