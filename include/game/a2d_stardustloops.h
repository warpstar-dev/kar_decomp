#ifndef _GAME_A2D_STARDUSTLOOPS_H_
#define _GAME_A2D_STARDUSTLOOPS_H_

/* Stardust's loops over its particles: their three member pointers are written
 * where these are parsed, in this order. */
#include "game/a2d_stardust.h"

template <class I, class F>
inline F ForEach(I b, I e, F f)
{
    for (; b != e; ++b)
        f(*b);
    return f;
}
inline void Stardust::Draw() { ForEach(particles.begin(), particles.end(), kar::mem_fun_ref(&Particle::draw)); }
inline void Stardust::Update()
{
    ForEach(particles.begin(), particles.end(), kar::mem_fun_ref(&Particle::update));
    particles.remove_if(kar::mem_fun_ref(&Particle::isDead));
}

#endif
