#ifndef _GAME_A2D_ROUTELISTS_H_
#define _GAME_A2D_ROUTELISTS_H_

/* The route and its sectors, as the enemy managers see them; see game/a2d_effectlists.h. */
#include "game/a2d_base.h"
#include "game/a2d_sector.h"
#include "game/a2d_routeem.h"

extern "C++" {
inline SectorEM* AsSectorEM(Sector* sector) { return dynamic_cast<SectorEM*>(sector); }
inline RouteEM* GetRouteEM() { return dynamic_cast<RouteEM*>(Singleton<Route>::instance); }
}

#endif
