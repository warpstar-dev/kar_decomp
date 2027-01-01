#ifndef GAME_A2D_VEC3_H
#define GAME_A2D_VEC3_H

/* The value class Vec (game/kar_vec.h) with the SDK's vector functions, the in-place operators over them and the lerp. C++ only. */
#include "types.h"
#include "game/kar_vec.h"
#include "dolphin/mtx.h"

inline Vec3& operator+=(Vec3& a, const Vec3& b) { PSVECAdd(&a, &b, &a); return a; }
inline Vec3& operator-=(Vec3& a, const Vec3& b) { PSVECSubtract(&a, &b, &a); return a; }

extern "C" Vec Vec3_Lerp(const Vec3& a, const Vec3& b, f32 t);   /* a + (b - a) * t */

#endif
