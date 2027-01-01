#ifndef _GAME_A2D_EFFECTLISTS_H_
#define _GAME_A2D_EFFECTLISTS_H_

/*
 * The first live object of the effect lists (game/objcollect.h).
 * An inline with a dynamic_cast writes the class records where it is parsed, used or not: the records of these four
 * classes stand in this order at the head of about 30 files.
 */
#include "game/a2d_postdraw.h"
#include "game/a2d_wipeeffect.h"
#include "game/a2d_commicsign.h"
#include "game/a2d_kirbydisp.h"
#include "game/a2d_postdrawlist.h"

extern "C++" {
inline EffectLantern* FirstEffectLantern() { return dynamic_cast<EffectLantern*>(ObjCollect<EffectLantern>::head); }
inline CommicSign* FirstCommicSign() { return dynamic_cast<CommicSign*>(ObjCollect<CommicSign>::head); }
inline GameScript* FirstGameScript() { return dynamic_cast<GameScript*>(ObjCollect<GameScript>::head); }
}

#endif
