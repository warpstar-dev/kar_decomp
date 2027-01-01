#ifndef GAME_ITMAP_H
#define GAME_ITMAP_H

/*
 * itmap.c (0x80254384..0x80255FC4: its assert names String__itmap_c): the items' map collision helpers.
 * 
 */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/itwork.h"

#ifdef __cplusplus
extern "C" {
#endif

void CityItem_InitCollData(ItWork* p);
void CityItem_FreeCollData(ItWork* cam);
s32 Item_IsFaceIdInvalid(s32 id);
s32 Item_GetEnvContact(ItWork* p, Vec3* normal, Vec3* out);
s32 Item_RaycastDown(ItWork* p, Vec3* out, f32 t); /* EnvColl_Raycast's result along gravity_dir */
s32 Item_Raycast(Vec3* start, Vec3* d, Vec3* out, s32 n, f32 t);
s32 CityItem_FindGroundBelow(ItWork* obj, s32 flag, f32 s);
void Item_AlignToGround(ItWork* obj, f32 unused, f32 scale);
void itUpdateGravity(ItWork* p);
f32 itGetGravity(Vec3* a, Vec3* b);
s32 Item_IsSpawnRayOnMoveFace(ItWork* p); /* grIsMoveFace of spawn_ray */
void itSetGrounded(ItWork* p);
void itStopColl(ItWork* p);
void itSetBounceStraight(ItWork* p);
s32 ItemColl_BounceLand(ItWork* p);
s32 ItemColl_HandleLand(ItWork* it);
BOOL Item_IsOutOfBounds(ItWork* p);

void itBeginSameItemsEvent(void);
void itEndSameItemsEvent(void);

struct HSD_GObj;
s32 Item_UpdateEnvColl(struct HSD_GObj* gobj);

struct ItWork;
struct HitInit;
s32 Item_GetFakeItemHitInit(struct HSD_GObj* gobj, struct HitInit* out); /* the event item's hit: grEventFakeItems_FillHitInit(event_param, out), 1 when there is one */
struct HSD_CObj;
s32 Item_IsInView(struct ItWork* p, struct HSD_CObj* a);

#ifdef __cplusplus
}
#endif

#endif /* GAME_ITMAP_H */
