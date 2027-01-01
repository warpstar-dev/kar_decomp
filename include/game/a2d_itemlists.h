#ifndef _GAME_A2D_ITEMLISTS_H_
#define _GAME_A2D_ITEMLISTS_H_

/* The item manager and the first live item; see game/a2d_effectlists.h. */
#include "game/a2d_base.h"
#include "game/a2d_effector.h"

extern "C++" {
inline ItemMgr* GetItemMgr() { return dynamic_cast<ItemMgr*>(Singleton<ItemMgr>::instance); }
inline ItemMgr::Item* FirstItem() { return dynamic_cast<ItemMgr::Item*>(ObjCollect<ItemMgr::Item>::head); }
}

#endif
