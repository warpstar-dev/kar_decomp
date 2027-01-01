#ifndef GAME_LBVECTOR_H
#define GAME_LBVECTOR_H

/*
 * lbvector.c (src/game/lbvector.c, 0x80062CA4-0x80064E88): the game's Vec3 kit.
 * Prototypes are the unit's own definitions (return types included: callers that drop the
 * result compile to the same call). Names come from the reference decomp (refs/kar_wj).
 */

#include "types.h"
#include "dolphin/mtxtypes.h"

struct HSD_CObj;

#ifdef __cplusplus
extern "C" {
#endif

/* dst = src / |src|; a component at +-1 snaps to that axis. A zero vector returns 0 and leaves dst alone; else returns the length. */
f32 lbvector_NormalizeWithAxisFallback(Vec3* src, Vec3* dst);
/* out = normalize(a x b) */
Vec3* lbvector_CrossNormalize(Vec3* a, Vec3* b, Vec3* out);
/* angle between two unit vectors / between two arbitrary vectors (radians) */
f32 lbvector_AngleBetweenUnit(Vec3* a, Vec3* b);
f32 lbvector_AngleBetween(Vec3* a, Vec3* b);
/* spherical blend of two directions, a copy of a (t <= 0) or b (t >= 1) outside 0..1 (kar_wj slerp_or_copy) */
void lbvector_Slerp(Vec3* a, Vec3* b, f32 t, Vec3* out);
/* rotate v in place about a unit axis */
Vec3* lbvector_RotateAboutAxis(Vec3* v, Vec3* axis, f32 angle);
void lbvector_RotateAboutAxisAndScale(Vec3* v, Vec3* axis, f32 angle, f32 len);
/* result = a + (b - a) * f */
Vec3* lbvector_Lerp(Vec3* a, Vec3* b, Vec3* result, f32 f);
/* out = p minus its component along the plane normal n; returns the removed distance */
f32 lbvector_ProjectOntoPlane(Vec3* n, Vec3* p, Vec3* out);
void lbvector_GetNonParallel(Vec3* v, Vec3* out);
/* (forms from the definitions in lbvector.c / lbvector_LerpFloatTableSample). */
f32 lbvector_LerpFloatTableSample(f32* table, f32 step, f32 x); /* 0x80062C4C */
Vec3* lbVector_Rotate(Vec3* v, s32 axis, f32 angle); /* 0x80063F8C: axis 1/2/4 = x/y/z */
s32 lbvector_ClampLength(Vec3* v, f32 max); /* 0x800640B8 */
Vec3* lbvector_ProjectWorldToScreen(struct HSD_CObj* cobj, Vec3* pos3d, Vec3* screenCoords, s32 d); /* 0x800644AC: NULL when behind the eye */

/* more functions of this file */
void lbvector_SlerpUnclamped(Vec3* a, Vec3* b, f32 t, Vec3* out);
f32 lbvector_sin(f32 x);
f32 lbvector_cos(f32 x);
f32 lbvector_ClosestPointOnLine(Vec3* a, Vec3* b, Vec3* c, Vec3* d);

struct Vec3;
void lbvector_SlerpAboutAxis(struct Vec3* a, struct Vec3* b, struct Vec3* axis, struct Vec3* out, f32 t);
f32 lbvector_ProjectOntoPlaneAtPoint(struct Vec3* p0, struct Vec3* n, struct Vec3* p, struct Vec3* out);

Vec3* lbVector_ApplyEulerRotation(Vec3* v, Vec3* angles);
s32 lbvector_IntersectLinePlane(Vec3* a, Vec3* n, Vec3* b, Vec3* dir, f32* out);

struct Vec3* lbVector_EulerAnglesFromONB(struct Vec3* result_angles, struct Vec3* a, struct Vec3* b, struct Vec3* c);
f32 lbvector_SetLength(struct Vec3* v, f32 len);

/* Projection and viewport of a camera in GXProject's argument form (GXGetProjectionv's 7 floats and
 * GXGetViewportv's 6): lbvector_GetPVParam fills it from a CObj, lbvector_ProjectWorldToScreenPV reads it. */
typedef struct ProjParams {
    f32 projection[7];
    f32 viewport[6];
} ProjParams;
ProjParams* lbvector_GetPVParam(struct HSD_CObj* cobj, ProjParams* pvparam);
struct Vec3* lbvector_ProjectWorldToScreenPV(struct HSD_CObj* cobj, struct Vec3* pos3d, struct Vec3* screenCoords, s32 d, ProjParams* pv);

#ifdef __cplusplus
}
#endif

#endif
