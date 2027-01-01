#ifndef _GAME_A2D_RUMBLEMGR_H_
#define _GAME_A2D_RUMBLEMGR_H_

#include "game/a2d_rumble.h"

/* apart from the class: the records of the cast stand where this is parsed */
inline RumbleMgr* GetRumbleMgr() { return dynamic_cast<RumbleMgr*>(Singleton<RumbleMgr>::instance); }

#endif
