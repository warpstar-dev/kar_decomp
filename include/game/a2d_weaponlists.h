#ifndef _GAME_A2D_WEAPONLISTS_H_
#define _GAME_A2D_WEAPONLISTS_H_

/* The first live object of the weapon lists; see game/a2d_effectlists.h. */
#include "game/a2d_base.h"
#include "game/a2d_effector.h"
#include "game/a2d_kurakko.h"
#include "game/a2d_kirbyfull.h"

extern "C++" {
inline GrenadeMgr::Grenade* FirstGrenade() { return dynamic_cast<GrenadeMgr::Grenade*>(ObjCollect<GrenadeMgr::Grenade>::head); }
inline KirbyHandle* FirstKirbyHandle() { return dynamic_cast<KirbyHandle*>(ObjCollect<KirbyHandle>::head); }
inline GrenadeMgr* GetGrenadeMgr() { return dynamic_cast<GrenadeMgr*>(Singleton<GrenadeMgr>::instance); }
inline MineMgr::Mine* FirstMine() { return dynamic_cast<MineMgr::Mine*>(ObjCollect<MineMgr::Mine>::head); }
inline EmberMgr::Ember* FirstEmber() { return dynamic_cast<EmberMgr::Ember*>(ObjCollect<EmberMgr::Ember>::head); }
inline SmokeMgr::Smoke* FirstSmoke() { return dynamic_cast<SmokeMgr::Smoke*>(ObjCollect<SmokeMgr::Smoke>::head); }
inline MissileMgr::Missile* FirstMissile() { return dynamic_cast<MissileMgr::Missile*>(ObjCollect<MissileMgr::Missile>::head); }
inline KurakkoMgr::Kurakko* FirstKurakko() { return dynamic_cast<KurakkoMgr::Kurakko*>(ObjCollect<KurakkoMgr::Kurakko>::head); }
}

#endif
