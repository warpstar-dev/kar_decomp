#ifndef _GAME_KAR_VECOPS_H_
#define _GAME_KAR_VECOPS_H_

/* Sum and scaling of vectors by value, through the PSVEC wrappers (game/kar_vec.h). */

#include "game/kar_vec.h"
#include "dolphin/mtx.h"

inline Vec operator+(Vec a, const Vec& b)
{
    PSVECAdd(&a, &b, &a);
    return a;
}

#endif
