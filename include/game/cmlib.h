#ifndef GAME_CMLIB_H
#define GAME_CMLIB_H

/*
 * camera library helpers (cmlib.c and its neighbours, 0x800B5AF0..0x800BBC0C), in the callers' form.
 * cmlib.c is the DOL file string at .sdata 0x805D6000 (r13 refs from camSetInactiveCObj .. cmCalcApproachVel); it starts
 * after camera.c (0x800B00D8-0x800B7E90), whose prototypes are in game/camera.h.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"

struct CmCam;
struct CmMainData;
struct CmRegion;
struct CmAnimDesc;
struct HSD_JObj;

#ifdef __cplusplus
extern "C" {
#endif

void camSetListenerPos(struct CmMainData* cam, Vec3* v);
f32 cmVec_Normalize(Vec3* in, Vec3* out);
void camResetFlash(struct CmCam* o);
s32 camCreateAnimCamera(s32 player, struct HSD_JObj* jobj, struct CmAnimDesc* desc, s32 count, s32 restore_len);
s32 camIsActive(s32 i);
struct HSD_CObj* camGetCObj(s32 i);
struct CmCam* camGetRiderCam(s32 player);
void cmVec_Direction(Vec3* a, Vec3* b, Vec3* out);
f32 cmVec_Distance(Vec3* a, Vec3* b);
s32 camGetNumberByPlayer(s32 i);
/* camera node setters (cmlib.c 0x800B8DBC..0x800B90A0), fed by Rider_UpdateCamFromMachine / Rider_UpdateCamFromRider */
void CmCam_SetPlayer(struct CmCam* p, s16 player);
void CmCam_SetFront(struct CmCam* p, Vec3* v);
void CmCam_SetUp(struct CmCam* p, Vec3* v);
void CmCam_SetPos(struct CmCam* p, Vec3* v);
void CmCam_SetBasePos(struct CmCam* p, Vec3* v);
void CmCam_SetPosDelta(struct CmCam* p, Vec3* v);
void CmCam_AddMoveDelta(struct CmCam* p, Vec3* v);
void CmCam_SetDashAccel(struct CmCam* p, Vec3* v);
void CmCam_SetChargeBoost(struct CmCam* p, Vec3* v);
void CmCam_SetMachineRoll(struct CmCam* p, f32 v);
void CmCam_SetCharge(struct CmCam* p, f32 charge);
void CmCam_SetGrounded(struct CmCam* p, s32 grounded);
void CmCam_SetJumping(struct CmCam* p, s32 jumping);
void CmCam_SetAirborne(struct CmCam* p, s32 airborne);
void CmCam_SetLanding(struct CmCam* p, s32 landing);
void CmCam_SetJumpCamZone(struct CmCam* p, s32 jump_cam_zone);
void CmCam_SetSecondJumpCamZone(struct CmCam* c, s32 second_jump_cam_zone);
void CmCam_SetOnRail(struct CmCam* c, s32 on_rail);
void CmCam_SetRail(struct CmCam* c, s32 rail_id, f32 rail_t);
void CmCam_SetOnRough(struct CmCam* c, s32 on_rough);
void CmCam_SetInGondola(struct CmCam* c, s32 in_gondola);
void CmCam_SetGondolaExit(struct CmCam* c, s32 gondola_exit);
void CmCam_SetCannonCamZone(struct CmCam* c, s32 cannon_cam_zone);
void CmCam_SetInCannon(struct CmCam* c, s32 in_cannon);
void CmCam_SetOnFoot(struct CmCam* c, s32 on_foot);
void CmCam_SetFalling(struct CmCam* c, s32 falling);
void CmCam_SetFallDeath(struct CmCam* c, s32 fall_death);
void CmCam_SetAdhered(struct CmCam* c, s32 adhered);
void CmCam_SetNoRoll(struct CmCam* c, s32 v);
void CmCam_SetBumpOffset(struct CmCam* c, Vec3* v);
void CmCam_SetUpdated(struct CmCam* c, s32 v);
void CmCam_SetCharging(struct CmCam* c, s32 charging);
void CmCam_SetCopyKind(struct CmCam* c, s32 copy_kind);
void CmCam_SetWheelSteer(struct CmCam* c, f32 wheel_steer);
struct HSD_AnimJoint;
void CmCam_SetCannonAnim(struct CmCam* c, struct HSD_AnimJoint* cannon_anim);
struct HSD_CObj;
f32 camCalcProjectedSize(struct HSD_CObj* cobj, Vec3* pos, f32 dist);
s32 camGetCObjPlayer(struct HSD_CObj* o);

struct Vec3;
s32 camGetGoalEye(s32 i, struct Vec3* out);
s32 camGetGoalInterest(s32 i, struct Vec3* out);
s32 camGetGoalUp(s32 i, struct Vec3* out);

