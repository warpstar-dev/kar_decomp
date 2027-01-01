#ifndef GAME_LBCAMERA_H
#define GAME_LBCAMERA_H

/*
 * lbcamera.c (src/game/lbcamera.c, 0x80066D44-0x80068A30): camera viewport presets,
 * aspect updates, frustum build/visibility tests and the viewport/scissor lerp.
 * The cobj arguments are HSD_CObj*.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"

/* One clip plane: n . p = d (lbcamera_GetFrustum builds four of them). */
typedef struct LbPlane {
    /* 0x0 */ Vec3 n;
    /* 0xC */ f32 d;
} LbPlane;

/* View frustum built by lbcamera_GetFrustum from a CObj: the four side planes, the four corner
 * rays relative to the eye, and the eye position. Tested by lbcamera_IsBoxVisible (AABB). */
typedef struct LbFrustum {
    /* 0x00 */ LbPlane planes[4];
    /* 0x40 */ Vec3 rel[4];
    /* 0x70 */ Vec3 eye;
} LbFrustum; /* size 0x7C */

/* Viewport + scissor lerp toward a target over `count` frames (lbcamera_StartViewportLerp sets it up,
 * lbcamera_UpdateViewportLerp steps it). The scissor f32[4]s are {left, right, top, bottom}. */
typedef struct LbCamLerp {
    /* 0x00 */ struct HSD_CObj* cobj;
    /* 0x04 */ s32 count;
    /* 0x08 */ HSD_RectF32 vp_dst;
    /* 0x18 */ f32 sc_dst[4];
    /* 0x28 */ HSD_RectF32 vp;
    /* 0x38 */ f32 sc[4];
} LbCamLerp;

f32 lbcamera_CalcViewportAspect(struct HSD_CObj* cobj);
void lbcamera_UpdateViewportAspect(struct HSD_CObj* cobj);
struct HSD_CObj* lbcamera_LoadDescUpdateAspect(void* desc);
void lbcamera_SetFullScreenView(struct HSD_CObj* cobj);
void lbcamera_SetHudFullScreenView(struct HSD_CObj* cobj);
void lbcamera_SetHalfScreenView(struct HSD_CObj* cobj, s32 idx);
void lbcamera_SetHudHalfScreenView(struct HSD_CObj* cobj, s32 idx);
void lbcamera_SetQuarterScreenView(struct HSD_CObj* cobj, s32 idx);
void lbcamera_SetHudQuarterScreenView(struct HSD_CObj* cobj, s32 idx);
void lbcamera_SetRadarQuarterScreenView(struct HSD_CObj* cobj, s32 idx);
void lbcamera_SetMapRaceView(struct HSD_CObj* cobj);
void lbcamera_SetMapCityView(struct HSD_CObj* cobj);
void lbcamera_SetMapHalfScreenView(struct HSD_CObj* cobj);
s32 lbcamera_ProjectWorldToScreenChecked(struct HSD_CObj* cobj, Vec3* pos, Vec3* out, s32 check);
s32 lbcamera_IsSphereVisible(struct HSD_CObj* cobj, Vec3* pos, f32 r0, f32 r1);
void lbcamera_GetFrustum(struct HSD_CObj* cobj, LbFrustum* f);
f32 lbcamera_ClassifyBoxByPlane(LbPlane* p, Vec3* min, Vec3* max);
s32 lbcamera_IntersectRayBox(Vec3* org, Vec3* dir, Vec3* min, Vec3* max);
s32 lbcamera_SegmentCrossesFrustumPlanes(Vec3* p0, Vec3* p1, LbPlane* planes);
s32 lbcamera_IsBoxVisible(LbFrustum* f, Vec3* min, Vec3* max);
struct HSD_CObj;
void lbcamera_SetPVParam(struct HSD_CObj* a);
struct HSD_RectS16;
struct HSD_Scissor;
void PlyView_GetFullscreenViewport(struct HSD_RectS16* out);
void PlyView_GetFullscreenScissor(struct HSD_Scissor* out);
void PlyView_GetHalfScissor(s32 i, struct HSD_Scissor* out);
void PlyView_GetQuarterScissor(s32 i, struct HSD_Scissor* out);
void lbcamera_StartViewportLerp(LbCamLerp* c, struct HSD_CObj* cobj, struct HSD_RectS16* vp, struct HSD_Scissor* sc, s32 count);
s32 lbcamera_UpdateViewportLerp(LbCamLerp* c);

#endif
