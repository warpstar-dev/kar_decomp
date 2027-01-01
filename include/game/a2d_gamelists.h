#ifndef _GAME_A2D_GAMELISTS_H_
#define _GAME_A2D_GAMELISTS_H_

/* The game's object lists and managers. An inline with a dynamic_cast or a
 * member pointer writes its records where it is parsed, used or not: about 20 files have these records in this order at the head
 * of their data, then the windows' (game/a2d_menufolder.h), then the route's and the Kirbys' (game/a2d_kirbylists.h). */

/* the constant pool of every file with these records starts with 0.0f: a plain static of a header, unused and dropped by the linker.
 * Its role and name are not known. */
static f32 GetZero() { return 0.0f; }

#include "game/kar_vec.h"
#include "game/colldobjdesc.h"
#include "game/a2d_effectlists.h"
#include "game/a2d_nodefunc.h"
#include "game/a2d_base.h"
#include "game/a2d_stardust.h"

inline Course* GetCourse() { return dynamic_cast<Course*>(Singleton<Course>::instance); }

#include "game/a2d_stardustloops.h"
#include "game/a2d_itemlists.h"
#include "game/a2d_maplists.h"
#include "game/a2d_rumbleinfo.h"
inline RumbleInfo* GetRumbleInfo() { return dynamic_cast<RumbleInfo*>(Singleton<RumbleInfo>::instance); }

#endif
