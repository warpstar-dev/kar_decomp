#ifndef GAME_EMANIM_H
#define GAME_EMANIM_H

/* emanim.c ("emanim.c" asserts; proven text 0x80200838..0x80200BA4; the file starts somewhere in
 * 0x801FD118..0x80200838, not pinned): the enemy animation helpers. Prototypes, address order. */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/emwork.h"

#ifdef __cplusplus
extern "C" {
#endif

void Enemy_AnimJoints(EmWork* p);
/* the anim start (emanim.c) and the frame-command step (emscript.c) */
void Enemy_BindJobjAnimation(EmWork* p, f32 frame, f32 rate);
/* the per-frame step Enemy_AnimThink runs: Enemy_AnimJoints then Enemy_RunFrameCommands */
void Enemy_UpdateAnim(EmWork* p);

#ifdef __cplusplus
}
#endif

#endif
