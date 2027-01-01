#ifndef _GAME_GRYAKUEFFECT_H_
#define _GAME_GRYAKUEFFECT_H_

/*
 * gryakueffect (0x800F66E0-0x800F7044; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"

struct HSD_GObj;
struct Vec3;
/* the arguments of Rider_RequestAnimlistEffect (rider.h) in another order; pos, range and f are not read */
void gryakueffect_RequestAnimlistEffect(struct HSD_GObj* gobj, s32 id, s32 part, s32 flag, struct Vec3* pos, struct Vec3* range, s32 which, f32 f);

struct GroundYaku;
void grSyncIndexedAnchorJobjMatrix(struct GroundYaku* obj, s32 idx);

struct GroundYaku;
void grYakuFreeParts(struct GroundYaku* gyp);
void gryakueffect_ScaleOrientationMatrix(f32 m[3][4], f32 s);
/* the yaku creates pass a second argument (-1 or their index) that the body does not read */
struct HSD_GObj;
void grYakuLoadModel(struct HSD_GObj* gobj, s32 x);

/* gryakueffect_RequestByEntryMode (its own split, the request by GroundYakuEffectEntry.kind); the callers keep the u64 effect key
 * (lc.*.remove_effect_id / efLoopKey) for gryakueffect_IsEffectKeyActive / fn_gryakueffect_DestroyEffectByKey */
struct GroundYakuEffectEntry;
struct Vec3;
u64 gryakueffect_RequestByEntryMode(struct HSD_GObj* gobj, struct GroundYakuEffectEntry* desc, s32 part, struct Vec3* pos,
                                       struct Vec3* alt, struct Vec3* axis, s32 flag);
u64 gryakueffect_RequestOrientedModelEffect(struct HSD_GObj* gobj, struct GroundYakuEffectEntry* eff, s32 idx, struct Vec3* alt, struct Vec3* axis, s32 flag);
u64 gryakueffect_RequestOrientedWorldEffect(struct HSD_GObj* gobj, struct GroundYakuEffectEntry* eff, struct Vec3* in, struct Vec3* alt, struct Vec3* axis);
s32 gryakueffect_IsEffectKeyActive(u64 id);
void fn_gryakueffect_DestroyEffectByKey(u64 key);

void grSyncRootAnchorJobjMatrix(struct GroundYaku* d);
void grYakuAllocParts(struct GroundYaku* gyp);

#endif
