#ifndef _SYSDOLPHIN_BASELIB_QUATLIB_H_
#define _SYSDOLPHIN_BASELIB_QUATLIB_H_

/* HSD quatlib.c (src/lib/quatlib.c; Melee src/sysdolphin/baselib/quatlib.h). */

#include "types.h"
#include "dolphin/mtxtypes.h"

#ifdef __cplusplus
extern "C" {
#endif

s32 EulerToQuat(Vec3* euler, Quaternion* q);
s32 QuatMul(Quaternion* p, Quaternion* q, Quaternion* out);
s32 QuatSetUp(Vec3* axis, Quaternion* q, f32 angle);
s32 QuatSlerp(Quaternion* p, Quaternion* q, Quaternion* out, f32 t);
f32 quatlib_cos(f32 x);
f32 quatlib_sin(f32 x);

#ifdef __cplusplus
}
#endif

#endif