void cmVec_CrossNormalize(Vec3* a, Vec3* b, Vec3* out);
void camSwitchToObjective(s32 i);
void camSwitchToReplay(s32 i, s32 fixed_player, s32 player, s16 shot_mask);
void camTryClearBlendByNumber(s32 i);
void camClearBlendByNumber(s32 i);

struct CmCam* CmCam_Alloc(void);
void CmCam_Free(struct CmCam* c);
s32 camGetKindEye(s32 i, Vec3* out);
s32 camGetKindInterest(s32 i, Vec3* out);
s32 camGetKindUp(s32 i, Vec3* out);
s32 camGetKindFov(s32 i, f32* out);
s32 camGetAspect(s32 i, f32* out);

#ifdef __cplusplus
}
#endif

s32 camFindFreeNumber(void);
void camCreateReplayInView(s32 i, s32 a, s32 b, s32 e);
void camStartIntroAnim(s32 i, s32 n, s32 e, Vec3* t, Vec3* b, Vec3* a);
void camCreatePlayerView(s32 i, s32 player, s32 v);
s32 camIsSubjective(s32 i);
s32 camIsObjective(s32 i);
void camStartFrameBlendByNumber(s32 i, s32 v);
void camSetFullScreenView(s32 i);
void camSetHalfScreenView(s32 i, s32 viewport_index);
void camSetQuarterScreenView(s32 i, s32 viewport_index);
void camStartPauseAll(void);
void camEndPauseAll(void);
void camSetRenderCamera(s32 i, s32 render_camera);

s32 camGetCameraMax(void);
void camSetInactiveCObj(s32 number, struct HSD_CObj* v);
s32 camGetFirstUsed(void);
s32 camGetViewDir(s32 i, Vec3* out);
s32 camGetEye(s32 i, Vec3* out);
void camSetDisabled(s32 i, s32 disabled);
struct HSD_CObj* camGetNodeCObj(struct CmCam* p);
f32 cmCalcApproachVel(f32 d, f32 vel, f32 mspd, f32 accel);
s32 camApplyFlashAll(s32 a, s32 b);
void camResetFlashAll(void);
void camResetFlash(struct CmCam* o);

struct HSD_CObj;
f32 camCalcFocalLength(struct HSD_CObj* cobj);
f32 camCalcProjectedHeight(struct HSD_CObj* cobj, Vec3* pos, Vec3* v, Vec3* eye, f32 dist, f32 scale);

s32 camGetFollowedPlayer(s32 i);
struct LbQuakeListener* cmGetQuakeListener(s32 i);
s32 camUpdateViewportLerp(s32 i);

s32 camApplyFlash(struct CmCam* c, s32 a, s32 b);

struct CmCameraParam;
struct CmMainData;
struct Vec3;
void camSwitchToFixed(s32 i, struct CmCameraParam* p);
s32 camGetPosition(s32 i, struct Vec3* out);
s32 camGetPrevPosition(s32 i, struct Vec3* out);
s32 camGetDirection(s32 i, struct Vec3* out);
s32 camGetUp(s32 i, struct Vec3* out);
struct HSD_RectS16;
struct HSD_Scissor;
s32 camStartViewportLerp(s32 i, struct HSD_RectS16* vp, struct HSD_Scissor* sc, s32 count);
s32 camStartViewportRestore(s32 i, s32 a);
f32 cmGetQuakeEfScaleS(void);
f32 cmGetQuakeEfScaleM(void);
f32 cmGetQuakeEfScaleL(void);
f32 cmGetQuakeEfScaleLoop(void);
f32 cmGetAspectMult(struct CmMainData* o);
void fn_800BC3DC(void);
void cmLoadCommon(void);

struct HSD_CObj;
s32 camGetFromControllerIndex(s32 id);
s32 camGetPlayerByNumber(s32 i); /* callers' form (cmlib.c defines it void, but it leaves camGetPlayer's player number in r3 and dbcamera.c passes that on; s16 adds an extsh) */
void camSwitchToReplayRegion(s32 i, s32 fixed_player, struct CmRegion* region); /* dbcamera.c passes the db camera edit block */
void fn_camDestroyAnimCamera(s32 i);
void camStartFallDeathAnim(s32 i, struct Vec3* t, struct Vec3* b, struct Vec3* a);
s32 camIsReplay(s32 i);
s32 camCObjIsPaused(struct HSD_CObj* o);
s32 camCObjIsReplay(struct HSD_CObj* o);
s32 camCObjIsAnimRestoring(struct HSD_CObj* o);
s32 camCObjGetSplitCount(struct HSD_CObj* o);

struct HSD_Spline;
s32 camGetCoursePointAhead(s32 id, Vec3* dv, struct HSD_Spline** outSpl, f32* outT, f32 t, f32 d);

#endif
