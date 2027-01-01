#ifndef _GAME_KAR_VEC_H_
#define _GAME_KAR_VEC_H_

/*
 * C++ value view of the SDK Vec (x, y, z) used by the a2d / course geometry code
 * (0x80290000-0x80330000: EnemyMgr_DistToLine, SectorEM_Init, CpuControl::UpdateState, ...): passed and
 * returned by value through the PSVEC wrappers. The default ctor zeroes (__ct__3VecFv) and the copy ctor is member-wise. Include AFTER "types.h" and
 * `#pragma cplusplus on`, in units that do not also see the SDK's C `Vec` typedef.
 * Same layout as the SDK type, so `extern "C"` PSVEC* prototypes over `Vec*` link as usual.
 * normalize() is the Route file's (__ct__11ResultRouteFRC3Vec / __ct__11ResultRouteFff), declared only.
 * (36 per-file copies of this struct folded in; the copy ctor's member-init and
 * assignment-body spellings compile identically; unary minus, UpdateJointAnim__9KirbyMikeFv.) Vec derives from the SDK struct (Vec3 here, dolphin/mtxtypes.h). The Kirby state code copies one KirbyWork
 * vector both ways: into a Vec (the copy ctor below, lfs/stfs) and into the SDK struct that EffectHandle_Set's
 * inline wrappers take by value, a slice of the base: the trivial copy (lwz/stw; IsFinished__11KirbyFreezeFv, Update__14KirbyWhirlpoolFUc8F32Valuebf, the
 * KirbyElec ctor). Only a derived class gives both, and the SDK prototypes (PSVEC*, Vec3*) take a Vec* as is.
 */
#include "dolphin/mtxtypes.h"
struct Vec : Vec3 {
    Vec() { x = y = z = 0.0f; }
    Vec(f32 ax, f32 ay, f32 az) { x = ax; y = ay; z = az; }
    Vec(const Vec& o) { x = o.x; y = o.y; z = o.z; }
    /* the same copy and assignment from the SDK struct */
    Vec(const Vec3& o) { x = o.x; y = o.y; z = o.z; }
    Vec& operator=(const Vec3& o) { x = o.x; y = o.y; z = o.z; return *this; }
    explicit Vec(f32 v) { x = y = z = v; }
    Vec operator-() const { return Vec(-x, -y, -z); }
    /* PSVECNormalize in place (the Route file normalizes temporaries: `(s0.b - s0.a).normalize()`, __ct__11ResultRouteFff);
     * a unit that calls it defines it inline (this header has no PSVEC prototypes) */
    Vec& normalize();
};

#endif
