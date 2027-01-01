#ifndef DOLPHIN_MTX_H
#define DOLPHIN_MTX_H

/*
 * Dolphin SDK MTX library, vector part (src/lib/vec.c): the prototypes game code calls
 * by their SDK names. Signatures are vec.c's own (SDK: `const Vec*`; this codebase's Vec is
 * Vec3). Inputs are const as in the SDK.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"

#ifdef __cplusplus
extern "C" {
#endif

/* vec.c */
void PSVECAdd(const Vec3* a, const Vec3* b, Vec3* c);
void PSVECSubtract(const Vec3* a, const Vec3* b, Vec3* a_b);
void PSVECScale(const Vec3* src, Vec3* dst, f32 mult);
void PSVECNormalize(const Vec3* vec1, Vec3* dst);
f32 PSVECDotProduct(const Vec3* vec1, const Vec3* vec2);
void PSVECCrossProduct(const Vec3* vec1, const Vec3* vec2, Vec3* dst);
f32 PSVECSquareMag(const Vec3* v);
f32 PSVECMag(const Vec3* v);
#define VECMag PSVECMag /* the SDK's release-build name (assert text "VECMag(&target_slope)", a2d_grindrail.cpp) */
void PSVECReflect(const Vec3* src, const Vec3* normal, Vec3* dst);
f32 PSVECSquareDistance(const Vec3* a, const Vec3* b);
f32 PSVECDistance(const Vec3* a, const Vec3* b);

/* mtx.c, mtxvec.c */
void PSMTXIdentity(Mtx m);
void PSMTXCopy(Mtx src, Mtx dst);
void PSMTXConcat(Mtx mA, Mtx mB, Mtx mAB);
void PSMTXTranspose(Mtx src, Mtx xPose);
u32 PSMTXInverse(Mtx src, Mtx inv);
u32 PSMTXInvXpose(const Mtx src, Mtx invX);
void PSMTXRotRad(Mtx m, char axis, f32 rad);
void PSMTXRotTrig(Mtx m, char axis, f32 sinA, f32 cosA);
void PSMTXRotAxisRad(Mtx m, const Vec3* axis, f32 rad);
void PSMTXTrans(Mtx m, f32 xT, f32 yT, f32 zT);
void PSMTXScale(Mtx m, f32 xS, f32 yS, f32 zS);
void PSMTXQuat(Mtx m, const Quaternion* q);
void PSMTXMultVec(Mtx m, const Vec3* src, Vec3* dst);
void PSMTXMultVecSR(Mtx m, const Vec3* src, Vec3* dst);
void C_MTXLookAt(Mtx m, const Vec3* camPos, const Vec3* camUp, const Vec3* target);
void C_MTXLightFrustum(Mtx m, f32 t, f32 b, f32 l, f32 r, f32 n, f32 scaleS, f32 scaleT, f32 transS, f32 transT);
void C_MTXLightPerspective(Mtx m, f32 fovY, f32 aspect, f32 scaleS, f32 scaleT, f32 transS, f32 transT);
void C_MTXLightOrtho(Mtx m, f32 t, f32 b, f32 l, f32 r, f32 scaleS, f32 scaleT, f32 transS, f32 transT);

/* mtx44.c */
void C_MTXFrustum(Mtx44 m, f32 t, f32 b, f32 l, f32 r, f32 n, f32 f);
void C_MTXPerspective(Mtx44 m, f32 fovY, f32 aspect, f32 n, f32 f);
void C_MTXOrtho(Mtx44 m, f32 t, f32 b, f32 l, f32 r, f32 n, f32 f);

#ifdef __cplusplus
}
#endif

#endif
