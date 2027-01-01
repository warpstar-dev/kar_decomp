#ifndef _SYSDOLPHIN_BASELIB_MTX_H_
#define _SYSDOLPHIN_BASELIB_MTX_H_

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/objalloctypes.h"

#ifdef __cplusplus
extern "C" {
#endif
/* sysdolphin/baselib/mtx.c (lib/sysdolphin/baselib/mtx.c): prototypes (refs/melee mtx.h) */
void HSD_MtxInverse(Mtx src, Mtx dest);
BOOL HSD_MtxInverseConcat(Mtx inv, Mtx src, Mtx dest);
void HSD_MtxGetRotation(Mtx m, Quaternion* vec);
void HSD_MtxGetRotationMtx(Mtx src, Mtx dst, char primary, char secondary); /* rebuilds dst's axes from src's primary / secondary ones */
void HSD_MtxGetTranslate(Mtx mat, Vec3* vec);
void HSD_MtxGetScale(Mtx m, Vec3* scale);
void HSD_MkRotationMtx(Mtx m, Quaternion* rot); /* the Euler angles in x, y, z, as HSD_MtxSRT's and HSD_JObjGetRotation's (refs/melee: Vec3*, cast by its callers) */
void HSD_MtxSRT(Mtx m, Vec3* vec1, Quaternion* vec2, Vec3* vec3, Vec3* vec4);
void HSD_MtxSRTQuat(Mtx m, Vec3* scale, Quaternion* rotate, Vec3* translate, Vec3* scl);
void HSD_MtxScaledAdd(Mtx arg0, Mtx arg1, Mtx dst, f32 scale);
Vec3* HSD_VecAlloc(void);
void HSD_VecFree(Vec3* vec);
extern Mtx HSD_IdentityMtx; /* util.c */

void* HSD_MtxAlloc(void);
void HSD_MtxFree(void* mtx);
HSD_ObjAllocData* HSD_VecGetAllocData(void);
void HSD_VecInitAllocData(void);
HSD_ObjAllocData* HSD_MtxGetAllocData(void);
void HSD_MtxInitAllocData(void);
void HSD_VecGetOrthogonal(Vec3* v, Vec3* out);
f32 mtx_cos(f32 x);
f32 mtx_sin(f32 x);
#ifdef __cplusplus
}
#endif

#endif
