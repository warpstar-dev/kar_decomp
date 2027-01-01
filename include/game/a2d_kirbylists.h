#ifndef _GAME_A2D_KIRBYLISTS_H_
#define _GAME_A2D_KIRBYLISTS_H_

/* The route, the weapon lists and the Kirby manager; see game/a2d_gamelists.h. */

#include "game/a2d_kirbymgr.h"
#include "game/a2d_routelists.h"
#include "game/a2d_weaponlists.h"

inline KirbyMgr* GetKirbyMgr() { return dynamic_cast<KirbyMgr*>(Singleton<KirbyMgr>::instance); }

#endif
