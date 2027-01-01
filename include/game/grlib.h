#ifndef GAME_GRLIB_H
#define GAME_GRLIB_H

/* grlib.c ("grlib.c" asserts, .sdata String__grlib_c; text 0x800CECD4..0x800D59B8): the ground's lookups on GrGlobal
 * (game/grglobal.h): collision faces, the course splines, the range pairs, the start / enemy / item / ... positions,
 * rails, fog and the stage scale. Prototypes. */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/grcoursespline.h"

struct HSD_AnimJoint;

struct HSD_GObj;
struct HSD_JObj;
struct HSD_Spline;
struct GrRangeSpline;

f32 grGetCollisionFaceReflectFactor(s32 i);
f32 grGetCollisionFaceForcedReflectFactor(s32 i);
s32 grIsFaceCollidable(s32 i);
void grFindNearestCoursePosition(Vec3* a, CoursePos* b);
void grFindCoursePositionOnSpline(Vec3* pos, s32 i, CoursePos* out);
s32 grFindCoursePosition(Vec3* pos, CoursePos* out);
struct HSD_Spline* grGetConnectSpline(s32 i);
s32 grGetConnectSplineNum(void);
s32 grFindNearestRangePosition(Vec3* pos, s32* id, f32* t);
f32 grGetRangeSplineParam(Vec3* pos, s32 i);
s32 grGetConnectedRanges(s32 idx, s32 which, s32* outId, s32* outDir);
s32 grGetRangePairNum(void);
struct HSD_Spline* grGetLeftRangeSpline(s32 i);
struct HSD_Spline* grGetRightRangeSpline(s32 i);
struct GrRangeSpline* grGetRangeSpline(s32 i);
s32 grGetRangeGroup(s32 i);
s32 fn_800CF600(s32 i);
s32 fn_800CF66C(s32 i);
s32 grGetRangeCtNum(void);
f32 grGetRangeCtDistance(s32 a, s32 b);
s32 grFindRangeBetweenCts(s32 a, s32 b);
s32 grIsCtStepForward(s32 a, s32 b);
s32 grGetRangeRoute(s32 from, s32 to, s32* out);
s32 grSplitRangeAt(s32 id, f32 pos);
void grRemoveAddedRangeCts(void);
/* definer form (grlib.c) */
void grStartDefaultFogFade(void);
BOOL grHasRangeData(void);
f32 grGetForwardCourseDistance(s32 a, f32 pa, s32 b, f32 pb);
f32 grGetCourseDistance(s32 a, f32 x, s32 b, f32 y);
s32 grGetStartposNum(void);
void grGetStartpos(s32 num, Vec3* pos, Vec3* a, Vec3* b);
s32 grGetEnemyposNum(void);
void grGetEnemypos(s32 num, Vec3* pos, Vec3* a, Vec3* b);
s32 grGetGravityposNum(void);
void grGetGravitypos(s32 num, Vec3* pos, Vec3* a, Vec3* b);
s32 grGetAirflowposNum(void);
void grGetAirflowpos(s32 num, Vec3* pos, Vec3* a, Vec3* b);
s32 grGetConveyerposNum(void);
void grGetConveyerpos(s32 num, Vec3* pos, Vec3* a, Vec3* b);
s32 grGetItemposNum(void);
void grGetItempos(s32 num, Vec3* pos, Vec3* a, Vec3* b);
s32 grGetEventposNum(void);
void grGetEventpos(s32 num, Vec3* pos, Vec3* a, Vec3* b);
s32 grGetVehicleposNum(void);
void grGetVehiclepos(s32 num, Vec3* pos, Vec3* a, Vec3* b);
s32 grGetYakumonoposNum(void);
void grGetYakumonopos(s32 num, Vec3* pos, Vec3* a, Vec3* b);
s32 grGetItemAreaposNum(void);
void grGetItemAreapos(s32 num, Vec3* pos, Vec3* a, Vec3* b, Vec3* c);
s32 grGetVehicleAreaposNum(void);
void grGetVehicleAreapos(s32 num, Vec3* pos, Vec3* a, Vec3* b, Vec3* c);
s32 grIsFaceIdInvalid(s32 i);
void grGetFaceNormal(s32 i, Vec3* out);
s32 grIsMoveFace(s32 i);
s32 fn_grIsNoBounceFace(s32 i);
s32 fn_grIsWallLaunchFace(s32 i);
s32 fn_grIsAdhereFace(s32 i);
void grCallAdhereUpdateFunc(s32 i, s32 a);
BOOL grIsAirWallFace(s32 i);
s32 fn_grIsNoStuckFace(s32 i);
s32 grIsSkyGardenFace(s32 i);
s32 grIsKanseiFace(s32 i);
s32 grIsDoyoFace(s32 i);
s32 grIsNoSpeedLossFace(s32 i);
s32 EnvColl_RaycastAny(Vec3* a, Vec3* b, Vec3* c);
s32 EnvColl_Raycast(Vec3* a, Vec3* b, Vec3* c);
s32 EnvColl_RaycastWall(Vec3* a, Vec3* b, Vec3* c);
s32 fn_EnvColl_RaycastAnyTagged(Vec3* a, Vec3* b, Vec3* c);
s32 grCastSphereAll(Vec3* a, Vec3* b, Vec3* c, Vec3* d, f32 f);
s32 grCastSphereGround(Vec3* a, Vec3* b, Vec3* c, Vec3* d, f32 f);
s32 grGetCurrentCourseKind(void);
s32 fn_grIsAnimModelFogOn(void);
s32 grIsEffectFogOn(void);
void grEnableFog(void);
void grDisableFog(void);
struct HSD_Fog* grGetFog(void);   /* the fog GObj's HSD_Fog, NULL without one */
void grSetFogEndScale(f32 end_scale);
void grGetRoughNormal(s32 i, Vec3* out);
f32 grGetRoughScaleAir(s32 a);
f32 grGetRoughScaleGround(s32 a);
s32 grGetRoughGroundType(s32 a);
void fn_grGetRoughVertices(s32 a, struct Vec3* out); /* grrough_GetVertices (void, 3 args) passed through */
s32 grIsInvalidZone(s32 a);
s32 grIsDashZone(s32 i);
s32 grIsSuperJumpZone(s32 i);
s32 grIsJumpZone(s32 i);
void grGetDashZoneParam(s32 idx, Vec3* pos, f32* a, f32* b, s32* frame);
s32 grIsDashGateZone(s32 i);
s32 grIsDashRingZone(s32 i);
void grQueryDashZone(s32 idx, Vec3* pos, f32* a, f32* b, s32* frame);
s32 grIsCopyWheelZone(s32 i);
void grGetSuperJumpZoneParam(s32 idx, struct HSD_AnimJoint** a, s32* b, s32* c);
void grGetJumpZoneParam(s32 idx, struct HSD_AnimJoint** a, s32* b, s32* c);
BOOL grGetSpinZoneParam(s32 idx);
void grPlaySpinPanelFgm(s32 idx);
f32 fn_grGetDownforce(s32 idx, Vec3* pos, s32* out);
s32 fn_grGetCatchZoneYakuKind(s32 idx);
struct HSD_GObj* fn_grFindCatchYaku(s32 idx, struct HSD_GObj* user);
s32 grYakuStartRide(struct HSD_GObj* a, struct HSD_GObj* b);
void grGetYakuReferencePositionAndVectors(struct HSD_GObj* gobj, Vec3* b, Vec3* c, Vec3* d);
void grYakuReplaceUser(struct HSD_GObj* a, struct HSD_GObj* b, struct HSD_GObj* c);
void grGetCannonAnimJoint(struct HSD_GObj* yakuGObj, struct HSD_AnimJoint** b);
void fn_grTriggerFloorSwitch(struct HSD_GObj* gobj, s32 idx);
void fn_grTriggerSwitch(struct HSD_GObj* gobj, s32 idx);
BOOL grGetSwitchZoneYakuKind(s32 zoneId, s32* out);
BOOL grGetSwitchZoneState(s32 zoneId, s32* out);
f32 fn_grUpdateRecovery(s32 idx, s32 ply, f32 delta);
s32 grGetLighthouseHeal(Vec3* a, f32* b, f32 f);
void grTriggerAnimFloor(s32 i);
BOOL fn_grIsConveyorFace(s32 i);
BOOL grIsConveyorFaceChanged(s32 a, s32 b);
BOOL grIsSwingFloorFace(s32 i);
void grGetScaledJObjTranslation(struct HSD_JObj* jobj, Vec3* out);
f32 grGetStageScale(void);
struct LightList;
struct LightList** grGetKirbyLight(void); /* GrData14.kirby_light */
BOOL grIsRailCamOnCourse(s32 i);
void grGetRailThrustParam(s32 i, f32* a, f32* b, f32 param);
void grGetRailPoint(s32 i, f32 f, Vec3* pos, Vec3* v0, Vec3* v1);
void grGetRailMoveDelta(s32 i, Vec3* pos, f32 f);
f32 grGetRailLength(s32 i);
s32 grGetNextRail(s32 i);
void grGetNextRails(s32 i, s32* out);
s32 grGetPrevRail(s32 i);
void grGetPrevRails(s32 i, s32* out);
BOOL grIsInvalidRail(s32 i);
BOOL grGetRailDashParam(s32 i, f32* out, f32 param);
BOOL fn_grFindNextRailDash(s32 i, s32* id, f32* nt, s32* nid, f32 param);
s32 grGetRailGroundType(s32 i, f32 param);
f32 grGetRailTraction(s32 rail_id, f32 t);
f32 grGetRailFriction(s32 rail_id, f32 t);
f32 grGetRailReflect(s32 rail_id, f32 param);
s32 grGetRailDownLeapTarget(s32 rail_id, f32 param);
s32 grGetRailUpLeapTarget(s32 rail_id, f32 param);
s32 grGetRailGroup(s32 rail_id);
s32 grIsPointInZone(s32 idx, Vec3* p);
void grGetPartsTranslate(s32 idx, Vec3* out);
void grGetPartsAxisZ(s32 idx, Vec3* out);
void grGetPartsAxisY(s32 idx, Vec3* out);
void grGetPartsAxisX(s32 idx, Vec3* out);
struct CmRegion* grGetCamRegions(void);
s32 grGetCamRegionNum(void);
f32 grGetDistToBounds(Vec3* pos);
struct CoursePos;
void grGetRebirthPos(struct CoursePos* pos, s32 idx, Vec3* a, Vec3* b, Vec3* c);
void grGetLocalDeadZoneParam(s32 idx, Vec3* pos, Vec3* a, Vec3* b);
void grGetZoneTranslate(s32 i, Vec3* out);
s32 grGetMoveZoneNum(void);
u32 grGetMoveZoneIndex(s32 idx);
f32 grGetCourseLength(void);
s32 grGetEnemyZonePos(Vec3* pos, f32* scale);
f32 grGetAirGliderDistance(Vec3* pos);
void fn_grCreateAirGliderMarker(Vec3* pos);
s32 grGetFacePoint(s32 face, Vec3* pos);
s32 fn_grGetHighJumpScore(s32);
s32 grGetFogNum(void);
void grStartFogFade(s32 idx);
void grSetDragoonFog(void);
void grSetHydraFog(void);
s32 grIsInMixArea(Vec3* pos);
s32 grIsPointInUFO(Vec3* pos);
s32 grGetZoneNum(void);
u8* grGetLiftBits(void);
u8* grGetPlainsHoleBits(void);
u8* grGetDoyoLiftBits(void);
u8* grGetKanseiLiftBits(void);
u8* grGetCraterRailBits(void);
u8* grGetStationFireRailBits(void);
u8* grGetHeat2LiftBits(void);
u8* grGetHeat2RailBits(void);
u8* grGetValley2RailBits(void);
s32 grGetPointStrikePanelNum(void);
s32 grGetPointStrikePanelScore(s32 idx);
void grGetPointStrikePanelPos(s32 idx, Vec3* pos); /* the yaku's model root (grYakuPointPanel_GetPos / grYakuPointTarget_GetPos) */

f32 grGetStageMinimapScale(void);

f32 grGetAirDensity(void);
s32 grGetMaterialEffectColumn(s32 i);
s32 grGetMaterialSoundRow(s32 i);
s32 grGetMaterialBumpRow(s32 i);

s32 grIsRapidRiverRail(s32 id);

struct GrEventDataAllCity1;
void grLoadCityEventArchive(struct GrEventDataAllCity1** out);
s32 grIsCourseOneWay(void);
void grGetStageMinimapOffset(Vec3* out);
s32 grIsCourse(void);

f32 grGetGravity(Vec3* pos, Vec3* out);
s32 grGetCollisionFaceMaterialId(s32 i);

void grLoadCommon(void);
void grPreloadStageFiles(s32 kind);
f32 grGetCollisionFaceTraction(s32 i);
f32 grGetCollisionFaceFriction(s32 idx);

struct HSD_GObj;
void fn_grMoveProc(struct HSD_GObj* gobj);

#endif
