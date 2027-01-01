#ifndef GAME_EMPASS_H
#define GAME_EMPASS_H

/* empass.c ("empass.c" asserts; proven text 0x802070B8..0x8020B490): the enemy behaviour helpers the
 * kinds share.
 * Prototypes, address order. */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/emwork.h"

#ifdef __cplusplus
extern "C" {
#endif

f32 EnemyPath_DistToParam(EmWork* p, f32 f);
void EnemyPath_Attach(EmWork* p, s32 a1);
s32 EnemyPath_PickNextSpline(EmWork* anim);  /* the next spline at a segment end: returns the EmPass.next_num candidates */
f32 emSin(f32 x);
void EnemyPath_ChooseDir(EmWork* p);
void EnemyPath_StartMove(EmWork* p);
void EnemyPath_UpdateSpeed(EmWork* anim);
s32 fn_Enemy_IsSpawnDone(EmWork* p);  /* every caller passes the EmWork; the body is `return 1` */
s32 EnemyPath_AirMove(EmWork* p);
s32 EnemyPath_CheckLand(EmWork* p);
void EnemyPath_FollowUpdate(EmWork* p, s32 mode);
void EnemyPath_Advance(EmWork* p, Vec3* local_pos, Vec3* out, f32 speed); /* local_pos: the path-local position (as EmPass.local_pos) */
void EnemyPath_PlaceAtSide(EmWork* p);
void EnemyPath_AttachOnLand(EmWork* p);
void Enemy_UpdateWanderSpeed(EmWork* obj, f32 lo, f32 hi, f32 frames);
void Enemy_StopWander(EmWork* p);
void Enemy_RecordPassHistory(EmWork* p);
void Enemy_ClearPassHistory(EmWork* p);
f32 EnemyPath_GetHistPitch(EmWork* p, s32 n);
void EnemyPath_EnablePitch(EmWork* p);
void EnemyPath_DisablePitch(EmWork* p);
void EnemyPath_InitPos(EmWork* p);
s32 fn_EnemyPath_MoveToReturnPoint(EmWork* p);

s32 EnemyPath_CheckLandBounce(EmWork* p);

struct EmWork;
void EnemyPath_CalcUp(struct EmWork* p, Vec3* a, Vec3* b, Vec3* c);
s32 EnemyPath_IsNearGoal(struct EmWork* p, Vec3* v);

#ifdef __cplusplus
}
#endif

#endif
