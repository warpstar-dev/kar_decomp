#ifndef GAME_PLCLEARCHECKER_H
#define GAME_PLCLEARCHECKER_H

/*
 * Prototypes of the plclearchecker functions.
 */

#include "types.h"

struct PlBlk24;

struct HSD_GObj;

struct HSD_GObj* plGetMachineGObj(s32); /* 0x8022D230 */

/* player table accessors (0x8000979C.., 0x8022C568..), as the callers declare them; the player state is a byte view of
 * PlayerData.state (game/plwork.h). */
#ifdef __cplusplus
extern "C" {
#endif
struct Vec3;
struct PlState;
struct CoursePos;
struct PlState* plclearchecker_GetPlayerState(s32 i); /* game/plwork.h PlState */
struct PlState* plGetState(s32 i); /* the same record (plClearAttackRecords / plRecordAttack / Machine_StoreAttacker ...) */
s32 plGetPKind(s32 i);
s8 gmGetPlyViewNum(void);
s32 plIsViewOn(s32 i);
void plGetPosition(s32 i, struct Vec3* out);
void plGetCoursePos(s32 i, struct CoursePos* out); /* the player's course position (game/grcoursespline.h) */
f32 plGetHp(s32 i);
f32 plGetHpMax(s32 i);

f32 plGetCharge(s32 i);
s32 plIsFallDeath(s32 i);
s32 plIsChargeMax(s32 i);
s32 plGetAllUpCollected(s32 i);

s32 plGetRumble(s32 i);
void plStartRunAmok(s32 i, s32 a);
void plEndRunAmok(s32 i);
s32 plGetOwnLod(s32 i);
s32 plGetOtherLod(s32 i);

void plStoreHp(int i, f32 v);
void plSetHpMax(int i, f32 hp_max);
void plStoreStats(int i, struct PlBlk24* in);

#ifdef __cplusplus
}
#endif

void plCreateBoardingPlayer(int i);
void plCreateReadyPlayer(int i);
void plCreateResultPlayer(s32 i, s32 x);
void plCreateTitlePlayer(void);
void plCreateSelectMachine(s32 i);
void plSetScale(s32 i, f32 f);
void plSetControllerIndex(int i, s32 controller_index);
void plSetPKind(int i, s32 kind);
void plSetRiderKind(int i, s32 rider_kind);
void plSetTeam(int i, int team);
void plSetOwnLod(int i, s32 own_lod);
void plSetOtherLod(int i, s32 other_lod);
void plSetStartAnim(int i, s8 start_anim);
void plSetHp(s32 i, f32 f);
void plSetStartFrame(int i, s32 start_frame);
s32 plIsShowKeylever(s32 i);
void plSetRumble(int i, s32 rumble);
void plStartRace(void);
s32 plIsWrongWay(s32 i);
void plApplyStatBonus(s32 i);
struct PlBlk24;
void plGetAllStats(s32 i, struct PlBlk24* out);
void plGetStatBonus(s32 i, struct PlBlk24* out);
void plSetStatBonus(s32 i, struct PlBlk24* in);
void plRequestQuakeEffect(s32 i, s32 a);
void plInitAllPlayers(void);
s32 plIsAdhered(s32 i);
s32 plCheckIsWalking(s32 i);
s32 plGetPointStrikeScore(s32 i);
void plSetIsBoss(s32 i);
s32 plGetRiderKONum(s32 i);
void fn_plAddHitIcon(s32 idx, s32 b);
void plSetCpuLevel(int i, s32 cpu_level);
s32 plGetCpuLevel(s32 i);
void plInitCpuWork(int i);
void plEndAnim(s32 i);
void plStartFinishEffect(s32 i);

void plSetAllUpCollected(s32 i, s32 all_up_collected);
void plSetAirGliderDist(s32 i, f32 air_glider_dist);
void plSetPointStrikeScore(s32 i, s32 point_strike_score);
void fn_plSetHighJumpScore(s32 i, s32 v);

f32 plGetMachineScale(s32 i);
u8 plGetColor(s32 i);
u8 plGetControllerIndex(s32 i);
s32 plGetRiderKind(s32 i);
u8 plGetTeam(s32 i);
void plStoreMachinePointer(s32 i, struct HSD_GObj* machine_gobj);
f32 plGetBoundsDist(s32 i);
void plStartAccelBonus(s32 i);
s32 plIsRiderMarkerVisible(s32 i);
void plEnterLegendaryAssembly(s32 i, s32 kind);
void plExitLegendaryAssembly(s32 i);
s32 plGetMaxCannonNum(s32 player);

void plSetColor(int i, s32 color);
s32 plGetIsBike(s32 i);
void plSetIsBike(int i, s32 is_bike);
s32 plGetMachineKind(s32 i);
void plSetMachineKind(int i, s32 machine_kind);
void plUpdateHydraCollection(s32 i, s32 v);
s32 plGetHydraCollection(s32 i);
void plUpdateDragoonCollection(s32 i, s32 v);
s32 plGetDragoonCollection(s32 i);
u32 plIsRunAmok(s32 i);
void plSetRiderKONum(s32 i, s32 rider_ko_num);
void plResetGameStats(s32 i, u8* slots); /* plInitAllPlayers passes its slot table too (unused here) */

struct Vec3;
s32 plIsMachineInCannon(s32 i);
void plGetMoveDelta(s32 i, struct Vec3* v);
void plLoadCommon(void);
void plStartBreakShake(s32 i);

s32 plGetFromControllerIndex(s32 i);
s32 plGetVcKind(s32 i);
s32 plGetStartAnim(s32 i);
s32 plGetStartFrame(s32 i);
void fn_plCreateHitRiderIcon(s32 a, s32 b, s32 c);

void plSetRebirthReq(s32 i, u8 rebirth_req);

#ifdef __cplusplus
extern "C" {
#endif
s32 plGetRebirthReq(s32 i);
void plSetHydraBits(s32 i, s32 hydra_bits);
int plGetHydraBits(s32 i);
void plSetDragoonBits(s32 i, s32 dragoon_bits);
s32 plGetDragoonBits(s32 i);
#ifdef __cplusplus
}
#endif

#endif
