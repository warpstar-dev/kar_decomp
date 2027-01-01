#ifndef GAME_ENEMY_H
#define GAME_ENEMY_H

/* enemy.c (.sdata String__enemy_c asserts in enemy.c, text 0x801FB488..0x801FD118): enemy create / free, the
 * spawn-description seeding, the enemy GObj procs and the state change. Prototypes, address order. */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/emwork.h"

#ifdef __cplusplus
extern "C" {
#endif

void EnemyPath_Init(EmWork* p);
struct HSD_GObj* Enemy_Create(EmSpawnDesc* desc);  /* the enemy create (0x801FBB50) */
void EventActor_Destroy(struct HSD_GObj* g);  /* frees the enemy GObj (and its linked_enemy) */
void* Enemy_GetUserData(struct HSD_GObj* gobj);
void Enemy_SetAnimAndScript(EmWork* p, s32 id, f32 a, f32 b);
void Enemy_ClearDamageThink(struct HSD_GObj* gobj);
void Enemy_AnimThink(struct HSD_GObj* gobj);
void Enemy_ResolveColAnim(EmWork* p, u32 pass);
void Enemy_PhysicsThink(struct HSD_GObj* gobj);
void Enemy_EnvColl(struct HSD_GObj* gobj);
void Enemy_PostColl(struct HSD_GObj* gobj);
void Enemy_TriggerThink(struct HSD_GObj* gobj);
void fn_Enemy_AttackThink(struct HSD_GObj* gobj);
void Enemy_UpdateHitColl(struct HSD_GObj* gobj);
void Enemy_DmgApply(struct HSD_GObj* gobj);
void Enemy_CullThink(struct HSD_GObj* gobj);
void Enemy_UserDataDtor(EmWork* p);
void Enemy_CreateLinkedEnemy(EmWork* p);
void Enemy_ReleaseLinkedEnemy(EmWork* s);
BOOL Enemy_VecIsZero(Vec3* v);

void Enemy_GX(struct HSD_GObj* g, u32 pass);

void Enemy_CheckAndLoad(s32 id);

struct EmWork;
void Enemy_FlushCollMotion(struct EmWork* p);
void Enemy_SetAnim(struct EmWork* p, s32 id, f32 frame, f32 rate);

void Enemy_UpdateHitSlot(EmWork* p, s32 a, s32 b, struct HitInit* desc);

void Enemy_Setup(void);

void Enemy_RunFrameCommands(EmWork* p);
#ifdef __cplusplus
}
#endif

extern struct HSD_ObjAllocData enemy_kind_work_alloc_data;
/* the per-enemy parts / DObj list / TObj list pools (enemy.c), used by the model list setup and teardown */
extern struct HSD_ObjAllocData enemy_parts_alloc_data;
extern struct HSD_ObjAllocData enemy_dobj_list_alloc_data;
extern struct HSD_ObjAllocData enemy_tobj_list_alloc_data;

#endif
