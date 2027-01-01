#ifndef _GAME_CAMERA_H_
#define _GAME_CAMERA_H_

/*
 * camera (0x800B00D8-0x800B7E90; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"

struct HSD_GObj;
struct CmMainData;
struct HSD_GObj;
struct CmMainData;
struct HSD_CObj;
struct CmCameraParam;
void camSetCObjParam(struct HSD_CObj* cobj, struct CmCameraParam* d);
void camRender(struct HSD_GObj* gobj, u32 pass);
void camLeaveSubjective(struct CmMainData* cam);
void camUpdateQueue(struct CmMainData* o, s32 force);
struct HSD_GObj* camCreate(s32 idx);
void camPauseThink(struct HSD_GObj* gobj);
void camPauseProc(struct HSD_GObj* gobj);
void camUpdateAllEyeHits(struct HSD_GObj* gobj);
void camCreateProcs(void);
void fn_800B5554(s32 i);
struct CmMainData* camAllocData(void);
struct HSD_RectF32;
void camGetViewport(struct CmMainData* cam, struct HSD_RectF32* vp);
f32 camGetSavedOffsetDist(struct CmMainData* p);
s32 camPushSituationKind(struct CmMainData* cam, u8 port, s32 mask);

/* from cmlib.h (the callers' form): these lie in the camera.c range. */
void camClearBlend(struct CmMainData* cam);
void camStartFrameBlend(struct CmMainData* cam, s32 steps);
s32 camSwitchKind(struct CmMainData* cam, s32 kind, void* arg);
void camCalcListenerPos(Vec3* a, void* unused, Vec3* out);
void camInit(void);

struct CmCamera;
f32 cmVec_Dot(Vec3* a, Vec3* b);
void cmVec_Sub(Vec3* a, Vec3* b, Vec3* out);
void camDestroy(s32 i);
void camPauseStart(struct CmCamera* cam);
void camPauseTurn(struct CmCamera* cam, struct CmCameraParam* c, f32 a, f32 b);
void camPauseRoll(struct CmCamera* cam, struct CmCameraParam* c, f32 a, f32 b);
struct CmCamera* camAllocCamera(void);

struct CmCam;
void camGetNodeBasis(struct CmCam* cam, Vec3* outB, Vec3* up, Vec3* outA);
s32 camUpdateBlend(struct CmMainData* o);
void camUpdateData(struct CmMainData* o);
void camUpdateMerge(struct CmMainData* o);
void camFreeCamera(struct CmCamera* cp);
void camAnimRender(struct HSD_GObj* gobj, u32 pass); /* camCreate's render callback */
void camFreeData(struct CmMainData* e);
void camStopBlend(struct CmMainData* cam);
void camApplyOffset(struct CmMainData* o);

s32 dbLanMenuCallback(s32 ev);
s32 dbSyncTestMenuCallback(s32 ev);
s32 camHasLeaveSubjectiveInput(s32 buttons);

/* the memory-card test menu's items (dbmemcardtest.c's dbMemCardTestMenuItems table, "< MemCard Test >") */
s32 dbMemCardTestGotoUtility(s32 ev);
s32 dbMemCardTestReqCheck(s32 ev);
s32 dbMemCardTestReqSave(s32 ev);
s32 dbMemCardTestReqLoad(s32 ev);
s32 dbMemCardTestReqCreate(s32 ev);
s32 dbMemCardTestReqDelete(s32 ev);
s32 dbMemCardTestReqFormat(s32 ev);
s32 dbMemCardTestRegionWrite(s32 ev);
s32 dbMemCardTestRegionInfo(s32 ev);
s32 dbMemCardTestLibTest(s32 ev);

#endif
