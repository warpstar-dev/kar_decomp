#ifndef GAME_GRYAKUAUDIO_H
#define GAME_GRYAKUAUDIO_H

/*
 * gryakuaudio.c (0x800F7870, the TU addresses its own "gryakuaudio.c" string): places a yaku's fgm track at
 * a joint's world position (or at the ground anchor `part`) through graudio.
 */

#include "types.h"

struct HSD_GObj;

#ifdef __cplusplus
extern "C" {
#endif

void gryakuaudio_ConfigureFgmEmitterFromJoint(struct HSD_GObj* gobj, s32 jointName, s32 flag);

struct GroundYaku;
void grYakuStopFgm(struct GroundYaku* gyp);
void gryakuaudio_UpdateScaledJointFgmEmitter(struct HSD_GObj* gobj, s32 part);

void grYakuInitFgm(struct GroundYaku* gyp);

#ifdef __cplusplus
}
#endif

#endif
