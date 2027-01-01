#ifndef _GAME_A2D_EFFECTOR_COPY_H_
#define _GAME_A2D_EFFECTOR_COPY_H_

/*
 * The inline copy ctors of game/a2d_effector.h's classes (game/a2d_effector_inl.h includes them with the inline
 * dtors). A unit whose own classes' dtors are out of line (std::list<SmokeMgr::Smoke>::insert) includes
 * only this header: with the inline dtors visible the copy ctor's cleanup expands them.
 * Every level stores its own vtable(s); an ObjCollect<T> base is default-constructed (linked anew), not copied.
 */

#include "game/a2d_effector.h"

extern "C++" {
inline KirbyEffector::Effector::Effector(const Effector& o) {
    armed = o.armed; hits[0] = o.hits[0]; hits[1] = o.hits[1]; hits[2] = o.hits[2]; hits[3] = o.hits[3]; hitCount = o.hitCount;
}

inline Sphere::Sphere(const Sphere& o) : center(o.center), radius(o.radius) {}
inline Cylinder::Cylinder(const Cylinder& o) : start(o.start), end(o.end), startRadius(o.startRadius), endRadius(o.endRadius) {}

inline EffectorBurn::EffectorBurn(const EffectorBurn& o)
    : KirbyEffector::Effector(o), Cylinder(o)
{
    knockSpeed.v = o.knockSpeed.v;
    knockStun = o.knockStun; recoverInvincibleTime = o.recoverInvincibleTime; owner = o.owner; hit = o.hit;
}

inline EffectorExplode::EffectorExplode(const EffectorExplode& o)
    : KirbyEffector::Effector(o), Sphere(o),
      knockSpeed(o.knockSpeed),
      knockAngle(o.knockAngle), owner(o.owner), knockStun(o.knockStun), hitSpinYaw(o.hitSpinYaw), hitSpinPitch(o.hitSpinPitch) {}

inline EffectorSpin::EffectorSpin(const EffectorSpin& o)
    : KirbyEffector::Effector(o), Sphere(o),
      knockStun(o.knockStun),
      hitSpin(o.hitSpin), owner(o.owner) { knockSpeed.v = o.knockSpeed.v; }  /* copied as a float (lfs/stfs) */

}

#endif
