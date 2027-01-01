#ifndef _GAME_A2D_POSTDRAWLIST_H_
#define _GAME_A2D_POSTDRAWLIST_H_

/* The first PostDrawEffect of the list: the classes' records stand where this header is included
 * (see game/a2d_effectlists.h). */
#include "game/a2d_postdraw.h"

extern "C++" {
inline PostDrawEffect* FirstPostDrawEffect() { return dynamic_cast<PostDrawEffect*>(ObjCollect<PostDrawEffect>::head); }
}

#endif
