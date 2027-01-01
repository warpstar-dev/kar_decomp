#ifndef _GAME_A2D_MAPLISTS_H_
#define _GAME_A2D_MAPLISTS_H_

/* The first live ripple and map fade; see game/a2d_effectlists.h. */
#include "game/a2d_modeleffect.h"

extern "C++" {
inline ModelEffectRipple* FirstModelEffectRipple() { return dynamic_cast<ModelEffectRipple*>(ObjCollect<ModelEffectRipple>::head); }
inline EffectMapFade* FirstEffectMapFade() { return dynamic_cast<EffectMapFade*>(ObjCollect<EffectMapFade>::head); }
}

#endif
