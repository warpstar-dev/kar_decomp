#ifndef GAME_A2D_MATH_H
#define GAME_A2D_MATH_H

/*
 * Unit-conversion powers of the a2d engine code: a tuning value authored in km/h, m/s/s, s or
 * frames is converted by one call per dimension, the argument being the unit's size in base units (1000 for km,
 * 3600 for an hour, 1/60 for a frame) and the function the exponent:
 *   UnitPow<0>  1.0f    UnitPow<N>  x * UnitPow<N - 1>(x)    UnitPow<-N>  UnitPow<-N + 1>(x) / x
 * (the instances 0, 1, 3, -1 and -2 of the DOL are these products with the lower powers expanded). A C++ template: the original's
 * body was visible to every user, whose copies of the instances the linker dropped; here game/a2d_kirbyoperate.cpp has it, whose instances
 * -1 and -2 are the linked ones, and the two units that own 0, 1 and 3 spell theirs as specialisations.
 * game/a2d_unit.h holds the products for the units the tuning labels name.
 */

#include "types.h"


#endif

/* outside the guard: a unit whose first include is in its C part gets it with the next one */
#ifndef GAME_A2D_MATH_UNITPOW
#define GAME_A2D_MATH_UNITPOW
template <int N>
struct UnitPower {
    static inline f32 of(f32 x) { return N > 0 ? x * UnitPower<(N > 0 ? N - 1 : 0)>::of(x) : UnitPower<(N < 0 ? N + 1 : 0)>::of(x) / x; }
};
template <>
struct UnitPower<0> {
    static inline f32 of(f32 x) { return 1.0f; }
};
template <int N> f32 UnitPow(f32 x);    /* returns UnitPower<N>::of(x) */
/* Hermite blend of the points p0 and p1 with the tangents m0 and m1; game/tu_802F18D8.cpp has the body and the one instance (Vec) */
template <class T> T HermiteVec(const T& p0, const T& m0, const T& p1, const T& m1, f32 t);
#endif
