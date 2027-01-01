#ifndef DOLPHIN_MTXTYPES_H
#define DOLPHIN_MTXTYPES_H

/*
 * Dolphin SDK vector / matrix types (MTX library layout).
 *
 * Note: the SDK's own name for the 3-float vector is `Vec`; this codebase
 * uses `Vec3` (and many units still define a local `Vec`/`Quat`, which are
 * the same layouts under other names).
 */

#include "types.h"

typedef struct Vec2 {
    /* 0x0 */ f32 x, y;
} Vec2;

typedef struct Vec3 {
    /* 0x0 */ f32 x;
    /* 0x4 */ f32 y;
    /* 0x8 */ f32 z;
} Vec3; /* size 0xC */
typedef Vec3* VecPtr; /* one declarator per typedef: pycparser re-emits a multi-declarator struct typedef with its body twice */

typedef struct Quaternion {
    /* 0x0 */ f32 x, y, z, w;
} Quaternion; /* size 0x10 */

typedef f32 Mtx[3][4];      /* 3x4 affine matrix, row-major */
typedef f32 Mtx44[4][4];    /* 4x4 projection matrix */
typedef f32 (*MtxPtr)[4];
typedef f32 (*Mtx44Ptr)[4];

#endif
