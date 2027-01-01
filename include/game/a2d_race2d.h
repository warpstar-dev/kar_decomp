#ifndef _GAME_A2D_RACE2D_H_
#define _GAME_A2D_RACE2D_H_

#include "types.h"

/*
 * T_802B4D10 (address name: the DOL keeps no RTTI of it): a member of Race2D (game/a2d_race2d.cpp) between the game mode and the
 * random seeds, without members of its own. Its ctor (game/fn_802B4D10.cpp) stores `this` in .sbss 0x805DDC00, the inline dtor
 * clears it; nothing reads the pointer.
 */
struct T_802B4D10 {
    T_802B4D10();
    ~T_802B4D10() { instance = 0; }

    static T_802B4D10* instance;

    u8 x0[4];
};

#endif
