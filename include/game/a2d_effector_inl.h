#ifndef _GAME_A2D_EFFECTOR_INL_H_
#define _GAME_A2D_EFFECTOR_INL_H_

/*
 * The inline dtors (and, through game/a2d_effector_copy.h, the copy ctors) of game/a2d_effector.h's classes, for the C++ units that expand them (the
 * CollSphere owners' ctors, copy ctors and the stack-built objects of the Mgr push paths). Every level stores
 * its own vtable(s); the ObjCollect<T> level then unlinks through its +0x1C slot. Out-of-line copies of these exist
 * too (__dt__12EffectHandleFv, __dt__10CollSphereFv, __dt__12EffectorBurnFv, ...), so only the units that expand them
 * include this header. The ctors that store a unit's own pool words (Sphere, Cylinder, the effectors' ctors) stay in
 * those units.
 */

#include "game/a2d_effector.h"
#include "game/a2d_effector_copy.h"

extern "C++" {
inline EffectHandle::~EffectHandle() { EffectHandle_Stop(this, 0); }


inline EffectorBurn::~EffectorBurn() { }

inline EmberMgr::Ember::~Ember() {
}
}

#endif
